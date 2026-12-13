/* ============================================================
   _middleware.js

   Runs before every request. Four jobs:
     - rate limiting on /api, before any handler touches the database
     - security headers
     - CORS for the desktop application
     - catching anything a handler throws, so a crash becomes a
       logged error and a JSON response rather than a blank page
   ============================================================ */

const SECURITY_HEADERS = {
  'x-content-type-options': 'nosniff',
  'x-frame-options': 'DENY',
  'referrer-policy': 'strict-origin-when-cross-origin',
  'permissions-policy': 'geolocation=(), microphone=(), camera=(), payment=(), usb=()',
  'strict-transport-security': 'max-age=31536000; includeSubDomains',
  'cross-origin-opener-policy': 'same-origin',
};

/* Limits per minute and per IP address. Reads are generous,
   writes tight, and file uploads counted separately,
   because a legitimate 200 MB upload must not count as
   sixty requests. */
const LIMITS = [
  { test: (p, m) => p.startsWith('/api/files/') && m === 'PUT', max: 20,  window: 10, name: 'upload' },
  // Cloud storage sends big files in parts of 32 MB, and each rented
  // machine reports every 30 seconds: neither must use the write limit.
  { test: (p, m) => p.startsWith('/api/cloud/files/') && m === 'PUT', max: 2000, window: 10, name: 'cloud-upload' },
  { test: (p) => p.startsWith('/api/cloud/agent/') || p.startsWith('/api/cloud/files/'), max: 600, window: 1, name: 'cloud-agent' },
  { test: (p) => p.startsWith('/api/cloud/webhooks/') || p.startsWith('/api/cloud/internal/'), max: 600, window: 1, name: 'cloud-hooks' },
  { test: (p, m) => p.startsWith('/api/') && m !== 'GET',        max: 60,  window: 1,  name: 'write' },
  { test: (p) => p.startsWith('/api/errors'),                    max: 30,  window: 1,  name: 'errors' },
  { test: (p) => p.startsWith('/api/'),                          max: 300, window: 1,  name: 'read' },
];

async function limit(env, key, max, windowMinutes) {
  if (!env.DB) return { ok: true };
  const bucket = new Date(
    Math.floor(Date.now() / (windowMinutes * 60000)) * windowMinutes * 60000
  ).toISOString();
  try {
    const row = await env.DB.prepare(
      `SELECT count, window FROM rate_limits WHERE key = ?1`
    ).bind(key).first();
    if (!row || row.window !== bucket) {
      await env.DB.prepare(
        `INSERT INTO rate_limits (key, count, window) VALUES (?1,1,?2)
         ON CONFLICT(key) DO UPDATE SET count = 1, window = ?2`
      ).bind(key, bucket).run();
      return { ok: true, remaining: max - 1, reset: bucket };
    }
    if (row.count >= max) return { ok: false, remaining: 0, reset: bucket };
    await env.DB.prepare(`UPDATE rate_limits SET count = count + 1 WHERE key = ?1`)
          .bind(key).run();
    return { ok: true, remaining: max - row.count - 1, reset: bucket };
  } catch {
    // If the counter itself fails, the request goes through. A failure of the
    // limiter must not close the site.
    return { ok: true };
  }
}

export async function onRequest(context) {
  const { request, env, next } = context;
  const url = new URL(request.url);
  const path = url.pathname;
  const isApi = path.startsWith('/api/');

  if (request.method === 'OPTIONS' && isApi) {
    return new Response(null, {
      status: 204,
      headers: {
        'access-control-allow-origin': '*',
        'access-control-allow-methods': 'GET,POST,PUT,PATCH,DELETE,OPTIONS',
        'access-control-allow-headers': 'authorization,content-type,x-monitor-key',
        'access-control-max-age': '86400',
      },
    });
  }

  /* ---------- rate limiting ---------- */
  if (isApi) {
    const ip = request.headers.get('cf-connecting-ip') || 'unknown';
    const rule = LIMITS.find(r => r.test(path, request.method));
    if (rule) {
      const r = await limit(env, `${rule.name}:${ip}`, rule.max, rule.window);
      if (!r.ok) {
        return new Response(JSON.stringify({
          ok: false,
          error: `Too many requests. The limit is ${rule.max} per ` +
                 `${rule.window} minute${rule.window > 1 ? 's' : ''}.`,
        }), {
          status: 429,
          headers: {
            'content-type': 'application/json; charset=utf-8',
            'retry-after': String(rule.window * 60),
            'x-ratelimit-limit': String(rule.max),
            'x-ratelimit-remaining': '0',
            'access-control-allow-origin': '*',
            ...SECURITY_HEADERS,
          },
        });
      }
      context.data = context.data || {};
      context.data.rateLimit = { rule: rule.name, remaining: r.remaining };
    }
  }

  /* ---------- run the handler, catch anything it throws ---------- */
  let response;
  try {
    response = await next();
  } catch (err) {
    // An uncaught error becomes a blank page for
    // the user and nothing at all for us. Here it becomes
    // both: a readable response and a row in error_log.
    const ref = crypto.randomUUID().slice(0, 8);
    // Visible in "wrangler pages deployment tail" and in the logs
    // of the dashboard, even when the database itself is down.
    // A database constraint is not a failure: it is a
    // request that is refused. The visitor must know what to change, and
    // error_log keeps only real failures.
    const known = isApi && classifyDbError(err);
    if (!known) {
      console.error('[api] ' + request.method + ' ' + path + ' ref=' + ref + ' ' +
                    String((err && err.stack) || err));
      context.waitUntil(logWorkerError(env, err, request, path, ref));
    } else {
      console.warn('[api] refused ' + request.method + ' ' + path + ' ref=' + ref + ' ' +
                   String((err && err.message) || err));
    }
    if (known) {
      return new Response(JSON.stringify({ ok: false, error: known.error, ref }), {
        status: known.status,
        headers: { 'content-type': 'application/json; charset=utf-8',
                   'access-control-allow-origin': '*', ...SECURITY_HEADERS },
      });
    }

    const body = isApi
      ? JSON.stringify({ ok: false, error: 'Something failed on our side. It has been logged (ref ' + ref + ').', ref })
      : '<!doctype html><meta charset="utf-8"><title>Error</title>' +
        '<body style="font-family:system-ui;max-width:40em;margin:80px auto;padding:0 20px">' +
        '<h1>Something failed on our side</h1>' +
        '<p>It has been logged and we will see it. Try again in a moment.</p>' +
        '<p><a href="/">Back to the site</a> / <a href="/status/">Status</a></p></body>';
    return new Response(body, {
      status: 500,
      headers: {
        'content-type': isApi ? 'application/json; charset=utf-8' : 'text/html; charset=utf-8',
        ...(isApi ? { 'access-control-allow-origin': '*' } : {}),
        ...SECURITY_HEADERS,
      },
    });
  }

  /* ---------- headers on the way out ---------- */
  const headers = new Headers(response.headers);
  for (const [k, v] of Object.entries(SECURITY_HEADERS)) headers.set(k, v);
  if (isApi) {
    headers.set('access-control-allow-origin', '*');
    if (context.data && context.data.rateLimit) {
      headers.set('x-ratelimit-remaining', String(context.data.rateLimit.remaining));
    }
  }

  // A 5xx response from a handler also counts as an error.
  if (response.status >= 500) {
    context.waitUntil(logWorkerError(
      env, new Error(`handler returned ${response.status}`), request, path));
  }

  return new Response(response.body, { status: response.status,
                                       statusText: response.statusText, headers });
}

/* SQLite constraint errors, translated into a useful response. */
function classifyDbError(err) {
  const m = String((err && err.message) || err);
  if (/UNIQUE constraint failed/i.test(m)) {
    return { status: 409, error: 'That already exists. Change the name, slug or version and try again.' };
  }
  if (/NOT NULL constraint failed|CHECK constraint failed|D1_TYPE_ERROR|datatype mismatch/i.test(m)) {
    return { status: 400, error: 'Some fields are missing or have the wrong type.' };
  }
  if (/FOREIGN KEY constraint failed/i.test(m)) {
    return { status: 404, error: 'What this refers to no longer exists.' };
  }
  return null;
}

async function logWorkerError(env, err, request, path, ref) {
  if (!env.DB) return;
  try {
    const message = String((err && err.message) || err).slice(0, 500);
    // The reference goes into the stack, not the message: the message
    // serves as a fingerprint, and identical errors must group together.
    const stack = ((ref ? 'ref ' + ref + '\n' : '') + String((err && err.stack) || '')).slice(0, 4000);
    const raw = ['worker', message, path].join('|');
    const digest = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(raw));
    const fp = [...new Uint8Array(digest)].map(b => b.toString(16).padStart(2, '0')).join('');

    await env.DB.prepare(
      `INSERT INTO error_log (id, side, kind, message, stack, page, colo, fingerprint)
       VALUES (lower(hex(randomblob(16))), 'worker', ?1, ?2, ?3, ?4, ?5, ?6)
       ON CONFLICT(fingerprint) DO UPDATE SET
         count = count + 1, at = datetime('now'), resolved = 0`
    ).bind(request.method, message, stack, path,
           request.cf ? String(request.cf.colo) : '', fp).run();
  } catch {
    // If recording the error fails, there is nothing left to
    // do: the failure of the recording is not recorded.
  }
}
