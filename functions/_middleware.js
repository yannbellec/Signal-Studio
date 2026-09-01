/* ============================================================
   functions/_middleware.js

   Runs in front of every Pages Function. Three jobs:
     - security headers on every response
     - CORS, but only for the desktop application, which is the
       one client that is not same-origin
     - a single place to turn an unexpected exception into a
       JSON error instead of a Cloudflare error page, so the
       site can show "catalog offline" rather than a raw fetch
       failure in the middle of a grid
   ============================================================ */

const SECURITY_HEADERS = {
  'x-content-type-options': 'nosniff',
  'referrer-policy': 'strict-origin-when-cross-origin',
  'permissions-policy': 'geolocation=(), microphone=(), camera=()',
};

export async function onRequest(context) {
  const { request } = context;
  const url = new URL(request.url);
  const isApi = url.pathname.startsWith('/api/');

  // The desktop app sends no Origin (it is a Python process), so
  // this only ever matters for browsers.
  if (isApi && request.method === 'OPTIONS') {
    return new Response(null, {
      status: 204,
      headers: {
        'access-control-allow-origin': '*',
        'access-control-allow-methods': 'GET,POST,PATCH,DELETE,PUT,OPTIONS',
        'access-control-allow-headers': 'authorization,content-type,x-client',
        'access-control-max-age': '86400',
      },
    });
  }

  let response;
  try {
    response = await context.next();
  } catch (err) {
    if (!isApi) throw err;
    response = new Response(
      JSON.stringify({ ok: false, error: 'internal', detail: String(err && err.message || err) }),
      { status: 500, headers: { 'content-type': 'application/json' } }
    );
  }

  response = new Response(response.body, response);
  for (const [k, v] of Object.entries(SECURITY_HEADERS)) response.headers.set(k, v);
  if (isApi) {
    response.headers.set('access-control-allow-origin', '*');
    response.headers.set('vary', 'origin');
  }
  return response;
}
