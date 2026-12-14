# Signal Studio Cloud

Paid, optional: the full Signal Studio running on a rented machine (CPU or GPU)
in a European data centre, billed per minute from prepaid credit.

## Pieces

| Where | What |
| --- | --- |
| `backend/cloud/` | The API under `/api/cloud/...` (router, ledger, sessions, provider, payments). |
| `backend/d1/migrate-010-cloud.sql` | The tables. The API also creates them on first use. |
| `cloud/`, `assets/js/cloud*.js`, `assets/css/cloud.css` | The pages: `/cloud/`, `/cloud/pay/`, `/cloud/link/`, `/cloud/session/`. |
| `workers/cloud-cron/` | A Worker that calls the sweep every minute. |
| `docker/cloud/` | The machine image: the app, the Selkies desktop, the guard and the agent. |
| `.github/workflows/cloud-image.yml` | Builds and pushes the CPU and GPU images. |
| `tools/cloud_smoke.mjs` | The whole flow on SQLite, in CI. |

The desktop app side (Cloud tab in the left bar, `scripts/cloud_client.py`) is in
the application repository.

## Money

* Every amount is in US cents (prices are in US dollars). The balance is the sum of `cloud_ledger`, where rows are only added.
* Each row has a `kind` and a `ref`, unique together: a webhook or a heartbeat received twice adds nothing.
* A machine is billed per started minute from the agent's hello to the stop:
  `owed = round(minutes x price_per_hour / 60)`, written as the difference with what was already billed.
* Storage above the free amount: 10 cents per GB per month, counted once a day.
* Bought credit expires after 12 months, oldest first.
* A machine type is disabled automatically when the provider cost leaves less than 40 % of the price
  (after a 5 % safety margin on the provider cost and 7 % payment fees). It is never re-enabled automatically.

## Settings of the Pages project

Secrets (Settings > Variables and secrets, type Secret):

| Name | What |
| --- | --- |
| `RUNPOD_API_KEY` | RunPod API key with read and write on pods. |
| `PADDLE_API_KEY` | Paddle server API key. |
| `PADDLE_WEBHOOK_SECRET` | Secret of the Paddle notification destination. |
| `CLOUD_CRON_SECRET` | A long random string, the same in the cron Worker. |

Variables (plain text):

| Name | Default | What |
| --- | --- | --- |
| `PADDLE_CLIENT_TOKEN` | | Paddle client-side token, used by `/cloud/pay/`. |
| `PADDLE_ENV` | `live` | `sandbox` to test with the Paddle sandbox. |
| `PADDLE_PRICE_10`, `_20`, `_50`, `_100` | | Paddle price ids of the four credit packs. |
| `PADDLE_PRICE_PLUS` | | Paddle price id of Cloud Plus (monthly). |
| `CLOUD_IMAGE_CPU` | `signalstudio/cloud:cpu` | Image of the CPU machine. |
| `CLOUD_IMAGE_GPU` | `signalstudio/cloud:gpu` | Image of the GPU machines. |
| `RUNPOD_REGISTRY_AUTH_ID` | | Only if the images are private: RunPod registry credential id. |
| `CLOUD_DATACENTERS` | EU list | Comma separated RunPod data centre ids. |
| `CLOUD_DISK_GB` | `60` | Disk of each machine. |
| `CLOUD_CUDA_VERSIONS` | `12.8,12.9,13.0` | CUDA versions accepted on GPU hosts. |
| `CLOUD_TRIAL_CENTS` | `200` | Welcome bonus on the first purchase. |
| `CLOUD_FREE_STORAGE_GB` | `5` | Free storage without Cloud Plus. |
| `CLOUD_MAX_STORAGE_GB` | `500` | Hard limit per user. |
| `CLOUD_REQUIRE_PAYMENT` | `1` | `0` lets users start machines before any purchase (staging only). |
| `CLOUD_PROVIDER` | | `mock` fakes the machines (staging and tests). |
| `CLOUD_PAYMENTS` | | `mock` fakes the payments (staging and tests). |

## Paddle

1. Products: one product "Signal Studio Cloud credit" with four one-time prices in US dollars (10, 20, 50, 100 USD),
   and one product "Cloud Plus" with a monthly price of 19 USD.
2. Checkout settings: default payment link `https://eeg.studio/cloud/pay/`, and the domain
   `eeg.studio` approved.
3. Notifications: destination `https://eeg.studio/api/cloud/webhooks/paddle` with the events
   `transaction.completed`, `transaction.paid`, `subscription.created`, `subscription.updated`,
   `subscription.canceled`, `adjustment.created`, `adjustment.updated`.
4. Copy the API key, the client-side token, the notification secret and the price ids into the
   Pages settings above.

## RunPod

1. Create an API key (Settings > API Keys) and put it in `RUNPOD_API_KEY`.
2. Add credit to the RunPod account. Machines are always ordered on Secure Cloud, never Community Cloud.

## Images

Set the repository secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`, then run
Actions > Cloud image. It installs the newest `_amd64.deb` published in
`NeuraCrypt/signalstudio-releases` (releases and pre-releases). If none is
published there, give the address of a `.deb` in the `deb_url` field of the run,
or in the repository variable `CLOUD_DEB_URL`. Run it again after each Linux release.

## Clock

    cd workers/cloud-cron
    npx wrangler secret put CLOUD_CRON_SECRET
    npx wrangler deploy

## Database

    npx wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-010-cloud.sql

## Tests

    node tools/build_cloud_schema.mjs --check
    node --no-warnings tools/cloud_smoke.mjs
    node --no-warnings workers/cloud-cron/test.mjs
    python3 -m unittest discover -s docker/cloud/tests
