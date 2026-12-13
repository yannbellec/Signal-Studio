/* ============================================================
   workers/cloud-cron - the clock of Signal Studio Cloud

   Cloudflare Pages cannot run code on a schedule. This tiny
   Worker can: every minute it calls the sweep of the site API,
   which stops machines that went silent, finishes stops that
   hang, and once a day bills storage, removes expired credit and
   reads the provider prices.

   Deploy (once):
     cd workers/cloud-cron
     npx wrangler secret put CLOUD_CRON_SECRET   (same value as on the Pages project)
     npx wrangler deploy
   ============================================================ */

export async function runSweep(env, fetchImpl = fetch) {
  const base = (env.SWEEP_URL || 'https://eeg.studio/api/cloud/internal/sweep');
  const r = await fetchImpl(base, {
    method: 'POST',
    headers: { 'x-cloud-cron': env.CLOUD_CRON_SECRET || '', 'content-type': 'application/json' },
    body: '{}',
  });
  const text = await r.text();
  if (!r.ok) throw new Error('sweep answered ' + r.status + ': ' + text.slice(0, 300));
  return text;
}

export default {
  async scheduled(event, env, ctx) {
    ctx.waitUntil(runSweep(env).then(
      (t) => console.log('[cloud-cron] ' + t.slice(0, 500)),
      (e) => console.error('[cloud-cron] ' + e.message)));
  },
  // A GET shows the Worker is alive, without running anything.
  async fetch() {
    return new Response('Signal Studio Cloud clock. Runs every minute.', { headers: { 'content-type': 'text/plain' } });
  },
};
