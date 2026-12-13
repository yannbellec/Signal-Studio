/* Checks that the clock sends the secret and reports failures. */
import { runSweep } from './index.js';
let seen = null;
const ok = async (url, init) => { seen = { url, init }; return new Response('{"ok":true}'); };
await runSweep({ CLOUD_CRON_SECRET: 's3cret', SWEEP_URL: 'https://x.test/sweep' }, ok);
if (seen.init.headers['x-cloud-cron'] !== 's3cret' || seen.url !== 'https://x.test/sweep') { console.log('FAIL secret not sent'); process.exit(1); }
let threw = false;
try { await runSweep({}, async () => new Response('no', { status: 403 })); } catch { threw = true; }
if (!threw) { console.log('FAIL a refused sweep must throw'); process.exit(1); }
console.log('cloud cron ok');
