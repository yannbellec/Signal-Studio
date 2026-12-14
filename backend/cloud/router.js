/* ============================================================
   backend/cloud/router.js - every /api/cloud/... endpoint

   Called from functions/api/[[route]].js, which passes its own
   sign-in helpers so there is one way to check who is calling.

   Who can call what:
     user     a signed-in browser (Clerk), or the desktop app with
              a token made by the "Link this computer" step
              (an ss_ token with the "cloud" scope)
     agent    the program inside a rented machine, with the sa_
              token given to that machine only. It may read and
              write the files of its own user, and nothing else.
     paddle   the payment webhook, checked by its signature
     cron     the sweep, with the CLOUD_CRON_SECRET header
     admin    a user listed in ADMIN_IDS

   Endpoints (all under /api/cloud):
     GET    config                      public settings for the pages
     GET    account                     balance, plan, machine running
     PATCH  account                     idle_minutes
     GET    machines                    what can be rented, live
     GET    ledger                      credit history
     POST   checkout                    { pack } -> payment page
     POST   plan                        { action: subscribe | cancel }
     POST   webhooks/paddle
     GET    sessions                    recent machines
     POST   sessions                    { machine, mode } start one
     GET    sessions/:id
     POST   sessions/:id/stop
     POST   sessions/:id/switch         { machine } move to another
     POST   sessions/:id/connect        a fresh link to open it
     GET    files?prefix=               list
     GET    files/usage
     PUT    files/put?path=             small file, one request
     POST   files/upload/start          { path }
     PUT    files/upload/part?path=&upload_id=&n=
     POST   files/upload/complete       { path, upload_id, parts }
     POST   files/upload/abort          { path, upload_id }
     GET    files/get?path=             download, Range accepted
     POST   files/move                  { from, to }
     DELETE files?path=                 a file, or a folder ending in /
     GET    jobs   POST jobs   GET jobs/:id
     POST   jobs/:id/submit  POST jobs/:id/cancel
     POST   link/start  POST link/token
     POST   agent/hello  agent/heartbeat  agent/stopped
     GET    agent/jobs/next
     POST   agent/jobs/:id/progress  agent/jobs/:id/done
     POST   internal/sweep
     GET    admin/overview  POST admin/gift  admin/machines/:id
     POST   admin/block  admin/sessions/:id/stop
   ============================================================ */
import { RULES, PACKS, PLUS, setting, intSetting, marginShare } from './config.js';
import { json, bad, uuid, sqlTime, safeJson, readJson, clampInt, cleanPath, sha256Hex, sha256B64url,
         randomSecret } from './util.js';
import { ensureCloudTables, getAccount, balanceOf, addEntry, minutesLeft, storageBytes, freeStorageGb } from './ledger.js';
import { providerName, prices, connectUrl } from './provider.js';
import { paymentsMode, packById, createCheckout, cancelPlan, verifyWebhook, handleEvent } from './paddle.js';
import { LIVE_STATES, machineById, liveSessions, publicSession, canStart, startSession, requestStop, finalize,
         connectToken, heartbeat, sweep, syncPrices } from './sessions.js';

const MODES = ['desktop', 'browser', 'job'];

function apiBase(env, url) {
  return setting(env, 'CLOUD_API_BASE', url.origin + '/api/cloud');
}

function siteOrigin(env, url) {
  return setting(env, 'CLOUD_SITE_ORIGIN', url.origin);
}

/* ---------- who is calling ---------------------------------- */

async function asUser(request, env, auth) {
  const raw = (request.headers.get('authorization') || '').replace(/^Bearer\s+/, '');
  if (raw.startsWith('sa_')) return null;
  const user = await auth.authenticate(request, env);
  if (!user) return null;
  if (user.viaToken && !(user.scopes || []).includes('cloud')) return null;
  return user;
}

async function asAgent(request, env) {
  const raw = (request.headers.get('authorization') || '').replace(/^Bearer\s+/, '').trim();
  if (!raw.startsWith('sa_')) return null;
  const s = await env.DB.prepare(
    `SELECT * FROM cloud_sessions WHERE agent_hash = ?1 AND state IN ('starting','running','stopping')`
  ).bind(await sha256Hex(raw)).first();
  return s || null;
}

/* Files: a user, or the agent of a running machine acting for it. */
async function asFileOwner(request, env, auth) {
  const agent = await asAgent(request, env);
  if (agent) return { id: agent.user_id, agent };
  return asUser(request, env, auth);
}

/* ---------- account summary --------------------------------- */

async function accountView(env, user) {
  const acc = await getAccount(env, user);
  const bal = await balanceOf(env, user.id);
  const live = await liveSessions(env, user.id);
  const st = await storageBytes(env, user.id);
  return {
    ok: true,
    balance_cents: bal,
    card_verified: !!acc.card_verified,
    trial_granted: !!acc.trial_granted,
    blocked: !!acc.blocked, blocked_reason: acc.blocked_reason,
    plan: acc.plan || '', plan_until: acc.plan_until,
    idle_minutes: acc.idle_minutes,
    storage: { bytes: st.bytes, files: st.files, free_gb: freeStorageGb(acc, env),
               price_cents_gb_month: RULES.storage_cents_gb_month },
    sessions: live.map(publicSession),
    rules: { min_start_minutes: RULES.min_start_minutes, low_balance_minutes: RULES.low_balance_minutes,
             trial_cents: intSetting(env, 'CLOUD_TRIAL_CENTS', RULES.trial_cents), credit_months: RULES.credit_months },
  };
}

async function machinesView(env) {
  const { results } = await env.DB.prepare(`SELECT * FROM cloud_machine_types ORDER BY sort, id`).all();
  let stock = null;
  try { stock = await prices(env); } catch { stock = null; }
  return (results || []).map(m => {
    let available = m.enabled ? true : false;
    let stockLevel = null;
    if (m.enabled && m.kind === 'gpu' && stock) {
      const g = stock[m.gpu_type_id];
      stockLevel = g ? g.stock : null;
      if (providerName(env) === 'runpod') available = !!(g && g.stock);
    }
    return { id: m.id, label: m.label, kind: m.kind, vcpu: m.vcpu, ram_gb: m.ram_gb, vram_gb: m.vram_gb,
             price_cents_h: m.price_cents_h, enabled: !!m.enabled, available, stock: stockLevel, note: m.note };
  });
}

async function ownSession(env, user, id) {
  const s = await env.DB.prepare(`SELECT * FROM cloud_sessions WHERE id = ?1`).bind(id).first();
  if (!s || s.user_id !== user.id) return null;
  return s;
}

async function sessionView(env, s) {
  const v = publicSession(s);
  if (s.state === 'running' && s.mode !== 'job') {
    v.connect_url = connectUrl(env, s, await connectToken(s));
  }
  return v;
}

/* ---------- the router -------------------------------------- */

export async function cloudRoute({ request, env, url, parts, method }, auth) {
  const seg = (i) => parts[i] || '';     // parts[0] is "cloud"
  const a = seg(1), b = seg(2), c = seg(3), d = seg(4);

  await ensureCloudTables(env);

  /* ---- public settings ---- */
  if (a === 'config' && method === 'GET') {
    return json({
      ok: true,
      provider: providerName(env),
      payments: paymentsMode(env),
      paddle_client_token: setting(env, 'PADDLE_CLIENT_TOKEN', ''),
      paddle_env: setting(env, 'PADDLE_ENV', 'live'),
      packs: PACKS.map(p => ({ id: p.id, cents: p.cents, available: paymentsMode(env) === 'mock' || !!env[p.env] })),
      plus: { price_cents_month: PLUS.price_cents_month, credit_cents: PLUS.credit_cents, free_storage_gb: PLUS.free_storage_gb,
              available: paymentsMode(env) === 'mock' || !!env[PLUS.env] },
      rules: { free_storage_gb: intSetting(env, 'CLOUD_FREE_STORAGE_GB', RULES.free_storage_gb),
               storage_cents_gb_month: RULES.storage_cents_gb_month, min_start_minutes: RULES.min_start_minutes,
               trial_cents: intSetting(env, 'CLOUD_TRIAL_CENTS', RULES.trial_cents), credit_months: RULES.credit_months,
               idle_minutes_default: RULES.idle_minutes_default },
    });
  }

  if (a === 'machines' && method === 'GET') {
    return json({ ok: true, items: await machinesView(env) });
  }

  /* ---- Paddle webhook ---- */
  if (a === 'webhooks' && b === 'paddle' && method === 'POST') {
    const raw = await request.text();
    if (!(await verifyWebhook(env, request, raw))) return bad('bad signature', 401);
    const event = safeJson(raw, null);
    if (!event || !event.event_id) return bad('bad event');
    const seen = await env.DB.prepare(`INSERT OR IGNORE INTO cloud_events (id, provider, type) VALUES (?1,'paddle',?2)`)
      .bind(String(event.event_id), String(event.event_type || '')).run();
    if (!Number((seen.meta && seen.meta.changes) || 0)) return json({ ok: true, duplicate: true });
    try {
      const done = await handleEvent(env, event);
      return json({ ok: true, done });
    } catch (e) {
      // Forget the event so Paddle's retry is handled again.
      await env.DB.prepare(`DELETE FROM cloud_events WHERE id = ?1`).bind(String(event.event_id)).run();
      throw e;
    }
  }

  /* ---- sweep, called every minute by the cron worker ---- */
  if (a === 'internal' && b === 'sweep' && method === 'POST') {
    const secret = env.CLOUD_CRON_SECRET;
    if (!secret || request.headers.get('x-cloud-cron') !== secret) return bad('forbidden', 403);
    const out = await sweep(env);
    return json({ ok: true, ...out });
  }

  /* ---- desktop link, second half: no sign-in, the code is the proof ---- */
  if (a === 'link' && b === 'token' && method === 'POST') {
    const body = await readJson(request);
    const code = String(body.code || ''), verifier = String(body.verifier || '');
    if (!code || verifier.length < 43) return bad('code and verifier are required');
    const row = await env.DB.prepare(`SELECT * FROM cloud_link_codes WHERE code_hash = ?1`).bind(await sha256Hex(code)).first();
    if (!row || row.used) return bad('This sign-in link was already used or does not exist. Start again from the app.', 400);
    const age = Date.now() - Date.parse(String(row.created_at).replace(' ', 'T') + 'Z');
    if (age > RULES.link_code_minutes * 60000) return bad('This sign-in link expired. Start again from the app.', 400);
    if ((await sha256B64url(verifier)) !== row.challenge) return bad('This sign-in link does not belong to this app.', 400);
    const used = await env.DB.prepare(`UPDATE cloud_link_codes SET used = 1 WHERE code_hash = ?1 AND used = 0`).bind(row.code_hash).run();
    if (!Number((used.meta && used.meta.changes) || 0)) return bad('This sign-in link was already used.', 400);
    const token = randomSecret('ss_');
    const device = String(body.device || 'computer').replace(/[^\w .\-()]/g, '').slice(0, 60) || 'computer';
    const expires = new Date(Date.now() + RULES.desktop_token_days * 86400000).toISOString();
    await env.DB.prepare(
      `INSERT INTO api_tokens (id, user_id, name, prefix, hash, scopes, expires_at) VALUES (?1,?2,?3,?4,?5,?6,?7)`
    ).bind(uuid(), row.user_id, 'Signal Studio Cloud on ' + device, token.slice(0, 11), await sha256Hex(token),
           JSON.stringify(['cloud']), expires).run();
    if (auth.logAccount) await auth.logAccount(env, row.user_id, 'cloud.link', device);
    return json({ ok: true, token, expires_at: expires });
  }

  /* ---- the agent inside a machine ---- */
  if (a === 'agent') {
    const s = await asAgent(request, env);
    if (!s) return bad('unknown machine', 401);
    const acc = await env.DB.prepare(`SELECT * FROM cloud_accounts WHERE user_id = ?1`).bind(s.user_id).first();

    if (b === 'hello' && method === 'POST') {
      if (s.state === 'starting') {
        await env.DB.prepare(
          `UPDATE cloud_sessions SET state = 'running', ready_at = datetime('now'), billed_until = datetime('now'),
             last_heartbeat_at = datetime('now'), last_activity_at = datetime('now') WHERE id = ?1 AND state = 'starting'`
        ).bind(s.id).run();
      }
      const fresh = await env.DB.prepare(`SELECT * FROM cloud_sessions WHERE id = ?1`).bind(s.id).first();
      return json({ ok: true, session: publicSession(fresh), user_id: s.user_id,
                    idle_minutes: acc ? acc.idle_minutes : RULES.idle_minutes_default,
                    heartbeat_seconds: 30 });
    }

    if (b === 'heartbeat' && method === 'POST') {
      if (s.state === 'starting') return json({ ok: true, action: 'continue', reason: 'say hello first' });
      const report = await readJson(request);
      return json(await heartbeat(env, s, acc || { idle_minutes: RULES.idle_minutes_default }, report));
    }

    if (b === 'stopped' && method === 'POST') {
      // The agent saved the files. The machine can go.
      await finalize(env, s, s.stop_reason || 'user', Date.now());
      return json({ ok: true });
    }

    if (b === 'jobs' && c === 'next' && method === 'GET') {
      if (s.state !== 'running' || s.replaced_by) return json({ ok: true, job: null });
      const job = await env.DB.prepare(
        `SELECT * FROM cloud_jobs WHERE user_id = ?1 AND state = 'queued' AND (machine_type = ?2 OR machine_type = '')
         ORDER BY queued_at LIMIT 1`
      ).bind(s.user_id, s.machine_type).first();
      if (!job) return json({ ok: true, job: null });
      const took = await env.DB.prepare(
        `UPDATE cloud_jobs SET state = 'running', session_id = ?1, started_at = datetime('now') WHERE id = ?2 AND state = 'queued'`
      ).bind(s.id, job.id).run();
      if (!Number((took.meta && took.meta.changes) || 0)) return json({ ok: true, job: null });
      return json({ ok: true, job: { id: job.id, name: job.name, spec: safeJson(job.spec, {}), prefix: 'jobs/' + job.id + '/' } });
    }

    if (b === 'jobs' && c && (d === 'progress' || d === 'done') && method === 'POST') {
      const job = await env.DB.prepare(`SELECT * FROM cloud_jobs WHERE id = ?1 AND session_id = ?2`).bind(c, s.id).first();
      if (!job) return bad('not your job', 404);
      const body = await readJson(request);
      const log = String(body.log || '').slice(-20000);
      if (d === 'progress') {
        await env.DB.prepare(`UPDATE cloud_jobs SET progress = ?1, log = ?2 WHERE id = ?3 AND state = 'running'`)
          .bind(Math.max(0, Math.min(1, Number(body.progress) || 0)), log || job.log, c).run();
        const cur = await env.DB.prepare(`SELECT state FROM cloud_jobs WHERE id = ?1`).bind(c).first();
        return json({ ok: true, cancel: cur && cur.state === 'cancelled' });
      }
      const ok = !!body.ok;
      const result = cleanPath(body.result_path || '') || '';
      await env.DB.prepare(
        `UPDATE cloud_jobs SET state = ?1, progress = ?2, log = ?3, error = ?4, result_path = ?5, finished_at = datetime('now')
         WHERE id = ?6 AND state IN ('running','cancelled')`
      ).bind(ok ? 'done' : (job.state === 'cancelled' ? 'cancelled' : 'failed'), ok ? 1 : job.progress, log || job.log,
             ok ? '' : String(body.error || 'The job failed.').slice(0, 2000), result, c).run();
      await env.DB.prepare(`UPDATE cloud_sessions SET last_activity_at = datetime('now') WHERE id = ?1`).bind(s.id).run();
      return json({ ok: true });
    }
    return bad('not found', 404);
  }

  /* ---- files: a user or its machine's agent ---- */
  if (a === 'files') return filesRoute({ request, env, url, method, b, c }, auth);

  /* ---- everything below needs a signed-in user ---- */
  const user = await asUser(request, env, auth);
  if (!user) return bad('sign in required', 401);

  if (a === 'link' && b === 'start' && method === 'POST') {
    if (user.viaToken) return bad('Sign in on the website to link a computer.', 403);
    const body = await readJson(request);
    const challenge = String(body.challenge || '');
    if (!/^[A-Za-z0-9_-]{43}$/.test(challenge)) return bad('bad challenge');
    const code = randomSecret('', 24);
    await env.DB.prepare(`INSERT INTO cloud_link_codes (code_hash, user_id, challenge) VALUES (?1,?2,?3)`)
      .bind(await sha256Hex(code), user.id, challenge).run();
    await env.DB.prepare(`DELETE FROM cloud_link_codes WHERE created_at < datetime('now', '-1 day')`).run();
    return json({ ok: true, code });
  }

  if (a === 'account' && !b) {
    if (method === 'GET') return json(await accountView(env, user));
    if (method === 'PATCH' || method === 'POST') {
      const body = await readJson(request);
      await getAccount(env, user);
      if (body.idle_minutes !== undefined) {
        const v = clampInt(body.idle_minutes, 5, RULES.idle_minutes_max, RULES.idle_minutes_default);
        await env.DB.prepare(`UPDATE cloud_accounts SET idle_minutes = ?1, updated_at = datetime('now') WHERE user_id = ?2`)
          .bind(v, user.id).run();
      }
      return json(await accountView(env, user));
    }
    return bad('method not allowed', 405);
  }

  if (a === 'ledger' && method === 'GET') {
    const limit = clampInt(url.searchParams.get('limit'), 1, 500, 100);
    const { results } = await env.DB.prepare(
      `SELECT amount, kind, note, created_at, expires_at FROM cloud_ledger WHERE user_id = ?1
       ORDER BY created_at DESC, rowid DESC LIMIT ?2`
    ).bind(user.id, limit).all();
    return json({ ok: true, balance_cents: await balanceOf(env, user.id), items: results || [] });
  }

  if (a === 'checkout' && method === 'POST') {
    const body = await readJson(request);
    const pack = packById(body.pack);
    if (!pack) return bad('Choose a pack: ' + PACKS.map(p => p.id).join(', ') + ' USD.');
    const acc = await getAccount(env, user);
    try {
      const out = await createCheckout(env, { user, account: acc, pack, returnUrl: siteOrigin(env, url) + '/cloud/pay/' });
      return json({ ok: true, ...out });
    } catch (e) { return bad(e.message, e.status || 502); }
  }

  if (a === 'plan' && method === 'POST') {
    const body = await readJson(request);
    const acc = await getAccount(env, user);
    try {
      if (body.action === 'subscribe') {
        if (acc.plan === PLUS.id) return bad('Cloud Plus is already active.');
        const out = await createCheckout(env, { user, account: acc, plan: true, returnUrl: siteOrigin(env, url) + '/cloud/pay/' });
        return json({ ok: true, ...out });
      }
      if (body.action === 'cancel') {
        await cancelPlan(env, acc);
        return json({ ok: true, message: 'Cloud Plus stops at the end of the month already paid.' });
      }
    } catch (e) { return bad(e.message, e.status || 502); }
    return bad('action must be subscribe or cancel');
  }

  if (a === 'sessions') {
    if (!b && method === 'GET') {
      const { results } = await env.DB.prepare(
        `SELECT * FROM cloud_sessions WHERE user_id = ?1 ORDER BY created_at DESC LIMIT 50`
      ).bind(user.id).all();
      return json({ ok: true, items: (results || []).map(publicSession) });
    }
    if (!b && method === 'POST') {
      const body = await readJson(request);
      const machine = await machineById(env, body.machine);
      const mode = MODES.includes(body.mode) ? body.mode : 'desktop';
      const acc = await getAccount(env, user);
      const why = await canStart(env, acc, machine);
      if (why) return bad(why, machine ? 409 : 400);
      const s = await startSession(env, { user, machine, mode, apiBase: apiBase(env, url) });
      if (s.state === 'failed') return bad(s.error, s.httpStatus || 502, { session: publicSession(s) });
      return json({ ok: true, session: publicSession(s) }, 201);
    }
    const s = b ? await ownSession(env, user, b) : null;
    if (!s) return bad('not found', 404);
    if (!c && method === 'GET') return json({ ok: true, session: await sessionView(env, s) });
    if (c === 'stop' && method === 'POST') {
      if (!LIVE_STATES.includes(s.state)) return json({ ok: true, session: publicSession(s) });
      const out = await requestStop(env, s, 'user');
      return json({ ok: true, session: publicSession(out) });
    }
    if (c === 'connect' && method === 'POST') {
      if (s.state !== 'running') return bad('The machine is not ready yet.', 409);
      return json({ ok: true, url: connectUrl(env, s, await connectToken(s)) });
    }
    if (c === 'switch' && method === 'POST') {
      // Changing machine while working: a new machine is ordered,
      // the old one saves the files and stops, and the new one
      // opens the same files once the old one has finished saving.
      if (s.state !== 'running') return bad('Only a running machine can be switched.', 409);
      if (s.replaced_by) return bad('This machine is already being switched.', 409);
      const body = await readJson(request);
      const machine = await machineById(env, body.machine);
      if (!machine) return bad('unknown machine');
      if (machine.id === s.machine_type) return bad('This is already the machine in use.');
      const acc = await getAccount(env, user);
      const why = await canStart(env, acc, machine, { switching: true });
      if (why) return bad(why, 409);
      const next = await startSession(env, { user, machine, mode: s.mode, waitFor: s.id, apiBase: apiBase(env, url) });
      if (next.state === 'failed') return bad(next.error, next.httpStatus || 502);
      await env.DB.prepare(`UPDATE cloud_sessions SET replaced_by = ?1 WHERE id = ?2`).bind(next.id, s.id).run();
      await requestStop(env, s, 'switch');
      // Queued jobs follow the new machine.
      await env.DB.prepare(`UPDATE cloud_jobs SET machine_type = ?1 WHERE user_id = ?2 AND state = 'queued'`)
        .bind(machine.id, user.id).run();
      return json({ ok: true, session: publicSession(next), previous: s.id }, 201);
    }
    return bad('not found', 404);
  }

  if (a === 'jobs') return jobsRoute({ request, env, url, method, user, b, c, apiBase: apiBase(env, url) });

  if (a === 'admin') {
    if (!auth.isAdmin(user, env) || user.viaToken) return bad('admins only', 403);
    return adminRoute({ request, env, method, b, c, d });
  }

  return bad('not found', 404);
}

/* ---------- files ------------------------------------------- */

const keyOf = (uid, path) => 'cloud/' + uid + '/' + path;

async function quotaLeft(env, uid) {
  const { bytes } = await storageBytes(env, uid);
  return intSetting(env, 'CLOUD_MAX_STORAGE_GB', RULES.max_storage_gb) * 1e9 - bytes;
}

async function recordFile(env, uid, path, size) {
  await env.DB.prepare(
    `INSERT INTO cloud_files (user_id, path, size, updated_at) VALUES (?1,?2,?3,datetime('now'))
     ON CONFLICT(user_id, path) DO UPDATE SET size = ?3, updated_at = datetime('now')`
  ).bind(uid, path, size).run();
}

async function filesRoute({ request, env, url, method, b, c }, auth) {
  const who = await asFileOwner(request, env, auth);
  if (!who) return bad('sign in required', 401);
  if (!env.FILES) return bad('storage binding missing', 503);
  const uid = who.id;
  const q = (k) => url.searchParams.get(k) || '';

  if (!b && method === 'GET') {
    const prefix = q('prefix').replace(/^\/+/, '');
    const { results } = await env.DB.prepare(
      `SELECT path, size, updated_at FROM cloud_files WHERE user_id = ?1 AND substr(path, 1, ?2) = ?3
       ORDER BY path LIMIT 5000`
    ).bind(uid, prefix.length, prefix).all();
    return json({ ok: true, items: results || [] });
  }

  if (b === 'usage' && method === 'GET') {
    const acc = await env.DB.prepare(`SELECT * FROM cloud_accounts WHERE user_id = ?1`).bind(uid).first();
    const st = await storageBytes(env, uid);
    return json({ ok: true, ...st, free_gb: freeStorageGb(acc, env), max_gb: intSetting(env, 'CLOUD_MAX_STORAGE_GB', RULES.max_storage_gb) });
  }

  if (b === 'put' && method === 'PUT') {
    const path = cleanPath(q('path'));
    if (!path || path.endsWith('/')) return bad('bad path');
    const len = parseInt(request.headers.get('content-length') || '0', 10);
    if (len > RULES.upload_part_max_mb * 1e6) return bad('Too large for one request: use files/upload/start.', 413);
    if (len > (await quotaLeft(env, uid))) return bad('Cloud storage is full.', 413);
    const body = await request.arrayBuffer();
    await env.FILES.put(keyOf(uid, path), body);
    await recordFile(env, uid, path, body.byteLength);
    return json({ ok: true, path, size: body.byteLength }, 201);
  }

  if (b === 'upload' && c === 'start' && method === 'POST') {
    const body = await readJson(request);
    const path = cleanPath(body.path);
    if (!path || path.endsWith('/')) return bad('bad path');
    if ((Number(body.size) || 0) > (await quotaLeft(env, uid))) return bad('Cloud storage is full.', 413);
    const up = await env.FILES.createMultipartUpload(keyOf(uid, path));
    return json({ ok: true, upload_id: up.uploadId, path, part_size: 32 * 1024 * 1024 });
  }

  if (b === 'upload' && c === 'part' && method === 'PUT') {
    const path = cleanPath(q('path'));
    const n = parseInt(q('n'), 10);
    if (!path || !q('upload_id') || !(n >= 1 && n <= 10000)) return bad('path, upload_id and n are required');
    const up = env.FILES.resumeMultipartUpload(keyOf(uid, path), q('upload_id'));
    const part = await up.uploadPart(n, await request.arrayBuffer());
    return json({ ok: true, part: { partNumber: part.partNumber, etag: part.etag } });
  }

  if (b === 'upload' && c === 'complete' && method === 'POST') {
    const body = await readJson(request);
    const path = cleanPath(body.path);
    if (!path || !body.upload_id || !Array.isArray(body.parts) || !body.parts.length) return bad('path, upload_id and parts are required');
    const up = env.FILES.resumeMultipartUpload(keyOf(uid, path), String(body.upload_id));
    const parts = body.parts.map(p => ({ partNumber: parseInt(p.partNumber, 10), etag: String(p.etag) }))
                            .sort((x, y) => x.partNumber - y.partNumber);
    const obj = await up.complete(parts);
    const size = Number((obj && obj.size) || 0);
    await recordFile(env, uid, path, size);
    return json({ ok: true, path, size });
  }

  if (b === 'upload' && c === 'abort' && method === 'POST') {
    const body = await readJson(request);
    const path = cleanPath(body.path);
    if (!path || !body.upload_id) return bad('path and upload_id are required');
    try { await env.FILES.resumeMultipartUpload(keyOf(uid, path), String(body.upload_id)).abort(); } catch {}
    return json({ ok: true });
  }

  if (b === 'get' && (method === 'GET' || method === 'HEAD')) {
    const path = cleanPath(q('path'));
    if (!path) return bad('bad path');
    const row = await env.DB.prepare(`SELECT size FROM cloud_files WHERE user_id = ?1 AND path = ?2`).bind(uid, path).first();
    if (!row) return bad('not found', 404);
    const range = request.headers.get('range') || '';
    const m = /^bytes=(\d+)-(\d*)$/.exec(range);
    let opts, status = 200;
    const headers = { 'content-type': 'application/octet-stream', 'accept-ranges': 'bytes', 'cache-control': 'private, no-store',
                      'content-disposition': 'attachment; filename="' + path.split('/').pop().replace(/"/g, '') + '"' };
    if (m) {
      const start = parseInt(m[1], 10);
      const end = m[2] ? Math.min(parseInt(m[2], 10), row.size - 1) : row.size - 1;
      if (start >= row.size || end < start) return new Response(null, { status: 416, headers: { 'content-range': 'bytes */' + row.size } });
      opts = { range: { offset: start, length: end - start + 1 } };
      headers['content-range'] = `bytes ${start}-${end}/${row.size}`;
      headers['content-length'] = String(end - start + 1);
      status = 206;
    } else {
      headers['content-length'] = String(row.size);
    }
    if (method === 'HEAD') return new Response(null, { status, headers });
    const obj = await env.FILES.get(keyOf(uid, path), opts);
    if (!obj) return bad('not found', 404);
    return new Response(obj.body, { status, headers });
  }

  if (b === 'move' && method === 'POST') {
    const body = await readJson(request);
    const from = cleanPath(body.from), to = cleanPath(body.to);
    if (!from || !to || from.endsWith('/') || to.endsWith('/')) return bad('from and to must be file paths');
    const row = await env.DB.prepare(`SELECT size FROM cloud_files WHERE user_id = ?1 AND path = ?2`).bind(uid, from).first();
    if (!row) return bad('not found', 404);
    const obj = await env.FILES.get(keyOf(uid, from));
    if (!obj) return bad('not found', 404);
    await env.FILES.put(keyOf(uid, to), obj.body);
    await env.FILES.delete(keyOf(uid, from));
    await env.DB.prepare(`DELETE FROM cloud_files WHERE user_id = ?1 AND path = ?2`).bind(uid, from).run();
    await recordFile(env, uid, to, row.size);
    return json({ ok: true });
  }

  if (!b && method === 'DELETE') {
    const path = cleanPath(q('path'));
    if (!path) return bad('bad path');
    const folder = path.endsWith('/');
    const { results } = folder
      ? await env.DB.prepare(`SELECT path FROM cloud_files WHERE user_id = ?1 AND substr(path, 1, ?2) = ?3`).bind(uid, path.length, path).all()
      : await env.DB.prepare(`SELECT path FROM cloud_files WHERE user_id = ?1 AND path = ?2`).bind(uid, path).all();
    for (const r of results || []) {
      await env.FILES.delete(keyOf(uid, r.path));
      await env.DB.prepare(`DELETE FROM cloud_files WHERE user_id = ?1 AND path = ?2`).bind(uid, r.path).run();
    }
    return json({ ok: true, deleted: (results || []).length });
  }

  return bad('not found', 404);
}

/* ---------- jobs: a workflow run without a screen ----------- */

function publicJob(j) {
  return { id: j.id, name: j.name, machine: j.machine_type, state: j.state, progress: j.progress,
           error: j.error, result_path: j.result_path, created_at: j.created_at, queued_at: j.queued_at,
           started_at: j.started_at, finished_at: j.finished_at, session_id: j.session_id,
           log: j.log ? j.log.slice(-4000) : '' };
}

async function jobsRoute({ request, env, url, method, user, b, c, apiBase }) {
  if (!b && method === 'GET') {
    const { results } = await env.DB.prepare(
      `SELECT * FROM cloud_jobs WHERE user_id = ?1 ORDER BY created_at DESC LIMIT 100`
    ).bind(user.id).all();
    return json({ ok: true, items: (results || []).map(publicJob) });
  }

  if (!b && method === 'POST') {
    // The app creates the job, then uploads the graph and the
    // input files under jobs/<id>/in/, then calls submit.
    const body = await readJson(request);
    const inputs = Array.isArray(body.inputs) ? body.inputs.map(x => cleanPath(x)).filter(Boolean).slice(0, 500) : [];
    // files: every file to download on the machine, inputs and their
    // side files (.eeg and .vmrk of a .vhdr, .fdt of a .set ...).
    const files = Array.isArray(body.files) ? body.files.map(x => cleanPath(x)).filter(Boolean).slice(0, 2000) : inputs;
    for (const i of inputs) if (!files.includes(i)) files.push(i);
    const graph = cleanPath(body.graph || 'graph.json') || 'graph.json';
    const id = uuid();
    const spec = { graph, inputs, files, exports: body.exports !== false, plots: body.plots !== false,
                   timeout_minutes: clampInt(body.timeout_minutes, 1, 24 * 60, 6 * 60) };
    await env.DB.prepare(
      `INSERT INTO cloud_jobs (id, user_id, machine_type, name, state, spec) VALUES (?1,?2,?3,?4,'uploading',?5)`
    ).bind(id, user.id, String(body.machine || ''), String(body.name || 'Workflow').slice(0, 120), JSON.stringify(spec)).run();
    return json({ ok: true, id, prefix: 'jobs/' + id + '/in/' }, 201);
  }

  const job = b ? await env.DB.prepare(`SELECT * FROM cloud_jobs WHERE id = ?1 AND user_id = ?2`).bind(b, user.id).first() : null;
  if (!job) return bad('not found', 404);

  if (!c && method === 'GET') return json({ ok: true, job: publicJob(job) });

  if (c === 'cancel' && method === 'POST') {
    if (['done', 'failed', 'cancelled'].includes(job.state)) return json({ ok: true, job: publicJob(job) });
    await env.DB.prepare(
      `UPDATE cloud_jobs SET state = 'cancelled', finished_at = CASE WHEN state = 'running' THEN NULL ELSE datetime('now') END
       WHERE id = ?1`
    ).bind(job.id).run();
    return json({ ok: true });
  }

  if (c === 'submit' && method === 'POST') {
    if (job.state !== 'uploading') return bad('This job was already submitted.', 409);
    const body = await readJson(request);
    const machineId = String(body.machine || job.machine_type || 'cpu');
    const machine = await machineById(env, machineId);
    if (!machine) return bad('unknown machine');
    const spec = safeJson(job.spec, {});
    const prefix = 'jobs/' + job.id + '/in/';
    const have = await env.DB.prepare(
      `SELECT path FROM cloud_files WHERE user_id = ?1 AND substr(path, 1, ?2) = ?3`
    ).bind(user.id, prefix.length, prefix).all();
    const names = new Set((have.results || []).map(r => r.path.slice(prefix.length)));
    const missing = [spec.graph, ...(spec.files || spec.inputs || [])].filter(n => !names.has(n));
    if (missing.length) return bad('Files not uploaded yet: ' + missing.slice(0, 5).join(', '), 409);

    await env.DB.prepare(
      `UPDATE cloud_jobs SET state = 'queued', machine_type = ?1, queued_at = datetime('now') WHERE id = ?2`
    ).bind(machine.id, job.id).run();

    // Find or start the machine that will run it.
    const live = (await liveSessions(env, user.id)).filter(s => s.state !== 'stopping');
    const same = live.find(s => s.machine_type === machine.id);
    let session = same || null, started = false;
    if (!same) {
      const acc = await getAccount(env, user);
      const other = live[0];
      const why = await canStart(env, acc, machine, { switching: !!other });
      if (why) {
        await env.DB.prepare(`UPDATE cloud_jobs SET state = 'uploading' WHERE id = ?1`).bind(job.id).run();
        return bad(why, 409);
      }
      if (other && other.state === 'running' && other.mode === 'job') {
        session = await startSession(env, { user, machine, mode: 'job', waitFor: other.id, apiBase });
        if (session.state !== 'failed') {
          await env.DB.prepare(`UPDATE cloud_sessions SET replaced_by = ?1 WHERE id = ?2`).bind(session.id, other.id).run();
          // The old job machine stops once its current job is done.
        }
      } else if (other) {
        // A desktop machine is open on another type: the job waits
        // for a machine of its type, started alongside.
        session = await startSession(env, { user, machine, mode: 'job', apiBase });
      } else {
        session = await startSession(env, { user, machine, mode: 'job', apiBase });
      }
      if (session.state === 'failed') {
        await env.DB.prepare(`UPDATE cloud_jobs SET state = 'uploading' WHERE id = ?1`).bind(job.id).run();
        return bad(session.error, session.httpStatus || 502);
      }
      started = true;
    }
    const fresh = await env.DB.prepare(`SELECT * FROM cloud_jobs WHERE id = ?1`).bind(job.id).first();
    return json({ ok: true, job: publicJob(fresh), session: publicSession(session), started_machine: started });
  }

  return bad('not found', 404);
}

/* ---------- admin ------------------------------------------- */

async function adminRoute({ request, env, method, b, c, d }) {
  if (b === 'overview' && method === 'GET') {
    const live = await env.DB.prepare(
      `SELECT id, user_id, machine_type, mode, state, price_cents_h, cost_usd_h, billed_cents, created_at, ready_at, last_heartbeat_at
       FROM cloud_sessions WHERE state IN ('starting','running','stopping') ORDER BY created_at`
    ).all();
    const day = await env.DB.prepare(
      `SELECT kind, COALESCE(SUM(amount),0) AS total, COUNT(*) AS n FROM cloud_ledger
       WHERE created_at >= datetime('now','-1 day') GROUP BY kind`
    ).all();
    const month = await env.DB.prepare(
      `SELECT kind, COALESCE(SUM(amount),0) AS total, COUNT(*) AS n FROM cloud_ledger
       WHERE created_at >= datetime('now','-30 day') GROUP BY kind`
    ).all();
    const usage = await env.DB.prepare(
      `SELECT machine_type, COUNT(*) AS sessions, COALESCE(SUM(billed_cents),0) AS billed,
              COALESCE(SUM((julianday(COALESCE(stopped_at, datetime('now'))) - julianday(ready_at)) * 24 * cost_usd_h), 0) AS cost_usd
       FROM cloud_sessions WHERE ready_at IS NOT NULL AND created_at >= datetime('now','-30 day') GROUP BY machine_type`
    ).all();
    const machines = await env.DB.prepare(`SELECT * FROM cloud_machine_types ORDER BY sort`).all();
    return json({ ok: true, live: live.results || [], last_day: day.results || [], last_30_days: month.results || [],
                  usage_30_days: usage.results || [],
                  machines: (machines.results || []).map(m => ({ ...m, margin_share: Math.round(marginShare(m.price_cents_h, m.cost_usd_h) * 100) })) });
  }
  if (b === 'gift' && method === 'POST') {
    const body = await readJson(request);
    const cents = parseInt(body.cents, 10);
    if (!body.user_id || !cents) return bad('user_id and cents are required');
    await env.DB.prepare(`INSERT OR IGNORE INTO cloud_accounts (user_id) VALUES (?1)`).bind(String(body.user_id)).run();
    await addEntry(env, { userId: String(body.user_id), amount: cents, kind: cents > 0 ? 'gift' : 'correction',
                          ref: uuid(), note: String(body.note || 'Added by support') });
    return json({ ok: true, balance_cents: await balanceOf(env, String(body.user_id)) });
  }
  if (b === 'machines' && c && method === 'POST') {
    const body = await readJson(request);
    const m = await machineById(env, c);
    if (!m) return bad('not found', 404);
    const price = body.price_cents_h !== undefined ? clampInt(body.price_cents_h, 1, 100000, m.price_cents_h) : m.price_cents_h;
    const enabled = body.enabled !== undefined ? (body.enabled ? 1 : 0) : m.enabled;
    await env.DB.prepare(`UPDATE cloud_machine_types SET price_cents_h = ?1, enabled = ?2, note = ?3, updated_at = datetime('now') WHERE id = ?4`)
      .bind(price, enabled, body.note !== undefined ? String(body.note).slice(0, 200) : m.note, c).run();
    return json({ ok: true, machine: await machineById(env, c) });
  }
  if (b === 'block' && method === 'POST') {
    const body = await readJson(request);
    if (!body.user_id) return bad('user_id is required');
    await env.DB.prepare(`INSERT OR IGNORE INTO cloud_accounts (user_id) VALUES (?1)`).bind(String(body.user_id)).run();
    await env.DB.prepare(`UPDATE cloud_accounts SET blocked = ?1, blocked_reason = ?2 WHERE user_id = ?3`)
      .bind(body.blocked ? 1 : 0, String(body.reason || ''), String(body.user_id)).run();
    if (body.blocked) {
      for (const s of await liveSessions(env, String(body.user_id))) await requestStop(env, s, 'blocked');
    }
    return json({ ok: true });
  }
  if (b === 'sessions' && c && d === 'stop' && method === 'POST') {
    const s = await env.DB.prepare(`SELECT * FROM cloud_sessions WHERE id = ?1`).bind(c).first();
    if (!s) return bad('not found', 404);
    const body = await readJson(request);
    if (body.force) await finalize(env, s, 'admin', Date.now());
    else await requestStop(env, s, 'admin');
    return json({ ok: true });
  }
  if (b === 'prices' && method === 'POST') {
    return json({ ok: true, report: await syncPrices(env) });
  }
  return bad('not found', 404);
}
