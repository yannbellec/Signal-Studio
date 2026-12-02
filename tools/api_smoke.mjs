/* ============================================================
   tools/api_smoke.mjs - the API against a real database

   Runs the Pages Function in functions/api/ against SQLite in
   memory, built from backend/d1/schema.sql and every migration,
   with a signed-in user whose token is checked exactly like a
   Clerk token. Then it publishes, edits, rates, posts and reads
   back, the way the site does.

   Why: a statement with one "?" too few is valid JavaScript and
   valid SQL. Only running it shows it fails. That is how publishing
   was broken for every user without anything noticing.

   Needs Node 22.13 or newer (node:sqlite). No npm install.
     node tools/api_smoke.mjs
   ============================================================ */
import { DatabaseSync } from 'node:sqlite';
import { readFileSync, readdirSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const ISSUER = 'https://clerk.test';
const USER = 'user_smoke_author';
const ADMIN = 'user_smoke_admin';

/* ---------- a D1 lookalike, strict where D1 is strict ---------- */
function d1(db) {
  function stmt(sql, args = []) {
    const check = () => {
      args.forEach((a, i) => {
        // D1 refuses undefined (D1_TYPE_ERROR). SQLite would take null.
        if (a === undefined) throw new Error(`D1_TYPE_ERROR: undefined bound at position ${i + 1} in: ${sql.trim().slice(0, 80)}`);
        // D1 takes null, numbers, strings, booleans and bytes. An object or
        // an array is refused, where SQLite in Node would also refuse.
        if (a !== null && typeof a === 'object' && !(a instanceof Uint8Array) && !(a instanceof ArrayBuffer)) {
          throw new Error(`D1_TYPE_ERROR: Type '${Array.isArray(a) ? 'array' : 'object'}' not supported at position ${i + 1}`);
        }
      });
      return args.map(a => (typeof a === 'boolean' ? (a ? 1 : 0) : a));
    };
    const prep = () => db.prepare(sql);
    return {
      bind: (...a) => stmt(sql, a),
      async first(col) {
        const row = prep().get(...check());
        if (!row) return null;
        const plain = { ...row };
        return col ? plain[col] : plain;
      },
      async all() { return { results: prep().all(...check()).map(r => ({ ...r })), success: true }; },
      async run() {
        const r = prep().run(...check());
        return { success: true, meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      async raw() { return prep().all(...check()).map(r => Object.values(r)); },
      _exec() { return prep().all(...check()); },
    };
  }
  return {
    prepare: (sql) => stmt(sql),
    async batch(list) {
      db.exec('BEGIN');
      try { const out = []; for (const s of list) out.push(await s.all()); db.exec('COMMIT'); return out; }
      catch (e) { db.exec('ROLLBACK'); throw e; }
    },
    async exec(sql) { db.exec(sql); return { count: 1 }; },
  };
}

function r2() {
  const m = new Map();
  return {
    async put(k, body, o) { m.set(k, { body, o }); return {}; },
    async get(k, opts) {
      const v = m.get(k); if (!v) return null;
      // Ranged reads, the way R2 answers them: the checks of an
      // uploaded package never read a whole file.
      let bytes = new Uint8Array(v.body instanceof ArrayBuffer ? v.body : (v.body.buffer ? v.body.buffer.slice(v.body.byteOffset, v.body.byteOffset + v.body.byteLength) : new TextEncoder().encode(String(v.body))));
      const r = opts && opts.range;
      if (r && r.suffix) bytes = bytes.slice(Math.max(0, bytes.length - r.suffix));
      else if (r) bytes = bytes.slice(r.offset || 0, (r.offset || 0) + (r.length ?? bytes.length));
      return { body: bytes, httpEtag: '"x"', size: bytes.length,
        async arrayBuffer() { return bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength); },
        async text() { return new TextDecoder().decode(bytes); },
        writeHttpMetadata(h) { h.set('content-type', (v.o && v.o.httpMetadata && v.o.httpMetadata.contentType) || 'application/octet-stream'); } };
    },
    async head(k) {
      const v = m.get(k); if (!v) return null;
      const b = v.body; return { size: b.byteLength ?? b.length ?? 0 };
    },
    async delete(k) { m.delete(k); },
    async list() { return { objects: [...m.keys()].map(key => ({ key })) }; },
  };
}

/* ---------- a Clerk-shaped token, signed for real ---------- */
const b64u = (buf) => Buffer.from(buf).toString('base64url');
const pair = await crypto.subtle.generateKey(
  { name: 'RSASSA-PKCS1-v1_5', modulusLength: 2048, publicExponent: new Uint8Array([1, 0, 1]), hash: 'SHA-256' },
  true, ['sign', 'verify']);
const jwk = { ...(await crypto.subtle.exportKey('jwk', pair.publicKey)), kid: 'smoke', alg: 'RS256', use: 'sig' };
async function token(sub, name) {
  const h = b64u(JSON.stringify({ alg: 'RS256', kid: 'smoke', typ: 'JWT' }));
  const p = b64u(JSON.stringify({ sub, iss: ISSUER, username: name, exp: Math.floor(Date.now() / 1000) + 600 }));
  const s = await crypto.subtle.sign('RSASSA-PKCS1-v1_5', pair.privateKey, new TextEncoder().encode(h + '.' + p));
  return h + '.' + p + '.' + b64u(s);
}

// Nothing leaves the machine: JWKS is answered here, anything else fails fast.
const realFetch = globalThis.fetch;
globalThis.fetch = async (url) => {
  if (String(url).startsWith(ISSUER)) return new Response(JSON.stringify({ keys: [jwk] }), { headers: { 'content-type': 'application/json' } });
  return new Response('offline in tests', { status: 503 });
};

// Cloudflare's edge cache, empty: every read goes to the database.
globalThis.caches = globalThis.caches || { default: { match: async () => undefined, put: async () => {}, delete: async () => false } };

/* ---------- the database, from the files in the repo ---------- */
const db = new DatabaseSync(':memory:');
const dir = join(ROOT, 'backend/d1');
const files = ['schema.sql', ...readdirSync(dir).filter(f => /^migrate-\d+.*\.sql$/.test(f)).sort()];
for (const f of files) {
  const sql = readFileSync(join(dir, f), 'utf8');
  // Migrations add columns that schema.sql may already
  // have: each statement is run alone and only
  // "duplicate column" is tolerated.
  for (const part of splitSql(sql)) {
    try { db.exec(part); }
    catch (e) { if (!/duplicate column|already exists/i.test(e.message)) throw new Error(f + ': ' + e.message + '\n' + part.slice(0, 200)); }
  }
}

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

// Pages serves static files through env.ASSETS; here, from the repo.
const ASSETS = { async fetch(req) {
  const u = new URL(req.url); let f = join(ROOT, decodeURIComponent(u.pathname));
  if (f.endsWith('/')) f = join(f, 'index.html');
  try { return new Response(readFileSync(f)); } catch { return new Response('not found', { status: 404 }); }
} };
const env = { ASSETS, DB: d1(db), FILES: r2(), CLERK_ISSUER: ISSUER, ADMIN_IDS: ADMIN, GITHUB_REPO: 'example/none' };
const api = await import(pathToFileURL(join(ROOT, 'functions/api/[[route]].js')).href);
const mw = await import(pathToFileURL(join(ROOT, 'functions/_middleware.js')).href);

async function call(method, path, { body, as, raw, type } = {}) {
  db.exec('DELETE FROM rate_limits'); // the limiter is tested by its own rule, not by this sweep
  const url = new URL('https://eeg.studio/api' + path);
  const headers = {};
  if (as) headers.authorization = 'Bearer ' + (await token(as, as === ADMIN ? 'admin' : 'author'));
  if (body !== undefined && !raw) headers['content-type'] = 'application/json';
  if (type) headers['content-type'] = type;
  const request = new Request(url, { method, headers, body: body === undefined ? undefined : (raw ? body : JSON.stringify(body)) });
  const waits = [];
  const ctx = {
    request, env, data: {}, waitUntil: (p) => waits.push(p),
    params: { route: url.pathname.replace(/^\/api\/?/, '').split('/').filter(Boolean) },
  };
  ctx.next = () => api.onRequest(ctx);
  const res = await mw.onRequest(ctx);
  await Promise.allSettled(waits);
  let j = null; const text = await res.text();
  try { j = JSON.parse(text); } catch { j = text; }
  return { status: res.status, body: j };
}

/* ---------- the checks ---------- */
let failed = 0;
async function expect(label, p, ok) {
  const r = await p;
  const good = typeof ok === 'function' ? ok(r) : (Array.isArray(ok) ? ok.includes(r.status) : r.status === ok);
  if (!good) { failed++; console.log('FAIL', label, r.status, JSON.stringify(r.body).slice(0, 300)); }
  else console.log('ok  ', label, r.status);
  return r;
}
const no5xx = (r) => r.status < 500;

// Reading
await expect('GET /catalog', call('GET', '/catalog'), 200);
await expect('GET /catalog?q=&sort=rating', call('GET', '/catalog?q=filter&sort=rating&compat=0.9.0'), 200);
await expect('GET /collections', call('GET', '/collections'), 200);
await expect('GET /stats', call('GET', '/stats'), 200);
await expect('GET /catalog/health', call('GET', '/catalog/health'), 200);

// Static files under /api/ are served, not swallowed by the Function.
await expect('GET /api/docs/ (static page)', call('GET', '/docs/'), (r) => r.status === 200 && String(r.body).includes('<title>'));
await expect('GET /api/validation.json (static)', call('GET', '/validation.json'), 200);

// Signed out writes are refused, never crash
await expect('POST /catalog signed out', call('POST', '/catalog', { body: { kind: 'card', name: 'x' } }), 401);

// Upload, then publish the way /publish/ does
const up = await expect('PUT /files (author)', call('PUT', `/files/u/${USER}/extension/smoke/1.0.0/smoke.zip`, { as: USER, raw: true, body: new Uint8Array([80, 75, 3, 4]), type: 'application/zip' }), 201);
const pub = await expect('POST /catalog (publish page)', call('POST', '/catalog', { as: USER, body: {
  kind: 'extension', slug: 'smoke', version: '1.0.0', name: 'Smoke test', summary: 's', description: 'd',
  readme: '# r', changelog: '', display_name: 'Smoke Author', publisher: 'smoke-author',
  icon_path: up.body.key, storage_path: up.body.key, file_name: 'smoke.zip', file_size: up.body.size, sha256: up.body.sha256,
  tags: ['a'], categories: ['Filtering'], min_app: '0.9.0', max_app: '', visibility: 'public', org_slug: '',
  license: 'MIT', platforms: ['windows'], dependencies: [], repo_url: '', homepage: '', issues_url: '',
} }), 201);
const id = pub.body && pub.body.item && pub.body.item.id;
if (pub.body && pub.body.item && pub.body.item.org_slug === undefined) { failed++; console.log('FAIL item has no org_slug'); }

// Publish the way the card / workflow pages do (catalog.js)
await expect('POST /catalog (cards page)', call('POST', '/catalog', { as: USER, body: {
  kind: 'card', slug: 'smoke-card', version: '1.0.0', name: 'Smoke card', description: 'd',
  author_id: 'spoofed', author_name: 'spoofed', storage_path: 'u/x', file_size: 3, sha256: 'ab',
  min_app_ver: null, metadata: { a: 1 } } }), 201);
// The new cards-page form: image, author shown, tags and category at the top level.
await expect('POST /catalog (cards page, image + author + tags)', call('POST', '/catalog', { as: USER, body: {
  kind: 'card', slug: 'smoke-card-2', version: '1.0.0', name: 'Smoke card 2', description: 'd',
  display_name: 'NSPM Lab', icon_path: 'u/user_smoke_author/card/smoke-card-2/1.0.0/icon-a.png',
  tags: ['filter'], categories: ['Filtering'], license: 'MIT', repo_url: 'https://example.org/r',
  storage_path: 'u/x2', file_name: 'x.zip', file_size: 3, sha256: 'ab' } }),
  (r) => r.status === 201 && r.body.item.display_name === 'NSPM Lab' && /icon-a\.png$/.test(r.body.item.icon_url || '')
         && r.body.item.tags[0] === 'filter' && r.body.item.categories[0] === 'Filtering');
// What you just published is pending: hidden from visitors, listed for you.
await expect('GET /catalog?kind=card as visitor hides pending', call('GET', '/catalog?kind=card'),
  (r) => r.status === 200 && !r.body.items.some(i => i.slug === 'smoke-card-2'));
await expect('GET /catalog?kind=card as author lists own pending', call('GET', '/catalog?kind=card', { as: USER }),
  (r) => r.status === 200 && r.body.items.some(i => i.slug === 'smoke-card-2' && i.approved === 0));
await expect('GET /catalog?kind=card as someone else hides it', call('GET', '/catalog?kind=card', { as: 'user_other' }),
  (r) => r.status === 200 && !r.body.items.some(i => i.slug === 'smoke-card-2'));
// Moderators hear about it: a notification that links to the queue.
await expect('new entry notifies the moderators', call('GET', '/db/notifications?order=created_at.desc&limit=20', { as: ADMIN }),
  (r) => r.status === 200 && Array.isArray(r.body) && r.body.some(n => /Smoke card 2/.test(n.body) && n.link === '/admin/'));
await expect('the moderator menu count sees it', call('GET', '/admin/queue?state=pending', { as: ADMIN }),
  (r) => r.status === 200 && r.body.counts.pending >= 1);
// A moderator's own entry needs no second moderator: public at once.
await expect('POST /catalog by a moderator is approved', call('POST', '/catalog', { as: ADMIN, body: {
  kind: 'card', slug: 'smoke-admin-card', version: '1.0.0', name: 'Admin card', storage_path: 'u/a', file_size: 3, sha256: 'ab' } }),
  (r) => r.status === 201 && r.body.item.approved === 1);
await expect('...and visitors see it', call('GET', '/catalog?kind=card'),
  (r) => r.status === 200 && r.body.items.some(i => i.slug === 'smoke-admin-card'));
await expect('POST /catalog same version again', call('POST', '/catalog', { as: USER, body: { kind: 'card', slug: 'smoke-card', version: '1.0.0', name: 'Smoke card' } }), 409);
await expect('POST /catalog unknown kind', call('POST', '/catalog', { as: USER, body: { kind: 'nope', name: 'x' } }), 400);

if (id) {
  await expect('GET /catalog/:id', call('GET', '/catalog/' + id), 200);
  await expect('PATCH /catalog/:id (author)', call('PATCH', '/catalog/' + id, { as: USER, body: { summary: 'new', tags: ['b'], published: true } }), 200);
  await expect('PATCH /catalog/:id (admin)', call('PATCH', '/catalog/' + id, { as: ADMIN, body: { name: 'Renamed', version: '1.0.1' } }), 200);
  await expect('PATCH /catalog/:id (stranger)', call('PATCH', '/catalog/' + id, { as: 'user_other', body: { name: 'x' } }), 403);
  await expect('GET /catalog?mine=1', call('GET', '/catalog?mine=1', { as: USER }), 200);
}

// A forum thread, so the routes under it have something to act on.
const post = await expect('POST /forum/posts', call('POST', '/forum/posts', { as: USER, body: { title: 'Smoke thread', body: 'Hello @admin', category: 'general' } }), [200, 201]);
const postId = (post.body && (post.body.id || (post.body.post && post.body.post.id))) || 'none';

/* ---------- the publishing pipeline (/api/submissions) ----------
   Draft saved step by step, refused while incomplete, automated
   checks on the real bytes of the package, review, changes asked,
   resubmitted, approved, then a new version. */
function zipOf(names) {
  // A stored zip, enough for the central directory reader.
  const enc = new TextEncoder(); const parts = []; const cd = []; let off = 0;
  for (const n of names) {
    const nb = enc.encode(n), data = enc.encode('{}');
    const lh = new Uint8Array(30 + nb.length); const lv = new DataView(lh.buffer);
    lv.setUint32(0, 0x04034b50, true); lv.setUint32(18, data.length, true); lv.setUint32(22, data.length, true);
    lv.setUint16(26, nb.length, true); lh.set(nb, 30);
    const ch = new Uint8Array(46 + nb.length); const cv = new DataView(ch.buffer);
    cv.setUint32(0, 0x02014b50, true); cv.setUint32(20, data.length, true); cv.setUint32(24, data.length, true);
    cv.setUint16(28, nb.length, true); cv.setUint32(42, off, true); ch.set(nb, 46);
    parts.push(lh, data); cd.push(ch); off += lh.length + data.length;
  }
  const cdLen = cd.reduce((a, c) => a + c.length, 0);
  const eocd = new Uint8Array(22); const ev = new DataView(eocd.buffer);
  ev.setUint32(0, 0x06054b50, true); ev.setUint16(8, names.length, true); ev.setUint16(10, names.length, true);
  ev.setUint32(12, cdLen, true); ev.setUint32(16, off, true);
  const all = [...parts, ...cd, eocd]; const out = new Uint8Array(all.reduce((a, c) => a + c.length, 0));
  let p = 0; for (const c of all) { out.set(c, p); p += c.length; } return out;
}
await expect('GET /submissions signed out', call('GET', '/submissions'), 401);
const sd = await expect('POST /submissions (new draft)', call('POST', '/submissions', { as: USER, body: { prefill: { name: 'Band Entropy' } } }),
  (r) => r.status === 201 && r.body.submission.state === 'draft' && r.body.submission.data.slug === 'band-entropy' && r.body.submission.step === 'type');
const sid = sd.body && sd.body.submission && sd.body.submission.id;
await expect('GET /submissions/:id as a stranger', call('GET', '/submissions/' + sid, { as: 'user_other' }), 403);
await expect('submit an empty draft is refused', call('POST', `/submissions/${sid}/submit`, { as: USER }),
  (r) => r.status === 422 && r.body.validation && r.body.validation.errors.kind && r.body.validation.errors.file);
await expect('PATCH type step', call('PATCH', '/submissions/' + sid, { as: USER, body: { kind: 'card', step: 'package' } }),
  (r) => r.status === 200 && r.body.validation.steps.type === true && r.body.validation.steps.package === false);
const bad1 = await call('PUT', `/files/u/${USER}/sub/${sid}/broken.zip`, { as: USER, raw: true, body: zipOf(['run.py', '../evil.py']), type: 'application/zip' });
const icon = await call('PUT', `/files/u/${USER}/sub/${sid}/icon.png`, { as: USER, raw: true, body: new Uint8Array([137, 80, 78, 71]), type: 'image/png' });
await expect('PATCH every step', call('PATCH', '/submissions/' + sid, { as: USER, body: { step: 'review', data: {
  file: { key: bad1.body.key, name: 'broken.zip', size: bad1.body.size, sha256: bad1.body.sha256 },
  version: '1.0.0', display_name: 'Smoke Lab', summary: 'Spectral entropy per channel and band.',
  icon_path: icon.body.key, readme: 'x'.repeat(320), tags: 'entropy, Spectral', categories: ['Features'],
  min_app: '0.9.0', license: 'MIT', platforms: ['windows', 'plan9'], repo_url: 'not a url', agree: true } } }),
  (r) => r.status === 200 && r.body.validation.errors.repo_url && r.body.submission.data.platforms.length === 1
         && r.body.submission.data.tags[1] === 'spectral');
await call('PATCH', '/submissions/' + sid, { as: USER, body: { data: { repo_url: 'https://example.org/r' } } });
await expect('checks catch a bad archive', call('POST', `/submissions/${sid}/submit`, { as: USER }),
  (r) => r.status === 422 && r.body.checks.some(c => c.id === 'paths' && c.status === 'fail')
         && r.body.checks.some(c => c.id === 'has-card.json' && c.status === 'fail'));
const good = await call('PUT', `/files/u/${USER}/sub/${sid}/band-entropy.zip`, { as: USER, raw: true, body: zipOf(['band_entropy/card.json', 'band_entropy/run.py']), type: 'application/zip' });
await call('PATCH', '/submissions/' + sid, { as: USER, body: { data: { file: { key: good.body.key, name: 'band-entropy.zip', size: good.body.size, sha256: good.body.sha256 } } } });
const sent = await expect('submit for review', call('POST', `/submissions/${sid}/submit`, { as: USER }),
  (r) => r.status === 200 && r.body.submission.state === 'in_review' && r.body.submission.item_id
         && r.body.checks.some(c => c.id === 'code' && c.status === 'warn'));
const subItem = sent.body && sent.body.submission && sent.body.submission.item_id;
await expect('in review: editing is refused', call('PATCH', '/submissions/' + sid, { as: USER, body: { data: { name: 'x' } } }), 409);
await expect('the entry waits in the queue', call('GET', '/admin/queue?state=pending', { as: ADMIN }),
  (r) => r.status === 200 && r.body.items.some(i => i.id === subItem && i.scan_status === 'review'));
await expect('hidden from visitors while in review', call('GET', '/catalog?kind=card'),
  (r) => r.status === 200 && !r.body.items.some(i => i.id === subItem));
await expect('moderator lists submissions in review', call('GET', '/submissions?all=1', { as: ADMIN }),
  (r) => r.status === 200 && r.body.items.some(i => i.id === sid));
await expect('moderator asks for changes', call('POST', '/admin/review/' + subItem, { as: ADMIN, body: { decision: 'changes', note: 'Cite the entropy paper.' } }), 200);
await expect('the submission shows it', call('GET', '/submissions/' + sid, { as: USER }),
  (r) => r.status === 200 && r.body.submission.state === 'changes_requested' && /entropy paper/.test(r.body.submission.review_note)
         && r.body.events.some(e => e.kind === 'changes_requested' && e.actor_role === 'moderator'));
await expect('the author is notified with a link to it', call('GET', '/db/notifications?order=created_at.desc&limit=20', { as: USER }),
  (r) => r.status === 200 && r.body.some(n => /Changes requested/.test(n.body) && n.link === '/publish/edit/?id=' + sid));
await expect('author replies', call('POST', `/submissions/${sid}/messages`, { as: USER, body: { body: 'Added the reference.' } }), 201);
await call('PATCH', '/submissions/' + sid, { as: USER, body: { data: { readme: 'y'.repeat(400) } } });
await expect('resubmit updates the same entry', call('POST', `/submissions/${sid}/submit`, { as: USER }),
  (r) => r.status === 200 && r.body.submission.item_id === subItem && r.body.submission.state === 'in_review');
await expect('withdraw', call('POST', `/submissions/${sid}/withdraw`, { as: USER }), (r) => r.status === 200 && r.body.submission.state === 'withdrawn');
await expect('send again after withdrawing', call('POST', `/submissions/${sid}/submit`, { as: USER }), (r) => r.status === 200 && r.body.submission.state === 'in_review');
await expect('moderator approves', call('POST', '/admin/review/' + subItem, { as: ADMIN, body: { decision: 'approve' } }), 200);
await expect('approved submission is closed and live', call('GET', '/submissions/' + sid, { as: USER }),
  (r) => r.status === 200 && r.body.submission.state === 'approved' && r.body.item && r.body.item.approved === 1);
await expect('...visitors see it', call('GET', '/catalog?kind=card'), (r) => r.status === 200 && r.body.items.some(i => i.id === subItem));
await expect('a second new draft cannot reuse the identifier', (async () => {
  const d2 = await call('POST', '/submissions', { as: USER, body: { kind: 'card', prefill: { name: 'Band Entropy' } } });
  const v = await call('GET', '/submissions/' + d2.body.submission.id, { as: USER });
  await call('DELETE', '/submissions/' + d2.body.submission.id, { as: USER });
  return v;
})(), (r) => r.status === 200 && /already published/.test(r.body.validation.errors.slug || ''));
await expect('another author cannot take it either', (async () => {
  const d3 = await call('POST', '/submissions', { as: 'user_other', body: { kind: 'card', prefill: { name: 'Band Entropy' } } });
  return call('GET', '/submissions/' + d3.body.submission.id, { as: 'user_other' });
})(), (r) => r.status === 200 && /another author/.test(r.body.validation.errors.slug || ''));
const nv = await expect('new version carries everything over', call('POST', '/submissions', { as: USER, body: { item_id: subItem } }),
  (r) => r.status === 201 && r.body.submission.mode === 'version' && r.body.submission.data.version === '1.0.1'
         && r.body.submission.data.slug === 'band-entropy' && !r.body.submission.data.file);
const nvid = nv.body && nv.body.submission && nv.body.submission.id;
await expect('a lower version is refused', call('PATCH', '/submissions/' + nvid, { as: USER, body: { data: { version: '0.9.0', slug: 'stolen' } } }),
  (r) => r.status === 200 && /higher/.test(r.body.validation.errors.version || '') && r.body.submission.data.slug === 'band-entropy');
await expect('someone else cannot version my entry', call('POST', '/submissions', { as: 'user_other', body: { item_id: subItem } }), 403);
await expect('delete a draft', call('DELETE', '/submissions/' + nvid, { as: USER }), 200);
await expect('an approved submission cannot be deleted here', call('DELETE', '/submissions/' + sid, { as: USER }), 409);
// A paper: its citation is read from the .sspaper itself.
const pd = await call('POST', '/submissions', { as: USER, body: { kind: 'paper', prefill: { name: 'P300 smoke paper' } } });
const pid = pd.body.submission.id;
const sp = await call('PUT', `/files/u/${USER}/sub/${pid}/p.sspaper`, { as: USER, raw: true, type: 'application/json',
  body: new TextEncoder().encode(JSON.stringify({ format: 'signal-studio.paper', paper: { title: 'A P300 study', doi: '10.1/x' }, steps: [{ paper: 'Filter', status: 'exact' }] })) });
await call('PATCH', '/submissions/' + pid, { as: USER, body: { data: {
  file: { key: sp.body.key, name: 'p.sspaper', size: sp.body.size, sha256: sp.body.sha256 }, display_name: 'Smoke Lab',
  summary: 'The P300 pipeline of a smoke paper.', icon_path: icon.body.key, readme: 'z'.repeat(320),
  min_app: '0.9.0', license: 'CC-BY-4.0', platforms: ['linux'], agree: true } } });
await expect('paper submission reads its citation', call('POST', `/submissions/${pid}/submit`, { as: USER }),
  (r) => r.status === 200 && r.body.checks.some(c => c.id === 'paper' && c.status === 'pass'));

// Every route, every verb, as an author and as an admin, with a body
// that carries the usual fields. A refusal (4xx) is fine. A crash is not.
const RICH = { title: 't', body: 'b', text: 'b', name: 'Org smoke', slug: 'org-smoke', kind: 'card', reason: 'spam',
  email: 'a@example.org', item_id: id, rating: 4, message: 'm', user_id: USER, collection_slug: 'getting-started-ccep',
  target: postId, scopes: ['publish'], note: 'n', approve: true, action: 'approve', vote: 1, value: 1,
  display_name: 'Smoke', bio: '', state: 'open', status: 'ok', prefs: { mentions: true }, keep_published: true };
// Organisations: create with a logo, then edit it (owner yes, stranger no).
await expect('POST /orgs with logo', call('POST', '/orgs', { as: USER, body: { name: 'Logo Lab', avatar: '/api/files/u/user_smoke_author/org/l.png' } }),
  (r) => r.status === 201 && r.body.org.avatar.endsWith('l.png'));
await expect('PATCH /orgs/:slug (owner)', call('PATCH', '/orgs/logo-lab', { as: USER, body: { name: 'Logo Lab 2', avatar: '/api/files/u/user_smoke_author/org/m.png' } }),
  (r) => r.status === 200 && r.body.org.name === 'Logo Lab 2' && r.body.org.avatar.endsWith('m.png'));
await expect('PATCH /orgs/:slug (stranger)', call('PATCH', '/orgs/logo-lab', { as: 'user_other', body: { name: 'x' } }), 403);
const itemId = id || 'none';
const PATHS = ['account', 'account/events', 'account/export', 'admin/log', 'admin/queue', 'admin/reports',
  `admin/review/${itemId}`, `admin/scan/${itemId}`, `catalog/${itemId}/download`, `catalog/${itemId}/related`,
  `catalog/${itemId}/report`, `catalog/${itemId}/versions`, 'collections', 'db/catalog', 'db/posts', 'errors',
  'forum/bans', `forum/moderate/${postId}`, 'forum/posts', `forum/posts/${postId}`, `forum/posts/${postId}/accept`,
  'forum/replies/none/vote', 'incidents', 'me', 'mentions', 'notify/prefs', 'notify/unsubscribe', 'orgs', 'orgs/org-smoke',
  'publishers', 'publishers/me', 'publishers/smoke-author', 'release', 'release/latest', 'release/all', 'release/delta?from=0.8.0',
  `reviews/${itemId}`, 'rpc/none', 'rpc/forum_stats', 'rpc/post_reply_counts', 'rpc/unanswered_posts', 'search?q=smoke', 'stats', 'status', 'tokens', 'uptime',
  'submissions', 'submissions/none', 'submissions/none/submit', 'submissions/none/withdraw', 'submissions/none/messages', 'submissions/none/checks'];
for (const path of PATHS) {
  for (const m of ['GET', 'POST', 'PUT', 'PATCH']) {
    for (const who of [USER, ADMIN, null]) {
      await expect(`${m} /${path} as ${who === ADMIN ? 'admin' : who ? 'author' : 'guest'}`,
        call(m, '/' + path, { as: who || undefined, body: m === 'GET' ? undefined : RICH }), no5xx);
    }
  }
}
for (const path of [`forum/posts/${postId}`, 'orgs/org-smoke', 'tokens/none', 'account']) {
  await expect(`DELETE /${path}`, call('DELETE', '/' + path, { as: USER, body: {} }), no5xx);
}
if (id) await expect('DELETE /catalog/:id (author)', call('DELETE', '/catalog/' + id, { as: USER }), 200);

// Procedures the pages call must exist (a 404 here left the forum stats bar empty).
// Every name the pages pass to .rpc('...') or /api/rpc/..., read from the files.
const rpcNames = new Set(['unanswered_posts']);
(function scan(d) {
  for (const e of readdirSync(d, { withFileTypes: true })) {
    if (['.git', 'node_modules', 'functions', 'tools', 'backend'].includes(e.name)) continue;
    const f = join(d, e.name);
    if (e.isDirectory()) scan(f);
    else if (/\.(html|js)$/.test(e.name)) {
      const t = readFileSync(f, 'utf8');
      for (const m of t.matchAll(/\.rpc\(\s*['"]([a-z_]+)['"]|\/api\/rpc\/([a-z_]+)/g)) rpcNames.add(m[1] || m[2]);
    }
  }
})(ROOT);
for (const name of rpcNames) {
  await expect('POST /rpc/' + name, call('POST', '/rpc/' + name, { body: { p_id: postId } }), 200);
}
const fs1 = await call('POST', '/rpc/forum_stats', { body: {} });
if (!(Array.isArray(fs1.body) && fs1.body[0] && 'total_members' in fs1.body[0])) { failed++; console.log('FAIL forum_stats shape', JSON.stringify(fs1.body)); }

// Anything logged as a worker error during the run is a crash we missed.
const crashes = db.prepare(`SELECT message, page FROM error_log WHERE side = 'worker'`).all();
for (const c of crashes) { failed++; console.log('FAIL logged crash', c.page, c.message); }

globalThis.fetch = realFetch;
console.log(failed ? `\n${failed} failed` : '\nall passed');
process.exit(failed ? 1 : 0);
