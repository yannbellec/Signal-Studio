/* ============================================================
   backend/cloud/paddle.js - payments

   Paddle is the "merchant of record": Paddle sells the credit to
   the customer, collects and pays the VAT of every country, and
   pays us what is left. We never see a card number.

   Three things happen here:
     1. createCheckout: asks Paddle for a payment page for one
        pack (or for the monthly plan) and returns its address.
     2. verifyWebhook: checks that a call really comes from Paddle.
     3. handleEvent: turns a Paddle event into ledger rows.

   Credit is only ever added from a verified webhook, never from
   the browser coming back from the payment page.

   Paddle documentation:
     Transactions  https://developer.paddle.com/api-reference/transactions/create-transaction
     Webhooks      https://developer.paddle.com/webhooks/signature-verification
   ============================================================ */
import { PACKS, PLUS, RULES, setting, intSetting } from './config.js';
import { hmacHex, safeEqual, sqlTime } from './util.js';
import { addEntry, creditExpiry } from './ledger.js';

export function paymentsMode(env) {
  const m = setting(env, 'CLOUD_PAYMENTS', '');
  if (m) return m;                          // 'mock' in tests
  return env && env.PADDLE_API_KEY ? 'paddle' : 'none';
}

function apiBase(env) {
  return setting(env, 'PADDLE_ENV', 'live') === 'sandbox'
    ? 'https://sandbox-api.paddle.com' : 'https://api.paddle.com';
}

async function paddle(env, method, path, body) {
  const r = await fetch(apiBase(env) + path, {
    method,
    headers: { authorization: 'Bearer ' + env.PADDLE_API_KEY, 'content-type': 'application/json' },
    body: body ? JSON.stringify(body) : undefined,
  });
  const j = await r.json().catch(() => ({}));
  if (!r.ok) {
    const msg = (j && j.error && (j.error.detail || j.error.code)) || ('HTTP ' + r.status);
    throw Object.assign(new Error('Payment provider error: ' + msg), { status: 502 });
  }
  return j.data;
}

export function packById(id) {
  return PACKS.find(p => p.id === String(id)) || null;
}

/* Returns { url } of the payment page. */
export async function createCheckout(env, { user, account, pack, plan, returnUrl }) {
  const mode = paymentsMode(env);
  const custom = { user_id: user.id, pack: pack ? pack.id : '', plan: plan ? PLUS.id : '' };
  if (mode === 'mock') {
    return { url: returnUrl + (returnUrl.includes('?') ? '&' : '?') + 'mock_checkout=' + encodeURIComponent(JSON.stringify(custom)), mock: true };
  }
  if (mode !== 'paddle') {
    throw Object.assign(new Error('Payments are not configured on this server yet.'), { status: 503 });
  }
  const priceId = env[plan ? PLUS.env : pack.env];
  if (!priceId) throw Object.assign(new Error('This pack has no price on the payment provider yet.'), { status: 503 });
  const body = {
    items: [{ price_id: priceId, quantity: 1 }],
    custom_data: custom,
    collection_mode: 'automatic',
    checkout: { url: returnUrl },
  };
  if (account.billing_customer_id) body.customer_id = account.billing_customer_id;
  const txn = await paddle(env, 'POST', '/transactions', body);
  const url = txn && txn.checkout && txn.checkout.url;
  if (!url) throw Object.assign(new Error('The payment provider did not return a payment page.'), { status: 502 });
  return { url, id: txn.id };
}

export async function cancelPlan(env, account) {
  if (!account.plan_subscription_id) return false;
  if (paymentsMode(env) !== 'paddle') return true;
  await paddle(env, 'POST', '/subscriptions/' + encodeURIComponent(account.plan_subscription_id) + '/cancel',
               { effective_from: 'next_billing_period' });
  return true;
}

/* Paddle-Signature: ts=1671552777;h1=eb4d0dc8853be92b7f063b9f3ba5233eb920a09459b6e6b2c26705b4364db151
   h1 = HMAC-SHA256(secret, ts + ":" + raw body). The time must be
   recent, so a recorded call cannot be replayed days later. */
export async function verifyWebhook(env, request, raw) {
  const secret = env.PADDLE_WEBHOOK_SECRET;
  if (!secret) return false;
  const header = request.headers.get('paddle-signature') || '';
  const parts = Object.fromEntries(header.split(';').map(kv => kv.split('=').map(s => s.trim())).filter(x => x.length === 2));
  const ts = parseInt(parts.ts, 10);
  if (!ts || !parts.h1) return false;
  const tolerance = intSetting(env, 'PADDLE_WEBHOOK_TOLERANCE_S', 300);
  if (Math.abs(Date.now() / 1000 - ts) > tolerance) return false;
  const expect = await hmacHex(secret, ts + ':' + raw);
  return safeEqual(expect, parts.h1);
}

/* Returns a short text saying what was done, for the logs. */
export async function handleEvent(env, event) {
  const type = String(event.event_type || '');
  const d = event.data || {};
  const custom = d.custom_data || {};

  if (type === 'transaction.completed' || type === 'transaction.paid') {
    // "paid" arrives first and "completed" when Paddle has processed
    // the payment. Both are accepted: the ref makes it count once.
    const userId = String(custom.user_id || '');
    if (!userId) return 'ignored: no user';
    await env.DB.prepare(`INSERT OR IGNORE INTO cloud_accounts (user_id) VALUES (?1)`).bind(userId).run();
    if (d.customer_id) {
      await env.DB.prepare(`UPDATE cloud_accounts SET billing_customer_id = ?1, updated_at = datetime('now') WHERE user_id = ?2`)
        .bind(String(d.customer_id), userId).run();
    }
    let cents = 0, kind = 'purchase', note = '';
    if (d.subscription_id || custom.plan === PLUS.id) {
      cents = PLUS.credit_cents; kind = 'plan'; note = PLUS.label + ' monthly credit';
    } else {
      const pack = packById(custom.pack);
      if (!pack) return 'ignored: unknown pack';
      cents = pack.cents; note = 'Credit pack ' + pack.id + ' EUR';
    }
    const added = await addEntry(env, { userId, amount: cents, kind, ref: d.id, note, expiresAt: creditExpiry() });
    // The first payment proves a working card: from now on the
    // user can start machines. The trial bonus is given once.
    await env.DB.prepare(`UPDATE cloud_accounts SET card_verified = 1, updated_at = datetime('now') WHERE user_id = ?1`)
      .bind(userId).run();
    const acc = await env.DB.prepare(`SELECT trial_granted FROM cloud_accounts WHERE user_id = ?1`).bind(userId).first();
    const trial = intSetting(env, 'CLOUD_TRIAL_CENTS', RULES.trial_cents);
    if (acc && !acc.trial_granted && trial > 0) {
      await addEntry(env, { userId, amount: trial, kind: 'gift', ref: 'trial:' + userId, note: 'Welcome bonus', expiresAt: creditExpiry() });
      await env.DB.prepare(`UPDATE cloud_accounts SET trial_granted = 1 WHERE user_id = ?1`).bind(userId).run();
    }
    return added ? 'credited ' + cents : 'already credited';
  }

  if (type.startsWith('subscription.')) {
    const userId = String(custom.user_id || '');
    if (!userId) return 'ignored: no user';
    await env.DB.prepare(`INSERT OR IGNORE INTO cloud_accounts (user_id) VALUES (?1)`).bind(userId).run();
    const status = String(d.status || '');
    const live = ['active', 'trialing', 'past_due'].includes(status);
    const period = d.current_billing_period || {};
    const until = period.ends_at ? sqlTime(Date.parse(period.ends_at)) : null;
    await env.DB.prepare(
      `UPDATE cloud_accounts SET plan = ?1, plan_subscription_id = ?2, plan_until = ?3, updated_at = datetime('now')
       WHERE user_id = ?4`
    ).bind(live ? PLUS.id : '', String(d.id || ''), until, userId).run();
    return 'plan ' + (live ? 'on' : 'off');
  }

  if (type === 'adjustment.created' || type === 'adjustment.updated') {
    // A refund approved by Paddle takes back the credit of that
    // purchase, but never more than the user still has.
    if (d.action !== 'refund' || d.status !== 'approved') return 'ignored: not an approved refund';
    const row = await env.DB.prepare(
      `SELECT user_id, amount FROM cloud_ledger WHERE ref = ?1 AND kind IN ('purchase','plan')`
    ).bind(String(d.transaction_id || '')).first();
    if (!row) return 'ignored: unknown transaction';
    const bal = await env.DB.prepare(`SELECT COALESCE(SUM(amount),0) AS b FROM cloud_ledger WHERE user_id = ?1`).bind(row.user_id).first();
    const take = Math.max(0, Math.min(row.amount, Number(bal.b || 0)));
    await addEntry(env, { userId: row.user_id, amount: -take, kind: 'refund', ref: String(d.id), note: 'Refund' });
    return 'refunded ' + take;
  }

  return 'ignored: ' + type;
}

