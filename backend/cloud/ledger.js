/* ============================================================
   backend/cloud/ledger.js - tables, accounts and credit

   The balance of a user is never stored. It is the sum of the
   rows of cloud_ledger for that user. A row is only ever added,
   never changed or removed, so every cent can be explained.

   Each row has a kind and a ref, and the pair is unique. Writing
   the same event twice (a webhook sent again, a heartbeat that
   arrives twice) therefore adds nothing the second time.
   ============================================================ */
import { CLOUD_SCHEMA } from './schema.js';
import { MACHINES, RULES, PLUS, intSetting } from './config.js';
import { uuid, sqlTime, parseSqlTime, today } from './util.js';

let READY = false;

export async function ensureCloudTables(env) {
  if (READY) return;
  for (const s of CLOUD_SCHEMA) await env.DB.prepare(s).run();
  for (const m of MACHINES) {
    await env.DB.prepare(
      `INSERT OR IGNORE INTO cloud_machine_types
         (id, label, kind, gpu_type_id, cpu_flavor, vcpu, ram_gb, vram_gb, cost_usd_h, price_cents_h, image, sort, note)
       VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13)`
    ).bind(m.id, m.label, m.kind, m.gpu_type_id, m.cpu_flavor, m.vcpu, m.ram_gb, m.vram_gb,
           m.cost_usd_h, m.price_cents_h, m.image, m.sort, m.note).run();
  }
  READY = true;
}

/* Only for tests, which rebuild the database between runs. */
export function resetCloudTablesFlag() { READY = false; }

export async function getAccount(env, user) {
  let row = await env.DB.prepare(`SELECT * FROM cloud_accounts WHERE user_id = ?1`).bind(user.id).first();
  if (!row) {
    await env.DB.prepare(
      `INSERT OR IGNORE INTO cloud_accounts (user_id, email, idle_minutes) VALUES (?1, ?2, ?3)`
    ).bind(user.id, String(user.email || ''), RULES.idle_minutes_default).run();
    row = await env.DB.prepare(`SELECT * FROM cloud_accounts WHERE user_id = ?1`).bind(user.id).first();
  }
  return row;
}

export async function balanceOf(env, userId) {
  const r = await env.DB.prepare(
    `SELECT COALESCE(SUM(amount), 0) AS b FROM cloud_ledger WHERE user_id = ?1`
  ).bind(userId).first();
  return Number((r && r.b) || 0);
}

/* Adds one row. Returns true if it was added, false if a row
   with the same kind and ref already exists. */
export async function addEntry(env, { userId, amount, kind, ref, note = '', expiresAt = null }) {
  const r = await env.DB.prepare(
    `INSERT OR IGNORE INTO cloud_ledger (id, user_id, amount, kind, ref, note, expires_at)
     VALUES (?1,?2,?3,?4,?5,?6,?7)`
  ).bind(uuid(), userId, Math.round(amount), kind, String(ref), String(note).slice(0, 300), expiresAt).run();
  return Number((r && r.meta && r.meta.changes) || 0) > 0;
}

export function creditExpiry(ms = Date.now()) {
  const d = new Date(ms);
  d.setUTCMonth(d.getUTCMonth() + RULES.credit_months);
  return sqlTime(d.getTime());
}

/* ---------- usage of a machine ------------------------------
   A machine is billed per started minute, from the moment it is
   ready (the agent said hello) until it stops. The total owed
   for a session is recomputed from the start each time:
     owed = round(minutes x price per hour / 60)
   and only the difference with what was already billed is
   written. A heartbeat lost or sent twice changes nothing.

   The insert and the update run in one batch, which D1 runs as
   one transaction. The insert only happens if billed_cents still
   has the value read before, so two heartbeats arriving at the
   same time cannot both charge the same minutes.              */
export function owedCents(session, untilMs) {
  const start = parseSqlTime(session.ready_at);
  if (!Number.isFinite(start)) return 0;
  const ms = Math.max(0, untilMs - start);
  const minutes = Math.ceil(ms / 60000);
  return Math.round(minutes * session.price_cents_h / 60);
}

export async function chargeSession(env, session, untilMs) {
  const owed = owedCents(session, untilMs);
  const before = Number(session.billed_cents || 0);
  const delta = owed - before;
  if (delta <= 0) return 0;
  const ref = session.id + ':' + owed;
  await env.DB.batch([
    env.DB.prepare(
      `INSERT OR IGNORE INTO cloud_ledger (id, user_id, amount, kind, ref, note)
       SELECT ?1, ?2, ?3, 'usage', ?4, ?5
       WHERE EXISTS (SELECT 1 FROM cloud_sessions WHERE id = ?6 AND billed_cents = ?7)`
    ).bind(uuid(), session.user_id, -delta, ref, 'Machine ' + session.machine_type, session.id, before),
    env.DB.prepare(
      `UPDATE cloud_sessions SET billed_cents = ?1, billed_until = ?2 WHERE id = ?3 AND billed_cents = ?4`
    ).bind(owed, sqlTime(untilMs), session.id, before),
  ]);
  session.billed_cents = owed;
  session.billed_until = sqlTime(untilMs);
  return delta;
}

/* Minutes the balance still pays for on a machine. */
export function minutesLeft(balanceCents, priceCentsH) {
  if (priceCentsH <= 0) return Infinity;
  return Math.max(0, Math.floor(balanceCents * 60 / priceCentsH));
}

/* ---------- storage ------------------------------------------
   Above the free storage, each GB costs 10 cents per month. It
   is counted once a day: one day of one GB is 10 / 30 cents.
   Fractions of a cent are kept in storage_mcents (thousandths of
   a cent) and only whole cents are written to the ledger.       */
export async function storageBytes(env, userId) {
  const r = await env.DB.prepare(
    `SELECT COALESCE(SUM(size), 0) AS s, COUNT(*) AS n FROM cloud_files WHERE user_id = ?1`
  ).bind(userId).first();
  return { bytes: Number((r && r.s) || 0), files: Number((r && r.n) || 0) };
}

export function freeStorageGb(account, env) {
  const base = intSetting(env, 'CLOUD_FREE_STORAGE_GB', RULES.free_storage_gb);
  return account && account.plan === PLUS.id ? Math.max(base, PLUS.free_storage_gb) : base;
}

export async function billStorageDay(env, account, nowMs = Date.now()) {
  const day = today(nowMs);
  if (account.storage_billed_day === day) return 0;
  const { bytes } = await storageBytes(env, account.user_id);
  const extraGb = Math.max(0, bytes / 1e9 - freeStorageGb(account, env));
  const mcentsToday = Math.round(extraGb * RULES.storage_cents_gb_month * 1000 / 30);
  let owed = Number(account.storage_mcents || 0) + mcentsToday;
  const cents = Math.floor(owed / 1000);
  owed -= cents * 1000;
  const res = await env.DB.prepare(
    `UPDATE cloud_accounts SET storage_mcents = ?1, storage_billed_day = ?2, updated_at = datetime('now')
     WHERE user_id = ?3 AND storage_billed_day = ?4`
  ).bind(owed, day, account.user_id, account.storage_billed_day || '').run();
  if (!Number((res && res.meta && res.meta.changes) || 0)) return 0;
  if (cents > 0) {
    await addEntry(env, { userId: account.user_id, amount: -cents, kind: 'storage', ref: account.user_id + ':' + day,
      note: 'Storage above ' + freeStorageGb(account, env) + ' GB (' + extraGb.toFixed(2) + ' GB)' });
  }
  return cents;
}

/* ---------- expiry of bought credit --------------------------
   Credit is spent oldest first. So when a purchase expires, what
   is left of it is the balance minus all positive credit added
   after it, never less than 0 and never more than the purchase. */
export async function expireCredits(env, nowMs = Date.now()) {
  const now = sqlTime(nowMs);
  const { results } = await env.DB.prepare(
    `SELECT l.* FROM cloud_ledger l
     WHERE l.expires_at IS NOT NULL AND l.expires_at <= ?1 AND l.amount > 0
       AND NOT EXISTS (SELECT 1 FROM cloud_ledger e WHERE e.kind = 'expiry' AND e.ref = l.id)
     ORDER BY l.created_at LIMIT 200`
  ).bind(now).all();
  let n = 0;
  for (const p of results || []) {
    const bal = await balanceOf(env, p.user_id);
    const newer = await env.DB.prepare(
      `SELECT COALESCE(SUM(amount), 0) AS s FROM cloud_ledger
       WHERE user_id = ?1 AND amount > 0 AND kind <> 'expiry' AND created_at > ?2
         AND (expires_at IS NULL OR expires_at > ?3)`
    ).bind(p.user_id, p.created_at, now).first();
    const left = Math.max(0, Math.min(p.amount, bal - Number((newer && newer.s) || 0)));
    await addEntry(env, { userId: p.user_id, amount: -left, kind: 'expiry', ref: p.id,
      note: 'Credit from ' + String(p.created_at).slice(0, 10) + ' expired' });
    n++;
  }
  return n;
}
