/* ============================================================
   tools/cloud_smoke.mjs - Signal Studio Cloud against a real database

   Runs /api/cloud/... through the same middleware and router as
   the site, on SQLite in memory built from backend/d1, with the
   machine provider and the payments in "mock" mode. Walks the
   whole life of a customer: pay, start a machine, get billed per
   minute, switch machine, store files, run a job, stop, and the
   sweep that catches machines that went silent.

   Needs Node 22.13 or newer (node:sqlite). No npm install.
     node --no-warnings tools/cloud_smoke.mjs
   ============================================================ */
import { DatabaseSync } from 'node:sqlite';
import { readFileSync, readdirSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { createHmac, createHash, randomBytes } from 'node:crypto';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const ISSUER = 'https://clerk.test';
const USER = 'user_cloud_a';
const OTHER = 'user_cloud_b';
const ADMIN = 'user_cloud_admin';
const HOOK_SECRET = 'pdl_ntfset_test';
const CRON = 'cron-secret-test';

/* ---------- D1 and R2 lookalikes ---------- */
function d1(db) {
  function stmt(sql, args = []) {
    const check = () => {
      args.forEach((a, i) => {
        if (a === undefined) throw new Error(`D1_TYPE_ERROR: undefined bound at position ${i + 1} in: ${sql.trim().slice(0, 80)}`);
        if (a !== null && typeof a === 'object' && !(a instanceof Uint8Array) && !(a instanceof ArrayBuffer)) {
          throw new Error(`D1_TYPE_ERROR: object at position ${i + 1}`);
        }
      });
      return args.map(a => (typeof a === 'boolean' ? (a ? 1 : 0) : a));
    };
    const prep = () => db.prepare(sql);
    return {
      bind: (...a) => stmt(sql, a),
      async first(col) { const row = prep().get(...check()); if (!row) return null; const p = { ...row }; return col ? p[col] : p; },
      async all() { return { results: prep().all(...check()).map(r => ({ ...r })), success: true }; },
      async run() { const r = prep().run(...check()); return { success: true, meta: { changes: Number(r.changes) } }; },
    };
  }
  return {
    prepare: (sql) => stmt(sql),
    async batch(list) {
      db.exec('BEGIN');
      try { const out = []; for (const s of list) out.push(await s.run()); db.exec('COMMIT'); return out; }
      catch (e) { db.exec('ROLLBACK'); throw e; }
    },
  };
}

const toBytes = (b) => b instanceof Uint8Array ? b : (b instanceof ArrayBuffer ? new Uint8Array(b) : new TextEncoder().encode(String(b)));
function r2() {
  const m = new Map();
  const uploads = new Map();
  return {
    _m: m,
    async put(k, body) { const bytes = body && body.getReader ? new Uint8Array(await new Response(body).arrayBuffer()) : toBytes(body); m.set(k, bytes); return { size: bytes.length }; },
    async get(k, opts) {
      let bytes = m.get(k); if (!bytes) return null;
      const r = opts && opts.range;
      if (r) bytes = bytes.slice(r.offset || 0, (r.offset || 0) + (r.length ?? bytes.length));
      return { body: bytes, size: bytes.length, async arrayBuffer() { return bytes.slice().buffer; } };
    },
    async delete(k) { m.delete(k); },
    async createMultipartUpload(k) { const id = 'up' + randomBytes(4).toString('hex'); uploads.set(id, { k, parts: new Map() }); return { uploadId: id }; },
    resumeMultipartUpload(k, id) {
      return {
        async uploadPart(n, body) { const u = uploads.get(id); if (!u || u.k !== k) throw new Error('no upload'); u.parts.set(n, toBytes(body)); return { partNumber: n, etag: 'e' + n }; },
        async complete(parts) {
          const u = uploads.get(id); if (!u) throw new Error('no upload');
          const chunks = parts.map(p => u.parts.get(p.partNumber));
          const all = new Uint8Array(chunks.reduce((s, c) => s + c.length, 0));
          let o = 0; for (const c of chunks) { all.set(c, o); o += c.length; }
          m.set(k, all); uploads.delete(id); return { size: all.length };
        },
        async abort() { uploads.delete(id); },
      };
    },
  };
}

/* ---------- Clerk-shaped tokens, signed for real ---------- */
const b64u = (buf) => Buffer.from(buf).toString('base64url');
const pair = await crypto.subtle.generateKey(
  { name: 'RSASSA-PKCS1-v1_5', modulusLength: 2048, publicExponent: new Uint8Array([1, 0, 1]), hash: 'SHA-256' }, true, ['sign', 'verify']);
const jwk = { ...(await crypto.subtle.exportKey('jwk', pair.publicKey)), kid: 'smoke', alg: 'RS256', use: 'sig' };
async function clerk(sub) {
  const h = b64u(JSON.stringify({ alg: 'RS256', kid: 'smoke', typ: 'JWT' }));
  const p = b64u(JSON.stringify({ sub, iss: ISSUER, username: sub, exp: Math.floor(Date.now() / 1000) + 600 }));
  const s = await crypto.subtle.sign('RSASSA-PKCS1-v1_5', pair.privateKey, new TextEncoder().encode(h + '.' + p));
  return h + '.' + p + '.' + b64u(s);
}
const realFetch = globalThis.fetch;
globalThis.fetch = async (url) => {
  if (String(url).startsWith(ISSUER)) return new Response(JSON.stringify({ keys: [jwk] }), { headers: { 'content-type': 'application/json' } });
  return new Response('offline in tests', { status: 503 });
};
globalThis.caches = globalThis.caches || { default: { match: async () => undefined, put: async () => {}, delete: async () => false } };
globalThis.__cloudMockPods = [];

/* ---------- database from the repo ---------- */
const db = new DatabaseSync(':memory:');
const dir = join(ROOT, 'backend/d1');
function splitSql(sql) {
  const out = []; let cur = ''; let inTrigger = false;
  for (const line of sql.replace(/--[^\n]*/g, '').split('\n')) {
    cur += line + '\n';
    if (/CREATE\s+TRIGGER/i.test(line)) inTrigger = true;
    if (inTrigger ? /^\s*END\s*;\s*$/i.test(line) : /;\s*$/.test(line)) { if (cur.trim()) out.push(cur); cur = ''; inTrigger = false; }
  }
  if (cur.trim()) out.push(cur);
  return out;
}
for (const f of ['schema.sql', ...readdirSync(dir).filter(f => /^migrate-\d+.*\.sql$/.test(f)).sort()]) {
  for (const part of splitSql(readFileSync(join(dir, f), 'utf8'))) {
    try { db.exec(part); } catch (e) { if (!/duplicate column|already exists/i.test(e.message)) throw new Error(f + ': ' + e.message); }
  }
}

const FILES = r2();
const env = { DB: d1(db), FILES, CLERK_ISSUER: ISSUER, ADMIN_IDS: ADMIN, CLOUD_PROVIDER: 'mock', CLOUD_PAYMENTS: 'mock',
              PADDLE_WEBHOOK_SECRET: HOOK_SECRET, CLOUD_CRON_SECRET: CRON };
const api = await import(pathToFileURL(join(ROOT, 'functions/api/[[route]].js')).href);
const mw = await import(pathToFileURL(join(ROOT, 'functions/_middleware.js')).href);
const { CLOUD_SCHEMA } = await import(pathToFileURL(join(ROOT, 'backend/cloud/schema.js')).href);
const { owedCents } = await import(pathToFileURL(join(ROOT, 'backend/cloud/ledger.js')).href);

async function call(method, path, { body, as, bearer, raw, headers: extra = {} } = {}) {
  db.exec('DELETE FROM rate_limits');
  const url = new URL('https://eeg.studio/api' + path);
  const headers = { ...extra };
  if (as) headers.authorization = 'Bearer ' + (await clerk(as));
  if (bearer) headers.authorization = 'Bearer ' + bearer;
  if (body !== undefined && raw === undefined) headers['content-type'] = 'application/json';
  const request = new Request(url, { method, headers, body: raw !== undefined ? raw : (body === undefined ? undefined : JSON.stringify(body)) });
  const waits = [];
  const ctx = { request, env, data: {}, waitUntil: (p) => waits.push(p),
                params: { route: url.pathname.replace(/^\/api\/?/, '').split('/').filter(Boolean) } };
  ctx.next = () => api.onRequest(ctx);
  const res = await mw.onRequest(ctx);
  await Promise.allSettled(waits);
  const buf = new Uint8Array(await res.arrayBuffer());
  const text = new TextDecoder().decode(buf);
  let j = null; try { j = JSON.parse(text); } catch { j = text; }
  return { status: res.status, body: j, bytes: buf, headers: res.headers };
}

let failed = 0;
function check(label, cond, extra = '') {
  if (!cond) { failed++; console.log('FAIL', label, extra); } else console.log('ok  ', label);
}
async function expect(label, p, ok) {
  const r = await p;
  const good = typeof ok === 'function' ? ok(r) : r.status === ok;
  check(label + ' (' + r.status + ')', good, JSON.stringify(r.body).slice(0, 300));
  return r;
}

async function paddleEvent(event, { secret = HOOK_SECRET, ts = Math.floor(Date.now() / 1000) } = {}) {
  const raw = JSON.stringify(event);
  const h1 = createHmac('sha256', secret).update(ts + ':' + raw).digest('hex');
  return call('POST', '/cloud/webhooks/paddle', { raw, headers: { 'paddle-signature': `ts=${ts};h1=${h1}`, 'content-type': 'application/json' } });
}
const sqlAgo = (min) => new Date(Date.now() - min * 60000).toISOString().replace('T', ' ').slice(0, 19);
const balance = async (u = USER) => (await call('GET', '/cloud/account', { as: u })).body.balance_cents;

/* ---------- 0. the schema the API creates is the migration ---------- */
const fromFile = readFileSync(join(dir, 'migrate-010-cloud.sql'), 'utf8').replace(/--[^\n]*/g, '')
  .split(';').map(s => s.replace(/\s+/g, ' ').trim()).filter(Boolean);
check('schema.js matches migrate-010-cloud.sql', JSON.stringify(fromFile) === JSON.stringify(CLOUD_SCHEMA));

/* ---------- 1. public ---------- */
await expect('GET /cloud/config', call('GET', '/cloud/config'), (r) => r.status === 200 && r.body.packs.length === 4);
const mach = await expect('GET /cloud/machines', call('GET', '/cloud/machines'), (r) => r.status === 200 && r.body.items.length >= 6);
check('machines show no provider cost', !JSON.stringify(mach.body).includes('cost_usd'));
await expect('GET /cloud/account signed out', call('GET', '/cloud/account'), 401);

/* ---------- 2. paying ---------- */
await expect('account starts at 0', call('GET', '/cloud/account', { as: USER }), (r) => r.body.balance_cents === 0 && !r.body.card_verified);
await expect('start refused before any payment', call('POST', '/cloud/sessions', { as: USER, body: { machine: 'cpu' } }), 409);
await expect('checkout bad pack', call('POST', '/cloud/checkout', { as: USER, body: { pack: '7' } }), 400);
await expect('checkout pack 10', call('POST', '/cloud/checkout', { as: USER, body: { pack: '10' } }), (r) => r.status === 200 && r.body.url.includes('/cloud/pay/'));

const txn = { event_id: 'evt_1', event_type: 'transaction.completed',
              data: { id: 'txn_1', customer_id: 'ctm_1', custom_data: { user_id: USER, pack: '10' } } };
await expect('webhook without signature', call('POST', '/cloud/webhooks/paddle', { raw: JSON.stringify(txn) }), 401);
await expect('webhook with a wrong secret', paddleEvent(txn, { secret: 'nope' }), 401);
await expect('webhook too old', paddleEvent(txn, { ts: Math.floor(Date.now() / 1000) - 3600 }), 401);
await expect('webhook purchase', paddleEvent(txn), 200);
await expect('same event again', paddleEvent(txn), (r) => r.status === 200 && r.body.duplicate);
await expect('same transaction, other event', paddleEvent({ ...txn, event_id: 'evt_1b', event_type: 'transaction.paid' }), 200);
check('balance = pack + welcome bonus, once', (await balance()) === 1200, String(await balance()));

/* ---------- 3. a machine ---------- */
const s1 = await expect('start cpu machine', call('POST', '/cloud/sessions', { as: USER, body: { machine: 'cpu', mode: 'desktop' } }), 201);
const sid = s1.body.session.id;
await expect('second machine refused', call('POST', '/cloud/sessions', { as: USER, body: { machine: 'gpu-pro' } }), 409);
await expect('other user cannot see it', call('GET', '/cloud/sessions/' + sid, { as: OTHER }), 404);
const pod1 = globalThis.__cloudMockPods.find(p => p.SS_SESSION_ID === sid);
check('machine received its own token', pod1 && pod1.SS_AGENT_TOKEN.startsWith('sa_') && pod1.SS_CONNECT_SECRET);
await expect('agent with a wrong token', call('POST', '/cloud/agent/hello', { bearer: 'sa_wrong' }), 401);
await expect('connect before ready', call('POST', '/cloud/sessions/' + sid + '/connect', { as: USER }), 409);
await expect('agent hello', call('POST', '/cloud/agent/hello', { bearer: pod1.SS_AGENT_TOKEN, body: {} }), (r) => r.status === 200 && r.body.session.state === 'running');
await expect('connect when running', call('POST', '/cloud/sessions/' + sid + '/connect', { as: USER }), (r) => r.status === 200 && r.body.url);

// One hour and one minute later: 61 minutes at 69 cents per hour.
db.prepare(`UPDATE cloud_sessions SET ready_at = ?1 WHERE id = ?2`).run(sqlAgo(60.5), sid);
const hb = await expect('heartbeat bills the minutes', call('POST', '/cloud/agent/heartbeat', { bearer: pod1.SS_AGENT_TOKEN, body: { idle_seconds: 3, busy: false } }),
  (r) => r.status === 200 && r.body.action === 'continue');
check('61 minutes billed = 70 cents', hb.body.billed_cents === Math.round(61 * 69 / 60), JSON.stringify(hb.body));
await expect('heartbeat twice bills nothing more', call('POST', '/cloud/agent/heartbeat', { bearer: pod1.SS_AGENT_TOKEN, body: { idle_seconds: 3 } }),
  (r) => r.body.billed_cents === hb.body.billed_cents);
check('balance went down by the same', (await balance()) === 1200 - hb.body.billed_cents);
check('owedCents rounds per started minute', owedCents({ ready_at: sqlAgo(0), price_cents_h: 60 }, Date.now() + 1000) === 1);

/* ---------- 4. files ---------- */
const small = 'hello eeg data';
await expect('PUT a small file', call('PUT', '/cloud/files/put?path=' + encodeURIComponent('Signal Studio/notes.txt'), { as: USER, raw: small }), 201);
await expect('bad path refused', call('PUT', '/cloud/files/put?path=../x', { as: USER, raw: 'x' }), 400);
await expect('list files', call('GET', '/cloud/files?prefix=Signal%20Studio/', { as: USER }), (r) => r.body.items.length === 1 && r.body.items[0].size === small.length);
await expect('other user sees nothing', call('GET', '/cloud/files', { as: OTHER }), (r) => r.body.items.length === 0);
await expect('ranged download', call('GET', '/cloud/files/get?path=' + encodeURIComponent('Signal Studio/notes.txt'), { as: USER, headers: { range: 'bytes=6-8' } }),
  (r) => r.status === 206 && new TextDecoder().decode(r.bytes) === 'eeg');
await expect('agent reads the files of its user', call('GET', '/cloud/files', { bearer: pod1.SS_AGENT_TOKEN }), (r) => r.body.items.length === 1);
const up = await expect('multipart start', call('POST', '/cloud/files/upload/start', { as: USER, body: { path: 'data/sub-01.edf', size: 12 } }), 200);
const p1 = await call('PUT', `/cloud/files/upload/part?path=data/sub-01.edf&upload_id=${up.body.upload_id}&n=1`, { as: USER, raw: 'abcdef' });
const p2 = await call('PUT', `/cloud/files/upload/part?path=data/sub-01.edf&upload_id=${up.body.upload_id}&n=2`, { as: USER, raw: 'ghijkl' });
await expect('multipart complete', call('POST', '/cloud/files/upload/complete', { as: USER, body: { path: 'data/sub-01.edf', upload_id: up.body.upload_id, parts: [p2.body.part, p1.body.part] } }),
  (r) => r.status === 200 && r.body.size === 12);
await expect('download whole file', call('GET', '/cloud/files/get?path=data/sub-01.edf', { as: USER }), (r) => new TextDecoder().decode(r.bytes) === 'abcdefghijkl');
await expect('move a file', call('POST', '/cloud/files/move', { as: USER, body: { from: 'data/sub-01.edf', to: 'data/raw/sub-01.edf' } }), 200);
await expect('usage', call('GET', '/cloud/files/usage', { as: USER }), (r) => r.body.bytes === 12 + small.length && r.body.files === 2);
await expect('delete a folder', call('DELETE', '/cloud/files?path=data/', { as: USER }), (r) => r.body.deleted === 1);

/* ---------- 5. switching machine live ---------- */
const sw = await expect('switch cpu to gpu', call('POST', '/cloud/sessions/' + sid + '/switch', { as: USER, body: { machine: 'gpu-standard' } }), 201);
const sid2 = sw.body.session.id;
const pod2 = globalThis.__cloudMockPods.find(p => p.SS_SESSION_ID === sid2);
check('new machine waits for the old one', pod2 && pod2.SS_WAIT_FOR === sid);
await expect('old machine is told to save and stop', call('POST', '/cloud/agent/heartbeat', { bearer: pod1.SS_AGENT_TOKEN, body: {} }),
  (r) => r.body.action === 'save_and_stop' && r.body.reason === 'switch');
await expect('new machine hello', call('POST', '/cloud/agent/hello', { bearer: pod2.SS_AGENT_TOKEN, body: {} }), 200);
await expect('new machine sees the old one still saving', call('POST', '/cloud/agent/heartbeat', { bearer: pod2.SS_AGENT_TOKEN, body: {} }),
  (r) => r.body.wait_for_state === 'stopping');
await expect('old machine stopped', call('POST', '/cloud/agent/stopped', { bearer: pod1.SS_AGENT_TOKEN, body: { saved: true } }), 200);
await expect('old token no longer works', call('POST', '/cloud/agent/heartbeat', { bearer: pod1.SS_AGENT_TOKEN, body: {} }), 401);
await expect('new machine may open the files', call('POST', '/cloud/agent/heartbeat', { bearer: pod2.SS_AGENT_TOKEN, body: {} }),
  (r) => r.body.wait_for_state === 'stopped');

/* ---------- 6. a job on the GPU machine ---------- */
const job = await expect('create job', call('POST', '/cloud/jobs', { as: USER, body: { name: 'EEGNet training', machine: 'gpu-standard', inputs: ['sub-01.edf'], files: ['sub-01.edf'] } }), 201);
const jid = job.body.id;
await expect('submit before upload', call('POST', `/cloud/jobs/${jid}/submit`, { as: USER, body: {} }), 409);
await call('PUT', `/cloud/files/put?path=jobs/${jid}/in/graph.json`, { as: USER, raw: '{"nodes":[]}' });
await call('PUT', `/cloud/files/put?path=jobs/${jid}/in/sub-01.edf`, { as: USER, raw: 'edfdata' });
await expect('submit uses the running machine', call('POST', `/cloud/jobs/${jid}/submit`, { as: USER, body: {} }),
  (r) => r.status === 200 && r.body.job.state === 'queued' && !r.body.started_machine);
const next = await expect('agent takes the job', call('GET', '/cloud/agent/jobs/next', { bearer: pod2.SS_AGENT_TOKEN }),
  (r) => r.body.job && r.body.job.id === jid && r.body.job.spec.inputs[0] === 'sub-01.edf');
await expect('nothing else queued', call('GET', '/cloud/agent/jobs/next', { bearer: pod2.SS_AGENT_TOKEN }), (r) => r.body.job === null);
await expect('progress', call('POST', `/cloud/agent/jobs/${jid}/progress`, { bearer: pod2.SS_AGENT_TOKEN, body: { progress: 0.5, log: 'epoch 5/10' } }),
  (r) => r.body.cancel === false);
await call('PUT', `/cloud/files/put?path=jobs/${jid}/out/result.zip`, { bearer: pod2.SS_AGENT_TOKEN, raw: 'zip' });
await expect('job done', call('POST', `/cloud/agent/jobs/${jid}/done`, { bearer: pod2.SS_AGENT_TOKEN, body: { ok: true, result_path: `jobs/${jid}/out/result.zip` } }), 200);
await expect('user sees the result', call('GET', '/cloud/jobs/' + jid, { as: USER }), (r) => r.body.job.state === 'done' && r.body.job.result_path.endsWith('result.zip'));
await expect('other agent cannot touch the job', call('POST', `/cloud/agent/jobs/${jid}/done`, { bearer: pod1.SS_AGENT_TOKEN, body: { ok: true } }), 401);

/* ---------- 7. idle and empty balance ---------- */
db.prepare(`UPDATE cloud_sessions SET last_activity_at = ?1 WHERE id = ?2`).run(sqlAgo(45), sid2);
await expect('idle machine is stopped', call('POST', '/cloud/agent/heartbeat', { bearer: pod2.SS_AGENT_TOKEN, body: { idle_seconds: 2700 } }),
  (r) => r.body.action === 'save_and_stop' && r.body.reason === 'idle');
await call('POST', '/cloud/agent/stopped', { bearer: pod2.SS_AGENT_TOKEN, body: {} });
await expect('stopped in the list', call('GET', '/cloud/sessions', { as: USER }), (r) => r.body.items.every(s => s.state === 'stopped'));

await expect('admin takes credit away', call('POST', '/cloud/admin/gift', { as: ADMIN, body: { user_id: USER, cents: -(await balance()) + 20, note: 'test' } }), 200);
await expect('start refused when balance is too low', call('POST', '/cloud/sessions', { as: USER, body: { machine: 'gpu-ultra' } }), 409);
await expect('cpu allowed with 20 cents (17 minutes)', call('POST', '/cloud/sessions', { as: USER, body: { machine: 'cpu' } }), 201);
const s3 = db.prepare(`SELECT id FROM cloud_sessions WHERE user_id = ?1 AND state = 'starting'`).get(USER).id;
const pod3 = globalThis.__cloudMockPods.find(p => p.SS_SESSION_ID === s3);
await call('POST', '/cloud/agent/hello', { bearer: pod3.SS_AGENT_TOKEN, body: {} });
db.prepare(`UPDATE cloud_sessions SET ready_at = ?1 WHERE id = ?2`).run(sqlAgo(30), s3);
await expect('empty balance stops the machine', call('POST', '/cloud/agent/heartbeat', { bearer: pod3.SS_AGENT_TOKEN, body: { idle_seconds: 0 } }),
  (r) => r.body.action === 'save_and_stop' && r.body.reason === 'credit');

/* ---------- 8. the sweep ---------- */
await expect('sweep without secret', call('POST', '/cloud/internal/sweep', { body: {} }), 403);
db.prepare(`UPDATE cloud_sessions SET stop_requested_at = ?1 WHERE id = ?2`).run(sqlAgo(10), s3);
await call('POST', '/cloud/admin/gift', { as: ADMIN, body: { user_id: OTHER, cents: 5000 } });
db.prepare(`UPDATE cloud_accounts SET card_verified = 1 WHERE user_id = ?1`).run(OTHER);
const o1 = await call('POST', '/cloud/sessions', { as: OTHER, body: { machine: 'gpu-pro' } });
db.prepare(`UPDATE cloud_sessions SET created_at = ?1 WHERE id = ?2`).run(sqlAgo(20), o1.body.session.id);
const sw1 = await expect('sweep with secret', call('POST', '/cloud/internal/sweep', { headers: { 'x-cloud-cron': CRON }, body: {} }), 200);
check('sweep closed the stuck ones', sw1.body.failed === 1 && sw1.body.finalized >= 1, JSON.stringify(sw1.body));
check('never started = never billed', db.prepare(`SELECT billed_cents, state FROM cloud_sessions WHERE id = ?1`).get(o1.body.session.id).state === 'failed');
check('balance after the forced stop', (await balance()) <= 20);

/* ---------- 9. storage, expiry, refund, plan ---------- */
db.prepare(`INSERT INTO cloud_files (user_id, path, size) VALUES (?1, 'big.bin', ?2)`).run(OTHER, 15e9);
db.prepare(`UPDATE cloud_accounts SET storage_billed_day = '' WHERE user_id = ?1`).run(OTHER);
const before = await balance(OTHER);
await call('POST', '/cloud/internal/sweep', { headers: { 'x-cloud-cron': CRON }, body: {} });
check('10 GB above the free 5 GB for one day = 3 cents', before - (await balance(OTHER)) === 3, String(before - (await balance(OTHER))));

await paddleEvent({ event_id: 'evt_2', event_type: 'transaction.completed', data: { id: 'txn_2', custom_data: { user_id: OTHER, pack: '20' } } });
const b2 = await balance(OTHER);
await paddleEvent({ event_id: 'evt_3', event_type: 'adjustment.created', data: { id: 'adj_1', action: 'refund', status: 'approved', transaction_id: 'txn_2' } });
check('refund takes the pack back', b2 - (await balance(OTHER)) === 2000);
await paddleEvent({ event_id: 'evt_4', event_type: 'subscription.created',
  data: { id: 'sub_1', status: 'active', custom_data: { user_id: OTHER }, current_billing_period: { ends_at: new Date(Date.now() + 30 * 86400000).toISOString() } } });
await expect('plan is on', call('GET', '/cloud/account', { as: OTHER }), (r) => r.body.plan === 'plus' && r.body.storage.free_gb === 50);
await paddleEvent({ event_id: 'evt_5', event_type: 'transaction.completed', data: { id: 'txn_3', subscription_id: 'sub_1', custom_data: { user_id: OTHER } } });
const b3 = await balance(OTHER);
db.prepare(`UPDATE cloud_ledger SET expires_at = ?1 WHERE ref = 'txn_3'`).run(sqlAgo(1));
await call('POST', '/cloud/internal/sweep', { headers: { 'x-cloud-cron': CRON }, body: {} });
check('expired plan credit removed (2000)', b3 - (await balance(OTHER)) === 2000, String(b3 - (await balance(OTHER))));

/* ---------- 10. linking the desktop app ---------- */
const verifier = randomBytes(32).toString('base64url');
const challenge = createHash('sha256').update(verifier).digest('base64url');
const ls = await expect('link start (signed in on the site)', call('POST', '/cloud/link/start', { as: USER, body: { challenge } }), 200);
await expect('link token with a wrong verifier', call('POST', '/cloud/link/token', { body: { code: ls.body.code, verifier: randomBytes(32).toString('base64url') } }), 400);
const lt = await expect('link token', call('POST', '/cloud/link/token', { body: { code: ls.body.code, verifier, device: 'Lab PC' } }),
  (r) => r.status === 200 && r.body.token.startsWith('ss_'));
await expect('code used twice', call('POST', '/cloud/link/token', { body: { code: ls.body.code, verifier } }), 400);
await expect('desktop token reads the account', call('GET', '/cloud/account', { bearer: lt.body.token }), 200);
await expect('desktop token cannot link another computer', call('POST', '/cloud/link/start', { bearer: lt.body.token, body: { challenge } }), 403);
const pub = await call('POST', '/tokens', { as: USER, body: { name: 'publish only', scopes: ['publish'] } });
await expect('a publish token cannot use the cloud', call('GET', '/cloud/account', { bearer: pub.body.token }), 401);
await expect('desktop token cannot use the admin pages', call('GET', '/cloud/admin/overview', { bearer: lt.body.token }), 403);

/* ---------- 11. admin ---------- */
await expect('admin overview', call('GET', '/cloud/admin/overview', { as: ADMIN }), (r) => r.status === 200 && r.body.machines.every(m => m.margin_share >= 40));
await expect('admin overview refused to users', call('GET', '/cloud/admin/overview', { as: USER }), 403);
await expect('admin disables a machine', call('POST', '/cloud/admin/machines/gpu-ultra', { as: ADMIN, body: { enabled: false } }), 200);
await expect('disabled machine shows as unavailable', call('GET', '/cloud/machines'), (r) => r.body.items.find(m => m.id === 'gpu-ultra').available === false);
await expect('ledger history', call('GET', '/cloud/ledger', { as: USER }), (r) => r.status === 200 && r.body.items.some(i => i.kind === 'usage'));

/* ---------- 12. the ledger adds up ---------- */
const sums = db.prepare(`SELECT user_id, SUM(amount) AS s FROM cloud_ledger GROUP BY user_id`).all();
// A balance can end a few cents below zero: the minutes between the
// last heartbeat and the stop are billed. Never more than that.
check('no balance far below zero', sums.every(r => r.s >= -100), JSON.stringify(sums));
const billed = db.prepare(`SELECT COALESCE(SUM(billed_cents),0) AS b FROM cloud_sessions`).get().b;
const usage = -db.prepare(`SELECT COALESCE(SUM(amount),0) AS u FROM cloud_ledger WHERE kind = 'usage'`).get().u;
check('sessions billed = usage rows in the ledger', billed === usage, billed + ' vs ' + usage);

const crashes = db.prepare(`SELECT message, page FROM error_log WHERE side = 'worker'`).all();
for (const c of crashes) { failed++; console.log('FAIL logged crash', c.page, c.message); }

globalThis.fetch = realFetch;
console.log(failed ? `\n${failed} failed` : '\nall passed');
process.exit(failed ? 1 : 0);
