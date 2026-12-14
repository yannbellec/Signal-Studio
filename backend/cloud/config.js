/* ============================================================
   backend/cloud/config.js - what Signal Studio Cloud sells

   Every price is in US cents (prices are in US dollars). Every
   provider cost is in US dollars per hour, the way RunPod bills it.

   The machine list here is only the starting point. It is copied
   into the table cloud_machine_types on first use, and from then
   on the table is the truth: an administrator can change a price
   or disable a machine without a deploy, and the daily price
   check can disable a machine whose cost went up.
   ============================================================ */

export const MACHINES = [
  { id: 'cpu', label: 'CPU 8 cores', kind: 'cpu', gpu_type_id: '', cpu_flavor: 'cpu5c',
    vcpu: 8, ram_gb: 16, vram_gb: 0, cost_usd_h: 0.24, price_cents_h: 79, image: 'cpu', sort: 10,
    note: 'Import, preprocessing, epochs, statistics and plots. No GPU.' },
  { id: 'gpu-standard', label: 'GPU Standard (RTX A4000, 16 GB)', kind: 'gpu', gpu_type_id: 'NVIDIA RTX A4000', cpu_flavor: '',
    vcpu: 8, ram_gb: 30, vram_gb: 16, cost_usd_h: 0.25, price_cents_h: 99, image: 'gpu', sort: 20,
    note: 'Small deep learning models such as EEGNet and ShallowConvNet.' },
  { id: 'gpu-pro', label: 'GPU Pro (A40, 48 GB)', kind: 'gpu', gpu_type_id: 'NVIDIA A40', cpu_flavor: '',
    vcpu: 9, ram_gb: 48, vram_gb: 48, cost_usd_h: 0.59, price_cents_h: 209, image: 'gpu', sort: 30,
    note: 'Larger models and long recordings that need a lot of GPU memory.' },
  { id: 'gpu-power', label: 'GPU Power (L40S, 48 GB)', kind: 'gpu', gpu_type_id: 'NVIDIA L40S', cpu_flavor: '',
    vcpu: 12, ram_gb: 62, vram_gb: 48, cost_usd_h: 1.09, price_cents_h: 349, image: 'gpu', sort: 40,
    note: 'Faster training than the A40 with the same memory.' },
  { id: 'gpu-max', label: 'GPU Max (A100, 80 GB)', kind: 'gpu', gpu_type_id: 'NVIDIA A100 80GB PCIe', cpu_flavor: '',
    vcpu: 8, ram_gb: 117, vram_gb: 80, cost_usd_h: 2.09, price_cents_h: 649, image: 'gpu', sort: 50,
    note: 'Foundation models for EEG and very large datasets.' },
  { id: 'gpu-ultra', label: 'GPU Ultra (H100, 80 GB)', kind: 'gpu', gpu_type_id: 'NVIDIA H100 PCIe', cpu_flavor: '',
    vcpu: 16, ram_gb: 188, vram_gb: 80, cost_usd_h: 2.89, price_cents_h: 879, image: 'gpu', sort: 60,
    note: 'The fastest machine. For the heaviest training runs.' },
];

/* Credit packs. "cents" is what lands on the balance. The
   Paddle price id of each pack is read from the environment
   (PADDLE_PRICE_10 ...), because it differs between the sandbox
   and the live account. */
export const PACKS = [
  { id: '10',  cents: 1000,  env: 'PADDLE_PRICE_10' },
  { id: '20',  cents: 2000,  env: 'PADDLE_PRICE_20' },
  { id: '50',  cents: 5000,  env: 'PADDLE_PRICE_50' },
  { id: '100', cents: 10000, env: 'PADDLE_PRICE_100' },
];

/* The optional monthly plan. Each paid month adds PLUS_CREDIT
   cents of credit and raises the free storage. */
export const PLUS = {
  id: 'plus', label: 'Cloud Plus', price_cents_month: 1900,
  credit_cents: 2000, free_storage_gb: 50, env: 'PADDLE_PRICE_PLUS',
};

export const RULES = {
  free_storage_gb: 5,              // free storage without the plan
  storage_cents_gb_month: 10,      // price above the free storage
  max_storage_gb: 500,             // hard limit per user
  min_start_minutes: 10,           // balance needed to start a machine
  low_balance_minutes: 10,         // the app warns below this
  trial_cents: 200,                // bonus added to the first purchase
  credit_months: 12,               // bought credit expires after this
  starting_timeout_min: 15,        // a machine that never answers is dropped
  heartbeat_timeout_min: 3,        // a machine that stops answering is dropped
  stopping_timeout_min: 3,         // time given to save before a forced stop
  job_idle_stop_min: 2,            // job machine with nothing left to do
  idle_minutes_default: 30,        // desktop machine with nobody using it
  idle_minutes_max: 240,
  connect_token_minutes: 5,        // lifetime of the link that opens a session
  link_code_minutes: 10,           // lifetime of the desktop sign-in code
  desktop_token_days: 365,
  min_margin_share: 0.40,          // below this share kept, a machine is disabled
  fees_share: 0.07,                // payment fees, about 5 % + 0.50 USD on small packs
  fx_buffer: 1.05,                 // safety margin on the provider cost (both are in USD)
  upload_part_max_mb: 95,          // Workers accept 100 MB per request
};

/* RunPod Secure Cloud data centres in the European Union and
   the EEA. Client EEG data never leaves them. Overridable with
   CLOUD_DATACENTERS (comma separated). */
export const EU_DATACENTERS = ['EU-RO-1', 'EU-SE-1', 'EU-NL-1', 'EU-FR-1', 'EU-CZ-1', 'EUR-IS-1', 'EUR-IS-2'];

/* Docker images. Overridable with CLOUD_IMAGE_CPU / CLOUD_IMAGE_GPU. */
export const IMAGES = {
  cpu: 'signalstudio/cloud:cpu',
  gpu: 'signalstudio/cloud:gpu',
};

export function setting(env, name, fallback) {
  const v = env && env[name];
  return v === undefined || v === null || v === '' ? fallback : v;
}

export function intSetting(env, name, fallback) {
  const v = parseInt(setting(env, name, ''), 10);
  return Number.isFinite(v) ? v : fallback;
}

/* Share of the price we keep after the provider cost, a safety
   margin on the exchange rate and the payment fees. */
export function marginShare(priceCentsH, costUsdH) {
  const price = priceCentsH / 100;
  if (price <= 0) return 0;
  const kept = price - RULES.fx_buffer * costUsdH - RULES.fees_share * price;
  return kept / price;
}
