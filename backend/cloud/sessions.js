/* ============================================================
   backend/cloud/sessions.js - the life of one rented machine

     starting   the provider is preparing the machine
     running    the agent inside said hello; billing runs
     stopping   the user (or the balance, or idleness) asked to
                stop; the agent saves the files then says stopped
     stopped    the machine is destroyed; billing is final
     failed     the machine never came up; nothing is billed

   Billing starts when the machine is ready, not when it is
   ordered: the user never pays for a machine that failed or for
   the minutes it takes to boot.
   ============================================================ */
import { RULES, marginShare, setting } from './config.js';
import { uuid, sqlTime, parseSqlTime, randomSecret, sha256Hex, hmacHex, bytesToB64url } from './util.js';
import { balanceOf, chargeSession, minutesLeft, billStorageDay, expireCredits } from './ledger.js';
import { createMachine, destroyMachine, machineStatus, prices, ProviderError } from './provider.js';

export const LIVE_STATES = ['starting', 'running', 'stopping'];

export async function machineById(env, id) {
  return env.DB.prepare(`SELECT * FROM cloud_machine_types WHERE id = ?1`).bind(String(id || '')).first();
}

export async function liveSessions(env, userId) {
  const { results } = await env.DB.prepare(
    `SELECT * FROM cloud_sessions WHERE user_id = ?1 AND state IN ('starting','running','stopping')
     ORDER BY created_at DESC`
  ).bind(userId).all();
  return results || [];
}

export function publicSession(s) {
  if (!s) return null;
  return {
    id: s.id, machine: s.machine_type, mode: s.mode, state: s.state,
    price_cents_h: s.price_cents_h, billed_cents: s.billed_cents,
    created_at: s.created_at, ready_at: s.ready_at, stopped_at: s.stopped_at,
    stop_reason: s.stop_reason, error: s.error, wait_for: s.wait_for, replaced_by: s.replaced_by,
    busy: !!s.busy, idle_seconds: s.idle_seconds || 0,
  };
}

/* Checks done before any machine is ordered. Returns an error
   text, or '' when the user may start this machine. */
export async function canStart(env, account, machine, { switching = false } = {}) {
  if (account.blocked) return 'This account cannot start machines: ' + (account.blocked_reason || 'blocked') + '.';
  if (!machine || !machine.enabled) return 'This machine is not available.';
  const needCard = setting(env, 'CLOUD_REQUIRE_PAYMENT', '1') !== '0';
  if (needCard && !account.card_verified) return 'Buy a credit pack once before starting a machine.';
  const bal = await balanceOf(env, account.user_id);
  if (minutesLeft(bal, machine.price_cents_h) < RULES.min_start_minutes) {
    return 'Your balance is too low for this machine. You need at least ' + RULES.min_start_minutes + ' minutes of credit.';
  }
  if (!switching) {
    const live = await liveSessions(env, account.user_id);
    if (live.some(s => s.state !== 'stopping')) return 'A machine is already running. Stop it or switch it to another machine.';
  }
  return '';
}

export async function startSession(env, { user, machine, mode, waitFor = '', apiBase }) {
  const id = uuid();
  const agentToken = randomSecret('sa_');
  const connectSecret = randomSecret('', 32);
  const session = {
    id, user_id: user.id, machine_type: machine.id, mode, state: 'starting', pod_id: '',
    price_cents_h: machine.price_cents_h, cost_usd_h: machine.cost_usd_h, wait_for: waitFor,
    billed_cents: 0,
  };
  await env.DB.prepare(
    `INSERT INTO cloud_sessions (id, user_id, machine_type, mode, state, agent_hash, connect_secret,
       price_cents_h, cost_usd_h, wait_for, last_activity_at)
     VALUES (?1,?2,?3,?4,'starting',?5,?6,?7,?8,?9,datetime('now'))`
  ).bind(id, user.id, machine.id, mode, await sha256Hex(agentToken), connectSecret,
         machine.price_cents_h, machine.cost_usd_h, waitFor).run();
  try {
    const { podId } = await createMachine(env, { session, machine, agentToken, connectSecret, apiBase });
    session.pod_id = podId;
    await env.DB.prepare(`UPDATE cloud_sessions SET pod_id = ?1 WHERE id = ?2`).bind(podId, id).run();
  } catch (e) {
    const msg = e instanceof ProviderError ? e.message : 'The machine could not be ordered.';
    await env.DB.prepare(
      `UPDATE cloud_sessions SET state = 'failed', error = ?1, stopped_at = datetime('now'), stop_reason = 'provider' WHERE id = ?2`
    ).bind(msg, id).run();
    session.state = 'failed'; session.error = msg;
    session.httpStatus = (e && e.status) || 502;
  }
  return session;
}

/* Asks a machine to stop. A running machine gets time to save the
   user's files first; a starting machine is destroyed at once. */
export async function requestStop(env, session, reason) {
  if (session.state === 'starting') {
    return finalize(env, session, reason, Date.now());
  }
  if (session.state === 'running') {
    await env.DB.prepare(
      `UPDATE cloud_sessions SET state = 'stopping', stop_requested_at = datetime('now'), stop_reason = ?1
       WHERE id = ?2 AND state = 'running'`
    ).bind(reason, session.id).run();
    session.state = 'stopping'; session.stop_reason = reason;
  }
  return session;
}

/* Bills up to untilMs, destroys the machine, closes the session. */
export async function finalize(env, session, reason, untilMs, { failed = false, error = '' } = {}) {
  if (session.state === 'running' || session.state === 'stopping') {
    await chargeSession(env, session, untilMs);
  }
  try { await destroyMachine(env, session.pod_id); }
  catch (e) {
    // The machine could not be destroyed now. The session stays
    // open and the sweep tries again in a minute: a machine left
    // running would cost money with nobody paying for it.
    await env.DB.prepare(`UPDATE cloud_sessions SET error = ?1 WHERE id = ?2`)
      .bind('stop pending: ' + String(e.message || e).slice(0, 200), session.id).run();
    return session;
  }
  const state = failed ? 'failed' : 'stopped';
  await env.DB.prepare(
    `UPDATE cloud_sessions SET state = ?1, stopped_at = datetime('now'),
       stop_reason = CASE WHEN stop_reason = '' THEN ?2 ELSE stop_reason END,
       error = CASE WHEN ?3 <> '' THEN ?3 ELSE error END
     WHERE id = ?4`
  ).bind(state, reason, error, session.id).run();
  // A job still marked as running on this machine will never finish.
  await env.DB.prepare(
    `UPDATE cloud_jobs SET state = 'failed', error = 'The machine stopped before the job finished.', finished_at = datetime('now')
     WHERE session_id = ?1 AND state = 'running'`
  ).bind(session.id).run();
  session.state = state;
  return session;
}

/* ---------- the link that opens a session in a browser ------
   token = base64url({"sid":..,"exp":..}) + "." + HMAC(connect_secret)
   The guard inside the machine knows the same secret and checks
   the token without calling us. It lives a few minutes only;
   the guard then keeps the user in with its own cookie.        */
export async function connectToken(session, nowMs = Date.now()) {
  const payload = bytesToB64url(new TextEncoder().encode(JSON.stringify({
    sid: session.id, exp: Math.floor(nowMs / 1000) + RULES.connect_token_minutes * 60,
  })));
  return payload + '.' + (await hmacHex(session.connect_secret, payload));
}

/* ---------- heartbeat from the agent --------------------------
   Every 30 seconds. Bills the minutes since the last one and
   says what the machine must do next.                          */
export async function heartbeat(env, session, account, report, nowMs = Date.now()) {
  const idle = Math.max(0, parseInt(report.idle_seconds, 10) || 0);
  const busy = report.busy ? 1 : 0;
  const active = busy || idle < 60;
  await env.DB.prepare(
    `UPDATE cloud_sessions SET last_heartbeat_at = ?1, idle_seconds = ?2, busy = ?3,
       last_activity_at = CASE WHEN ?4 = 1 THEN ?1 ELSE last_activity_at END
     WHERE id = ?5`
  ).bind(sqlTime(nowMs), idle, busy, active ? 1 : 0, session.id).run();
  if (active) session.last_activity_at = sqlTime(nowMs);

  await chargeSession(env, session, nowMs);
  const bal = await balanceOf(env, session.user_id);
  const left = minutesLeft(bal, session.price_cents_h);

  let action = 'continue', reason = '';
  if (session.state === 'stopping') { action = 'save_and_stop'; reason = session.stop_reason || 'user'; }
  else if (bal <= 0) { action = 'save_and_stop'; reason = 'credit'; }
  else if (session.mode === 'job') {
    const open = await env.DB.prepare(
      `SELECT COUNT(*) AS n FROM cloud_jobs WHERE user_id = ?1 AND
         ((state = 'running' AND session_id = ?2) OR (state = 'queued' AND machine_type = ?3 AND ?4 = ''))`
    ).bind(session.user_id, session.id, session.machine_type, session.replaced_by || '').first();
    const lastAct = parseSqlTime(session.last_activity_at || session.ready_at);
    if (!busy && Number(open.n || 0) === 0 && nowMs - lastAct > RULES.job_idle_stop_min * 60000) {
      action = 'save_and_stop'; reason = 'jobs_done';
    }
  } else {
    const limit = Math.max(5, Number(account.idle_minutes || RULES.idle_minutes_default));
    const lastAct = parseSqlTime(session.last_activity_at || session.ready_at);
    if (!busy && nowMs - lastAct > limit * 60000) { action = 'save_and_stop'; reason = 'idle'; }
  }
  if (action === 'save_and_stop' && session.state === 'running') await requestStop(env, session, reason);

  let waitState = '';
  if (session.wait_for) {
    const w = await env.DB.prepare(`SELECT state FROM cloud_sessions WHERE id = ?1`).bind(session.wait_for).first();
    waitState = w ? w.state : 'stopped';
  }
  return {
    ok: true, action, reason, balance_cents: bal, minutes_left: left,
    low_balance: left < RULES.low_balance_minutes, billed_cents: session.billed_cents,
    wait_for_state: waitState,
  };
}

/* ---------- the sweep, every minute ---------------------------
   Catches what no heartbeat will: machines that never started,
   machines that went silent, machines that did not stop when
   asked. Then once a day: storage, expired credit, prices.     */
export async function sweep(env, nowMs = Date.now()) {
  const out = { finalized: 0, failed: 0, checked: 0, storage: 0, expired: 0, prices: null };
  const { results } = await env.DB.prepare(
    `SELECT * FROM cloud_sessions WHERE state IN ('starting','running','stopping')`
  ).all();
  for (const s of results || []) {
    out.checked++;
    const created = parseSqlTime(s.created_at);
    const beat = parseSqlTime(s.last_heartbeat_at || s.ready_at);
    const asked = parseSqlTime(s.stop_requested_at);
    if (s.state === 'starting' && nowMs - created > RULES.starting_timeout_min * 60000) {
      await finalize(env, s, 'timeout', nowMs, { failed: true, error: 'The machine did not start in time.' });
      out.failed++;
    } else if (s.state === 'running' && nowMs - beat > RULES.heartbeat_timeout_min * 60000) {
      // Billed only up to the last sign of life.
      await finalize(env, s, 'lost', beat);
      out.finalized++;
    } else if (s.state === 'stopping' && nowMs - asked > RULES.stopping_timeout_min * 60000) {
      await finalize(env, s, s.stop_reason || 'user', Math.min(nowMs, asked + RULES.stopping_timeout_min * 60000));
      out.finalized++;
    } else if (s.state === 'running') {
      // Bills even if the agent is slow, so the balance stays true.
      await chargeSession(env, s, Math.min(nowMs, beat + 60000));
      // The machine may have been removed by the provider.
      try {
        if (s.pod_id && (await machineStatus(env, s.pod_id)) === 'gone') {
          await finalize(env, s, 'provider', beat);
          out.finalized++;
        }
      } catch { /* provider unreachable: try again next minute */ }
    }
  }
  // Machines destroyed but whose destroy call failed are retried.
  const pending = await env.DB.prepare(
    `SELECT * FROM cloud_sessions WHERE state IN ('stopped','failed') AND error LIKE 'stop pending:%' LIMIT 50`
  ).all();
  for (const s of pending.results || []) {
    try { await destroyMachine(env, s.pod_id); await env.DB.prepare(`UPDATE cloud_sessions SET error = '' WHERE id = ?1`).bind(s.id).run(); } catch {}
  }

  // Once a day, the first sweep after midnight UTC does the rest.
  const day = new Date(nowMs).toISOString().slice(0, 10);
  const due = await env.DB.prepare(
    `SELECT user_id, storage_mcents, storage_billed_day, plan FROM cloud_accounts WHERE storage_billed_day <> ?1 LIMIT 500`
  ).bind(day).all();
  for (const a of due.results || []) out.storage += await billStorageDay(env, a, nowMs);
  out.expired = await expireCredits(env, nowMs);
  const last = await env.DB.prepare(`SELECT MAX(checked_at) AS t FROM cloud_price_checks`).first();
  if (!last || !last.t || String(last.t).slice(0, 10) !== day) out.prices = await syncPrices(env, nowMs);
  return out;
}

/* Reads the provider prices, records them, and disables any
   machine where we would keep less than 40 % of the price. A
   machine is never enabled again here: that is a human choice. */
export async function syncPrices(env, nowMs = Date.now()) {
  const p = await prices(env, { fresh: true });
  if (!p) return { skipped: true };
  const { results } = await env.DB.prepare(`SELECT * FROM cloud_machine_types`).all();
  const report = [];
  for (const m of results || []) {
    let cost = m.cost_usd_h, available = 1;
    if (m.kind === 'gpu') {
      const g = p[m.gpu_type_id];
      if (g && g.cost) cost = g.cost;
      available = g && g.stock ? 1 : 0;
    }
    await env.DB.prepare(
      `INSERT INTO cloud_price_checks (machine_type, cost_usd_h, available, checked_at) VALUES (?1,?2,?3,?4)`
    ).bind(m.id, cost, available, sqlTime(nowMs)).run();
    const share = marginShare(m.price_cents_h, cost);
    let disabled = false;
    if (share < RULES.min_margin_share && m.enabled) {
      await env.DB.prepare(
        `UPDATE cloud_machine_types SET enabled = 0, cost_usd_h = ?1, note = ?2, updated_at = datetime('now') WHERE id = ?3`
      ).bind(cost, 'Disabled automatically: provider cost rose to ' + cost.toFixed(2) + ' USD/h.', m.id).run();
      disabled = true;
    } else if (cost !== m.cost_usd_h) {
      await env.DB.prepare(`UPDATE cloud_machine_types SET cost_usd_h = ?1, updated_at = datetime('now') WHERE id = ?2`)
        .bind(cost, m.id).run();
    }
    report.push({ id: m.id, cost, share: Math.round(share * 100), disabled });
  }
  return report;
}
