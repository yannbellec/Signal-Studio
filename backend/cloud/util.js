/* ============================================================
   backend/cloud/util.js - small helpers shared by the cloud code
   ============================================================ */

export const json = (data, status = 200, extra = {}) =>
  new Response(JSON.stringify(data), {
    status,
    headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store', ...extra },
  });

export const bad = (msg, status = 400, extra = {}) => json({ ok: false, error: msg, ...extra }, status);

export const uuid = () => crypto.randomUUID();

/* SQLite datetime format, UTC: "2026-12-13 19:14:00". It sorts
   and compares as text, the same as datetime('now'). */
export const sqlTime = (ms = Date.now()) => new Date(ms).toISOString().replace('T', ' ').slice(0, 19);

export const parseSqlTime = (s) => (s ? Date.parse(String(s).replace(' ', 'T') + 'Z') : NaN);

export const today = (ms = Date.now()) => new Date(ms).toISOString().slice(0, 10);

const enc = new TextEncoder();

export function bytesToB64url(bytes) {
  let bin = '';
  for (const b of bytes) bin += String.fromCharCode(b);
  return btoa(bin).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
}

export function b64urlToString(s) {
  const pad = String(s).replace(/-/g, '+').replace(/_/g, '/');
  const bin = atob(pad + '='.repeat((4 - pad.length % 4) % 4));
  const bytes = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
  return new TextDecoder().decode(bytes);
}

export const toHex = (buf) => [...new Uint8Array(buf)].map(b => b.toString(16).padStart(2, '0')).join('');

export async function sha256Hex(s) {
  return toHex(await crypto.subtle.digest('SHA-256', enc.encode(s)));
}

export async function sha256B64url(s) {
  return bytesToB64url(new Uint8Array(await crypto.subtle.digest('SHA-256', enc.encode(s))));
}

export async function hmacHex(secret, message) {
  const key = await crypto.subtle.importKey('raw', enc.encode(secret), { name: 'HMAC', hash: 'SHA-256' }, false, ['sign']);
  return toHex(await crypto.subtle.sign('HMAC', key, enc.encode(message)));
}

/* Compares two strings in a time that does not depend on where
   they first differ, so a signature cannot be guessed byte by byte. */
export function safeEqual(a, b) {
  a = String(a); b = String(b);
  let diff = a.length ^ b.length;
  for (let i = 0; i < Math.max(a.length, b.length); i++) diff |= (a.charCodeAt(i) || 0) ^ (b.charCodeAt(i) || 0);
  return diff === 0;
}

export function randomSecret(prefix = '', bytes = 32) {
  return prefix + bytesToB64url(crypto.getRandomValues(new Uint8Array(bytes)));
}

export function safeJson(s, fallback) {
  try { const v = JSON.parse(s); return v === null || v === undefined ? fallback : v; } catch { return fallback; }
}

export async function readJson(request) {
  try { return (await request.json()) || {}; } catch { return {}; }
}

export const clampInt = (v, lo, hi, dflt) => {
  const n = parseInt(v, 10);
  if (!Number.isFinite(n)) return dflt;
  return Math.min(hi, Math.max(lo, n));
};

/* A user path inside cloud storage: "Signal Studio/projects/a.ssproj".
   Refused: empty, absolute, "..", backslashes, control characters,
   or longer than 400 characters. */
export function cleanPath(p) {
  const s = String(p || '').trim().replace(/^\/+/, '');
  if (!s || s.length > 400) return null;
  if (/[\u0000-\u001f\u007f\\]/.test(s)) return null;
  const parts = s.split('/');
  if (parts.some(x => x === '..' || x === '.')) return null;
  if (parts.slice(0, -1).some(x => x === '')) return null;
  return s;
}

export const dollars = (cents) => (cents < 0 ? '-$' : '$') + (Math.abs(cents) / 100).toFixed(2);
