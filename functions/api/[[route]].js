/* ============================================================
   functions/api/[[route]].js — the whole API, in one router.

   Bindings expected (see wrangler.toml):
     env.DB        D1 database  "signalstudio"
     env.FILES     R2 bucket    "signalstudio-files"
     env.CLERK_ISSUER    e.g. https://clerk.eeg.studio
     env.GITHUB_REPO     e.g. NeuraCrypt/signalstudio-releases
     env.GITHUB_TOKEN    optional, only needed for a private repo
     env.ADMIN_IDS       optional, comma-separated Clerk user ids

   Why one file: the whole surface is about 15 endpoints and
   keeping them together makes the auth and error handling
   impossible to forget on one of them.
   ============================================================ */

/* ---------- small helpers ---------------------------------- */

const json = (data, status = 200, extra = {}) =>
  new Response(JSON.stringify(data), {
    status,
    headers: { 'content-type': 'application/json; charset=utf-8', ...extra },
  });

const bad = (msg, status = 400) => json({ ok: false, error: msg }, status);

const uuid = () => crypto.randomUUID();

const nowIso = () => new Date().toISOString().replace('T', ' ').slice(0, 19);

function slugify(s) {
  return String(s || '')
    .toLowerCase()
    .normalize('NFD').replace(/[\u0300-\u036f]/g, '')
    .replace(/[^a-z0-9]+/g, '-')
    .replace(/^-+|-+$/g, '')
    .slice(0, 64) || 'untitled';
}

function cmpVersion(a, b) {
  const pa = String(a).split('.').map(Number);
  const pb = String(b).split('.').map(Number);
  for (let i = 0; i < Math.max(pa.length, pb.length); i++) {
    const x = pa[i] || 0, y = pb[i] || 0;
    if (x !== y) return x - y;
  }
  return 0;
}

/* ---------- Clerk session verification ---------------------
   The old Supabase policies accepted any insert, so author_id
   was whatever the browser said it was. Here the identity comes
   from a verified token and the client cannot set it.          */

let JWKS_CACHE = { at: 0, keys: null };

async function getJwks(issuer) {
  const age = Date.now() - JWKS_CACHE.at;
  if (JWKS_CACHE.keys && age < 3600_000) return JWKS_CACHE.keys;
  const r = await fetch(issuer.replace(/\/$/, '') + '/.well-known/jwks.json');
  if (!r.ok) throw new Error('jwks unreachable');
  const { keys } = await r.json();
  JWKS_CACHE = { at: Date.now(), keys };
  return keys;
}

function b64urlToBytes(s) {
  const pad = s.replace(/-/g, '+').replace(/_/g, '/');
  const bin = atob(pad + '='.repeat((4 - pad.length % 4) % 4));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}

async function verifyClerk(request, env) {
  const auth = request.headers.get('authorization') || '';
  const token = auth.startsWith('Bearer ') ? auth.slice(7).trim() : '';
  if (!token || token.split('.').length !== 3) return null;

  const [h, p, sig] = token.split('.');
  let header, payload;
  try {
    header  = JSON.parse(new TextDecoder().decode(b64urlToBytes(h)));
    payload = JSON.parse(new TextDecoder().decode(b64urlToBytes(p)));
  } catch { return null; }

  if (payload.exp && payload.exp * 1000 < Date.now()) return null;
  if (env.CLERK_ISSUER && payload.iss && !payload.iss.startsWith(env.CLERK_ISSUER)) return null;

  let keys;
  try { keys = await getJwks(env.CLERK_ISSUER || payload.iss); } catch { return null; }
  const jwk = keys.find(k => k.kid === header.kid);
  if (!jwk) return null;

  const key = await crypto.subtle.importKey(
    'jwk', jwk, { name: 'RSASSA-PKCS1-v1_5', hash: 'SHA-256' }, false, ['verify']
  );
  const ok = await crypto.subtle.verify(
    'RSASSA-PKCS1-v1_5', key,
    b64urlToBytes(sig),
    new TextEncoder().encode(h + '.' + p)
  );
  if (!ok) return null;

  return {
    id: payload.sub,
    name: payload.username || payload.name || payload.email || 'Anonymous',
    img: payload.picture || payload.image_url || null,
  };
}

function isAdmin(user, env) {
  if (!user) return false;
  const ids = String(env.ADMIN_IDS || '').split(',').map(s => s.trim()).filter(Boolean);
  return ids.includes(user.id);
}


/* ---------- API tokens -------------------------------------
   A token is shown once, at creation, and only its SHA-256 is
   stored. If someone reads the database they cannot use what
   they find, and we can never mail a lost token back: that is
   the trade, and it is the right one. */

async function sha256Hex(s) {
  const d = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(s));
  return [...new Uint8Array(d)].map(b => b.toString(16).padStart(2, '0')).join('');
}

function randomToken() {
  const bytes = crypto.getRandomValues(new Uint8Array(32));
  const b64 = btoa(String.fromCharCode(...bytes))
    .replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
  return 'ss_' + b64;
}

/* Accepts either a Clerk session (the browser) or an API token
   (a script or CI). Everything that writes goes through this. */
async function authenticate(request, env) {
  const auth = request.headers.get('authorization') || '';
  const raw = auth.startsWith('Bearer ') ? auth.slice(7).trim() : '';

  if (raw.startsWith('ss_')) {
    const hash = await sha256Hex(raw);
    const row = await env.DB.prepare(
      `SELECT * FROM api_tokens WHERE hash = ?1 AND revoked = 0`
    ).bind(hash).first();
    if (!row) return null;
    if (row.expires_at && row.expires_at < new Date().toISOString()) return null;

    // last_used is best effort: a failed write must not fail the call
    env.DB.prepare(
      `UPDATE api_tokens SET last_used = datetime('now'), last_ip = ?2 WHERE id = ?1`
    ).bind(row.id, request.headers.get('cf-connecting-ip') || '').run().catch(() => {});

    const pub = await env.DB.prepare(`SELECT display_name FROM publishers WHERE id = ?1`)
                            .bind(row.user_id).first();
    return { id: row.user_id, name: (pub && pub.display_name) || 'API token',
             img: null, viaToken: true, scopes: safeJson(row.scopes, ['publish']) };
  }

  return verifyClerk(request, env);
}

async function logAccount(env, userId, kind, detail) {
  await env.DB.prepare(
    `INSERT INTO account_events (id, user_id, kind, detail) VALUES (?1,?2,?3,?4)`
  ).bind(uuid(), userId, kind, String(detail || '')).run().catch(() => {});
}

/* ---------- release feed -----------------------------------
   Assets are named so the platform is unambiguous:
     SignalStudio-0.9.2-windows-x64.msi
     SignalStudio-0.9.2-macos-universal.dmg
   Anything that does not parse is still listed, with a null
   platform, rather than silently dropped.                     */

function classifyAsset(name) {
  const n = name.toLowerCase();
  let platform = null, arch = null, ext = null;

  if (/\.(msi|exe)$/.test(n))          { platform = 'windows'; ext = n.endsWith('.msi') ? '.msi' : '.exe'; }
  else if (/\.(dmg|pkg)$/.test(n))     { platform = 'macos';   ext = n.endsWith('.dmg') ? '.dmg' : '.pkg'; }
  else if (/\.appimage$/.test(n))      { platform = 'linux';   ext = '.AppImage'; }
  else if (/\.(deb|rpm)$/.test(n))     { platform = 'linux';   ext = n.slice(n.lastIndexOf('.')); }

  if (/arm64|aarch64|apple[-_]?silicon/.test(n)) arch = 'arm64';
  else if (/universal/.test(n))                  arch = 'universal';
  else if (/x64|x86[-_]?64|amd64/.test(n))       arch = 'x64';

  return { platform, arch, ext };
}

function manifestFromGithubRelease(rel) {
  const version = String(rel.tag_name || '').replace(/^v/, '');
  const checksums = {};

  // A file named SHA256SUMS is parsed so the site can show
  // checksums and the updater can verify what it downloaded.
  const assets = (rel.assets || [])
    .filter(a => !/^SHA256SUMS/i.test(a.name))
    .map(a => {
      const c = classifyAsset(a.name);
      return {
        name: a.name,
        url: a.browser_download_url,
        size: a.size,
        platform: c.platform,
        arch: c.arch,
        ext: c.ext,
        sha256: checksums[a.name] || '',
        updated_at: a.updated_at,
      };
    });

  return {
    ok: true,
    version,
    tag: rel.tag_name,
    channel: channelOf(rel),
    name: rel.name || rel.tag_name,
    notes: rel.body || '',
    notes_url: rel.html_url,
    published_at: rel.published_at,
    assets,
    source: 'github',
  };
}

async function attachChecksums(manifest, rel, env) {
  const sums = (rel.assets || []).find(a => /^SHA256SUMS/i.test(a.name));
  if (!sums) return manifest;
  try {
    const r = await fetch(sums.browser_download_url, {
      headers: ghHeaders(env, 'application/octet-stream'),
    });
    if (!r.ok) return manifest;
    const text = await r.text();
    const map = {};
    for (const line of text.split('\n')) {
      const m = line.trim().match(/^([0-9a-f]{64})\s+\*?(.+)$/i);
      if (m) map[m[2].trim()] = m[1].toLowerCase();
    }
    for (const a of manifest.assets) if (map[a.name]) a.sha256 = map[a.name];
  } catch { /* checksums are a bonus, never a blocker */ }
  return manifest;
}

function ghHeaders(env, accept = 'application/vnd.github+json') {
  const h = {
    accept,
    'user-agent': 'signal-studio-site',
    'x-github-api-version': '2022-11-28',
  };
  if (env.GITHUB_TOKEN) h.authorization = 'Bearer ' + env.GITHUB_TOKEN;
  return h;
}

/* Trois canaux. Le canal se lit sur le tag, pas sur une liste tenue
   a la main : -nightly ou -beta dans le tag suffit a le classer, donc
   publier dans un canal, c'est nommer le tag correctement. */
function channelOf(rel) {
  const tag = String(rel.tag_name || '').toLowerCase();
  if (/nightly|-dev|-alpha/.test(tag)) return 'nightly';
  if (rel.prerelease || /-beta|-rc/.test(tag)) return 'beta';
  return 'stable';
}

async function latestRelease(env, ctx, channel = 'stable') {
  const repo = env.GITHUB_REPO;
  const cacheKey = new Request('https://cache.eeg.studio/release/' + channel);
  const cache = caches.default;

  const hit = await cache.match(cacheKey);
  if (hit) return await hit.json();

  let manifest = null;
  if (repo) {
    try {
      // Pendant la beta, une pre-release EST la version courante.
      // L'endpoint /releases/latest de GitHub exclut les pre-releases,
      // donc on liste et on prend la plus recente non-brouillon.
      const url = `https://api.github.com/repos/${repo}/releases?per_page=20`;
      const r = await fetch(url, { headers: ghHeaders(env) });
      if (r.ok) {
        let rel = await r.json();
        if (Array.isArray(rel)) {
          const live = rel.filter(x => !x.draft);
          // Un canal montre son propre contenu, et retombe sur le canal
          // plus stable si rien n'y a encore ete publie. Sinon un
          // utilisateur qui bascule sur nightly verrait une page vide.
          const order = { nightly: ['nightly', 'beta', 'stable'],
                          beta: ['beta', 'stable'],
                          stable: ['stable'] }[channel] || ['stable'];
          rel = null;
          for (const c of order) {
            rel = live.find(x => channelOf(x) === c);
            if (rel) break;
          }
          if (!rel) rel = live[0];
        }
        if (rel) {
          manifest = manifestFromGithubRelease(rel);
          manifest = await attachChecksums(manifest, rel, env);
        }
      }
    } catch { /* fall through to the D1 copy */ }
  }

  if (manifest) {
    // keep a copy in D1 so the next GitHub hiccup is invisible
    try {
      await env.DB.prepare(
        `INSERT INTO releases (tag, version, channel, published_at, notes, payload, is_latest)
         VALUES (?1, ?2, ?3, ?4, ?5, ?6, 1)
         ON CONFLICT(tag) DO UPDATE SET
           version=excluded.version, published_at=excluded.published_at,
           notes=excluded.notes, payload=excluded.payload, is_latest=1`
      ).bind(manifest.tag, manifest.version, manifest.channel,
             manifest.published_at || nowIso(), manifest.notes,
             JSON.stringify(manifest)).run();
    } catch { /* cache write is best effort */ }
  } else {
    // Same fallback as the GitHub path: the newest release of the
    // channels this one may fall back to. Reading only the channel's
    // own rows served a stable 0.9.0 that had been deleted from
    // GitHub, with download links that answer 404.
    const allowed = { nightly: ['nightly', 'beta', 'stable'],
                      beta: ['beta', 'stable'],
                      stable: ['stable', 'beta'] }[channel] || ['stable', 'beta'];
    const row = await env.DB.prepare(
      `SELECT payload FROM releases WHERE channel IN (?1, ?2, ?3)
       ORDER BY published_at DESC LIMIT 1`
    ).bind(allowed[0], allowed[1], allowed[2] || allowed[1]).first();
    if (row) {
      manifest = JSON.parse(row.payload);
      manifest.source = 'cache';
    }
  }

  if (!manifest) return null;

  const res = json(manifest, 200, { 'cache-control': 'public, max-age=300' });
  ctx.waitUntil(cache.put(cacheKey, res.clone()));
  return manifest;
}

/* ---------- Sparkle / WinSparkle appcast -------------------
   Sparkle on macOS and WinSparkle on Windows read the same
   appcast format, so one feed serves both. Signatures are
   EdDSA (ed25519) and are produced at release time, never here:
   the signing key must not live on the server.                */

function appcastXml(manifest, env) {
  const items = (manifest.assets || [])
    .filter(a => a.platform === 'windows' || a.platform === 'macos')
    .map(a => {
      const os = a.platform === 'macos' ? 'macos' : 'windows';
      const sig = (manifest.signatures || {})[a.name] || '';
      return `    <item>
      <title>Version ${escapeXml(manifest.version)}</title>
      <pubDate>${escapeXml(manifest.published_at || '')}</pubDate>
      <sparkle:version>${escapeXml(manifest.version)}</sparkle:version>
      <sparkle:shortVersionString>${escapeXml(manifest.version)}</sparkle:shortVersionString>
      <sparkle:os>${os}</sparkle:os>
      <sparkle:releaseNotesLink>${escapeXml(manifest.notes_url || '')}</sparkle:releaseNotesLink>
      <enclosure url="${escapeXml(a.url)}"
                 length="${a.size || 0}"
                 type="application/octet-stream"
                 ${sig ? `sparkle:edSignature="${escapeXml(sig)}"` : ''} />
    </item>`;
    }).join('\n');

  return `<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0" xmlns:sparkle="http://www.andymatuschak.org/xml-namespaces/sparkle">
  <channel>
    <title>Signal Studio</title>
    <link>https://eeg.studio/api/release/appcast.xml</link>
    <description>Signal Studio updates</description>
    <language>en</language>
${items}
  </channel>
</rss>`;
}

function escapeXml(s) {
  return String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;').replace(/'/g, '&apos;');
}


/* ---------- anti-spam ---------------------------------------
   Two layers, because either alone is thin. Turnstile proves a
   browser is driving; the rate limit stops a real signed-in
   account from flooding. Turnstile is skipped when the secret is
   not configured, so the site works before you set it up. */

async function verifyTurnstile(request, env, token) {
  if (!env.TURNSTILE_SECRET) return true;           // not configured
  if (!token) return false;
  try {
    const r = await fetch('https://challenges.cloudflare.com/turnstile/v0/siteverify', {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({
        secret: env.TURNSTILE_SECRET,
        response: token,
        remoteip: request.headers.get('cf-connecting-ip') || undefined,
      }),
    });
    const j = await r.json();
    return !!j.success;
  } catch {
    // If the check itself fails we let the request through rather
    // than lock everyone out of writing.
    return true;
  }
}

/* Fixed window per key. Coarse, but it costs one row and it stops
   the thing it is meant to stop. */
async function rateLimit(env, key, limit, windowMinutes) {
  const now = new Date();
  const bucket = new Date(Math.floor(now.getTime() / (windowMinutes * 60000)) * windowMinutes * 60000)
    .toISOString();
  const row = await env.DB.prepare(
    `SELECT count, window FROM rate_limits WHERE key = ?1`
  ).bind(key).first();

  if (!row || row.window !== bucket) {
    await env.DB.prepare(
      `INSERT INTO rate_limits (key, count, window) VALUES (?1, 1, ?2)
       ON CONFLICT(key) DO UPDATE SET count = 1, window = ?2`
    ).bind(key, bucket).run();
    return { ok: true, remaining: limit - 1 };
  }
  if (row.count >= limit) return { ok: false, remaining: 0 };
  await env.DB.prepare(`UPDATE rate_limits SET count = count + 1 WHERE key = ?1`).bind(key).run();
  return { ok: true, remaining: limit - row.count - 1 };
}

async function isBanned(env, userId) {
  const b = await env.DB.prepare(`SELECT * FROM bans WHERE user_id = ?1`).bind(userId).first();
  if (!b) return null;
  if (b.until && b.until < new Date().toISOString()) {
    await env.DB.prepare(`DELETE FROM bans WHERE user_id = ?1`).bind(userId).run();
    return null;
  }
  return b;
}

/* Guard for every write to the forum. */
async function guardWrite(request, env, user, kind) {
  const ban = await isBanned(env, user.id);
  if (ban && !ban.shadow) {
    return bad('Your account is suspended' + (ban.reason ? ': ' + ban.reason : '') + '.', 403);
  }

  const body = await request.clone().json().catch(() => ({}));
  const ok = await verifyTurnstile(request, env, body.turnstile);
  if (!ok) return bad('Anti-spam check failed. Reload the page and try again.', 400);

  const limits = { post: [5, 10], reply: [20, 10], vote: [60, 10] };
  const [max, mins] = limits[kind] || [20, 10];
  const rl = await rateLimit(env, kind + ':' + user.id, max, mins);
  if (!rl.ok) {
    return bad(`Slow down. ${max} ${kind}s per ${mins} minutes is the limit.`, 429);
  }

  return null;   // clear
}

/* ---------- mentions -----------------------------------------
   @name is resolved against publisher slugs, which is what a
   person can actually be found by. An unmatched @ is left alone
   rather than guessed at. */
async function recordMentions(env, text, from, postId, replyId) {
  const names = [...new Set((String(text || '').match(/@([a-z0-9][a-z0-9-]{1,39})/gi) || [])
    .map(m => m.slice(1).toLowerCase()))].slice(0, 10);
  if (!names.length) return [];

  const placeholders = names.map((_, i) => `?${i + 1}`).join(',');
  const { results } = await env.DB.prepare(
    `SELECT id, slug, display_name FROM publishers WHERE slug IN (${placeholders})`
  ).bind(...names).all();

  const hit = [];
  for (const p of (results || [])) {
    if (p.id === from.id) continue;                 // mentioning yourself is not a notification
    hit.push(p.slug);
    await env.DB.batch([
      env.DB.prepare(
        `INSERT INTO mentions (id, from_user, from_name, to_user, post_id, reply_id, excerpt)
         VALUES (?1,?2,?3,?4,?5,?6,?7)`
      ).bind(uuid(), from.id, from.name, p.id, postId, replyId || '',
             String(text).slice(0, 200)),
      env.DB.prepare(
        `INSERT INTO notifications (id, user_id, actor_name, kind, post_id, reply_id, body, link)
         VALUES (lower(hex(randomblob(16))), ?1, ?2, 'mention', ?3, ?4, ?5, ?6)`
      ).bind(p.id, from.name, postId, replyId || '',
             from.name + ' mentioned you: ' + String(text).slice(0, 160),
             '/community/thread/?id=' + postId),
    ]).catch(() => {});
  }
  return hit;
}

/* ---------- catalog ---------------------------------------- */

const KINDS = new Set(['extension', 'card', 'workflow', 'model', 'skin', 'paper', 'instrument']);

/* ---------- papers ------------------------------------------
   A paper is one published EEG article whose pipeline was rebuilt
   with Signal Studio cards. The file is a .sspaper (JSON). Its
   citation and its step list live in catalog.metadata
   (migrate-008-paper-metadata.sql), so the Papers page and the app
   show them without downloading the file. */
const PAPER_STATUS = new Set(['exact', 'close', 'missing']);

function cleanPaperMeta(src) {
  const s = (v, n) => String(v == null ? '' : v).slice(0, n);
  const p = (src && typeof src.paper === 'object' && src.paper) || {};
  const d = (src && typeof src.dataset === 'object' && src.dataset) || {};
  const steps = Array.isArray(src && src.steps) ? src.steps.slice(0, 80) : [];
  return {
    paper: {
      title: s(p.title, 400), short_title: s(p.short_title, 120),
      authors: Array.isArray(p.authors) ? p.authors.slice(0, 60).map(a => s(a, 120)) : [],
      year: s(p.year, 8), journal: s(p.journal, 200), doi: s(p.doi, 200),
      url: s(p.url, 500), code_url: s(p.code_url, 500), topic: s(p.topic, 80),
    },
    dataset: { name: s(d.name, 200), url: s(d.url, 500), notes: s(d.notes, 2000) },
    summary: s(src && src.summary, 4000),
    steps: steps.map((x, i) => ({
      n: parseInt(x && x.n, 10) || i + 1,
      paper: s(x && x.paper, 400), source: s(x && x.source, 200),
      card: x && x.card ? s(x.card, 120) : null, settings: s(x && x.settings, 400),
      status: PAPER_STATUS.has(x && x.status) ? x.status : 'close',
      note: s(x && x.note, 1000),
    })),
  };
}

/* The paper block comes from the uploaded .sspaper itself: publishing a
   paper is the same upload as any other file. */
async function paperMetaFromFile(env, storagePath) {
  if (!env.FILES || !storagePath || /^https?:/i.test(storagePath)) return null;
  try {
    const obj = await env.FILES.get(storagePath);
    if (!obj) return null;
    const doc = JSON.parse(await obj.text());
    if (!doc || doc.format !== 'signal-studio.paper') return null;
    return doc;
  } catch { return null; }
}

/* ---------- standard workflows ------------------------------
   The 7 workflows shipped inside the app (Workflows > All Workflows)
   are also listed on the site, as published workflows of the Signal
   Studio team. Their .sbuilder files live in the repository
   (assets/workflows/standard/, written by tools/make_standard_workflows.py)
   and are copied into R2 + the catalogue the first time a worker lists
   workflows after a deploy. Nothing to run by hand: a new deploy is
   enough, and a row that already exists is left alone. */
const STD_WF_VERSION = '1.0.0';
const STD_WORKFLOWS = [
  { slug: 'standard-preprocessing', name: 'Standard Preprocessing', category: 'Preprocessing',
    tags: ['preprocessing', 'filter', 'ica'],
    summary: 'IIR filter, common average reference and ICA after the EEG file.' },
  { slug: 'standard-erp', name: 'Standard ERP', category: 'ERP',
    tags: ['erp', 'epochs', 'averaging'],
    summary: 'Epoching, baseline correction and averaging, with the evoked response on a line plot.' },
  { slug: 'time-frequency', name: 'Time-Frequency', category: 'Time-frequency',
    tags: ['morlet', 'tfr', 'psd'],
    summary: 'Morlet time-frequency power of the epochs, and their Welch power spectrum.' },
  { slug: 'motor-imagery-fbcsp', name: 'Motor Imagery (FBCSP)', category: 'BCI',
    tags: ['bci', 'motor imagery', 'fbcsp', 'classification'],
    summary: 'Filter bank common spatial patterns on motor-imagery epochs: train/test split, fit, predict and evaluate.' },
  { slug: 'resting-state', name: 'Resting State', category: 'Resting state',
    tags: ['resting', 'psd', 'welch'],
    summary: 'IIR filter and common average reference, then epochs and their Welch power spectrum.' },
  { slug: 'plot-scatter-3d-erp-sources', name: 'Plot Scatter 3D (ERP Sources)', category: 'Source imaging',
    tags: ['source', 'loreta', 'erp', '3d'],
    summary: 'Evoked response, head model and LORETA source estimate, shown as a 3D scatter of source points.' },
  { slug: 'snn-spike-raster', name: 'SNN Spike Raster (Encoding QC)', category: 'Spiking networks',
    tags: ['snn', 'spikes', 'raster'],
    summary: 'Epochs turned into a tensor, encoded as spikes, and shown as a raster to check the encoding.' },
];
let stdWorkflowsReady = null;

async function seedStandardWorkflows(env, request) {
  if (!env.ASSETS || !env.FILES) return;
  for (const w of STD_WORKFLOWS) {
    const have = await env.DB.prepare(
      `SELECT id FROM catalog WHERE kind = 'workflow' AND slug = ?1 AND version = ?2 LIMIT 1`
    ).bind(w.slug, STD_WF_VERSION).first();
    if (have) continue;

    const file = `${w.slug}.sbuilder`;
    const res = await env.ASSETS.fetch(new URL(`/assets/workflows/standard/${file}`, request.url));
    if (!res.ok) continue;
    const body = await res.arrayBuffer();
    const digest = await crypto.subtle.digest('SHA-256', body);
    const sha = [...new Uint8Array(digest)].map(b => b.toString(16).padStart(2, '0')).join('');
    const key = `workflows/${w.slug}/${STD_WF_VERSION}/${file}`;
    await env.FILES.put(key, body, { httpMetadata: { contentType: 'application/json' } });

    await env.DB.prepare(
      `INSERT OR IGNORE INTO catalog
         (id, kind, slug, version, name, summary, description, tags, author_id, author_name,
          storage_path, file_name, file_size, sha256, display_name, publisher, unique_id,
          categories, license, visibility, scan_status, approved, submitted_at)
       VALUES (?1,'workflow',?2,?3,?4,?5,?6,?7,'signalstudio-team','Signal Studio',
               ?8,?9,?10,?11,'Signal Studio','signal-studio',?12,?13,'CC-BY-4.0','public','clean',1,datetime('now'))`
    ).bind(
      uuid(), w.slug, STD_WF_VERSION, w.name, w.summary,
      w.summary + ' One of the standard workflows of Signal Studio: open your EEG file, then open this workflow.',
      JSON.stringify(w.tags), key, file, body.byteLength, sha,
      'signal-studio.workflow.' + w.slug, JSON.stringify([w.category]),
    ).run();
  }
}

function ensureStandardWorkflows(env, request) {
  if (!stdWorkflowsReady) {
    stdWorkflowsReady = seedStandardWorkflows(env, request).catch((e) => {
      stdWorkflowsReady = null;          // try again on the next request
      console.error('standard workflows:', e && e.message);
    });
  }
  return stdWorkflowsReady;
}

const MK_FIELDS = [
  'icon_path','display_name','publisher','unique_id','readme','changelog',
  'repo_url','homepage','issues_url','license','min_app','submitted_at',
  'approved','review_note','rating_sum','rating_count',
  'visibility','deprecated','deprecated_note','superseded_by','max_app',
  'signature','scan_status','report_count','org_slug',
];

function rowToItem(r) {
  const extra = {};
  for (const f of MK_FIELDS) if (r[f] !== undefined) extra[f] = r[f];
  for (const f of ['screenshots','categories','platforms','dependencies']) {
    if (r[f] !== undefined) extra[f] = safeJson(r[f], []);
  }
  if (r.metadata !== undefined) {
    extra.metadata = typeof r.metadata === 'string' ? safeJson(r.metadata, {}) : (r.metadata || {});
  }
  extra.rating = r.rating_count ? +(r.rating_sum / r.rating_count).toFixed(2) : null;
  extra.icon_url = r.icon_path
    ? (/^https?:\/\//i.test(r.icon_path) ? r.icon_path : '/api/files/' + r.icon_path)
    : null;
  return Object.assign(extra, {
    id: r.id, kind: r.kind, slug: r.slug, version: r.version,
    name: r.name, summary: r.summary, description: r.description,
    tags: safeJson(r.tags, []),
    author_id: r.author_id, author_name: r.author_name,
    storage_path: r.storage_path, file_name: r.file_name,
    file_size: r.file_size, sha256: r.sha256,
    downloads: r.downloads,
    created_at: r.created_at, updated_at: r.updated_at,
    url: /^https?:\/\//i.test(r.storage_path)
      ? r.storage_path
      : '/api/files/' + r.storage_path,
  });
}

function safeJson(s, fallback) {
  try { return JSON.parse(s); } catch { return fallback; }
}


/* ---------- PostgREST-shaped table access -------------------
   The community page was written against the Supabase client and
   is about five hundred lines of it. Rather than rewrite that
   page, this endpoint speaks the small slice of PostgREST it
   actually uses, and a shim in the browser maps the client calls
   onto it. Tables and columns are allow-listed, so this is not a
   general query gateway.                                        */

// `cards` is what the older pages call the catalogue table. The
// alias keeps cards.js and publications.js working unchanged.
const TABLE_ALIAS = { cards: 'catalog' };

const TABLES = {
  catalog:       { cols: ['id','kind','slug','version','name','summary','description','tags','author_id','author_name','storage_path','file_name','file_size','sha256','downloads','published','created_at','updated_at'],
                   insert: ['kind','slug','version','name','summary','description','tags','storage_path','file_name','file_size','sha256'], owner: 'author_id' },
  posts:         { cols: ['id','created_at','author_id','author_name','author_img','title','body','kind','pipeline','vote_count','reply_count','hidden'],
                   insert: ['title','body','kind','pipeline'], owner: 'author_id' },
  replies:       { cols: ['id','created_at','post_id','author_id','author_name','author_img','body','hidden'],
                   insert: ['post_id','body'], owner: 'author_id' },
  votes:         { cols: ['post_id','author_id'], insert: ['post_id'], owner: 'author_id' },
  notifications: { cols: ['id','created_at','user_id','actor_name','kind','post_id','reply_id','body','read','link'],
                   insert: [], owner: 'user_id' },
  reports:       { cols: ['id','created_at','reporter','target_kind','target_id','reason','resolved'],
                   insert: ['target_kind','target_id','reason'], owner: 'reporter' },
};

function parseFilter(value) {
  // "eq.3" -> ['=', '3'] ; "in.(a,b)" -> ['IN', ['a','b']]
  const m = String(value).match(/^(eq|neq|gt|lt|gte|lte|like|ilike|in|is)\.(.*)$/s);
  if (!m) return null;
  const [, op, raw] = m;
  const map = { eq: '=', neq: '<>', gt: '>', lt: '<', gte: '>=', lte: '<=', like: 'LIKE', ilike: 'LIKE' };
  if (op === 'in') {
    const items = raw.replace(/^\(|\)$/g, '').split(',').map(s => s.trim().replace(/^"|"$/g, ''));
    return { op: 'IN', values: items };
  }
  if (op === 'is') return { op: 'IS', values: [raw === 'null' ? null : raw] };
  return { op: map[op], values: [raw] };
}

async function tableRoute(table, request, env, url, parts) {
  table = TABLE_ALIAS[table] || table;
  const spec = TABLES[table];
  if (!spec) return bad('unknown table', 404);

  const method = request.method.toUpperCase();
  const user = await verifyClerk(request, env);

  if (method === 'GET') {
    const where = [], binds = [];
    for (const [key, value] of url.searchParams) {
      if (['select','order','limit','offset','on_conflict'].includes(key)) continue;
      if (!spec.cols.includes(key)) continue;
      const f = parseFilter(value);
      if (!f) continue;
      if (f.op === 'IN') {
        if (!f.values.length) { where.push('0'); continue; }
        where.push(`${key} IN (${f.values.map(() => '?').join(',')})`);
        binds.push(...f.values);
      } else if (f.op === 'IS') {
        where.push(`${key} IS ${f.values[0] === null ? 'NULL' : '?'}`);
        if (f.values[0] !== null) binds.push(f.values[0]);
      } else {
        where.push(`${key} ${f.op} ?`);
        binds.push(f.op === 'LIKE' ? f.values[0] : f.values[0]);
      }
    }

    // notifications are private to their owner
    if (table === 'notifications') {
      if (!user) return json([]);
      where.push('user_id = ?'); binds.push(user.id);
    }

    let sql = `SELECT * FROM ${table}`;
    if (where.length) sql += ' WHERE ' + where.join(' AND ');

    const order = url.searchParams.get('order');
    if (order) {
      const [col, dir] = order.split('.');
      if (spec.cols.includes(col)) sql += ` ORDER BY ${col} ${dir === 'desc' ? 'DESC' : 'ASC'}`;
    }
    const limit = Math.min(parseInt(url.searchParams.get('limit') || '100', 10) || 100, 200);
    sql += ` LIMIT ${limit}`;
    const offset = parseInt(url.searchParams.get('offset') || '0', 10) || 0;
    if (offset) sql += ` OFFSET ${offset}`;

    const { results } = await env.DB.prepare(sql).bind(...binds).all();
    return json(results || []);
  }

  if (!user) return bad('sign in required', 401);

  if (method === 'POST') {
    const body = await request.json().catch(() => null);
    const rows = Array.isArray(body) ? body : [body];
    const out = [];
    for (const row of rows) {
      if (!row) continue;
      const cols = ['id'], vals = [uuid()];
      for (const c of spec.insert) {
        if (row[c] !== undefined) { cols.push(c); vals.push(row[c]); }
      }
      // identity always comes from the verified token
      if (spec.owner) { cols.push(spec.owner); vals.push(user.id); }
      if (spec.cols.includes('author_name')) { cols.push('author_name'); vals.push(user.name); }
      if (spec.cols.includes('author_img'))  { cols.push('author_img');  vals.push(user.img); }

      if (table === 'votes') {
        await env.DB.batch([
          env.DB.prepare(`INSERT OR IGNORE INTO votes (post_id, author_id) VALUES (?, ?)`).bind(row.post_id, user.id),
          env.DB.prepare(`UPDATE posts SET vote_count = (SELECT COUNT(*) FROM votes WHERE post_id = ?) WHERE id = ?`).bind(row.post_id, row.post_id),
        ]);
        out.push({ post_id: row.post_id, author_id: user.id });
        continue;
      }

      const placeholders = cols.map(() => '?').join(',');
      await env.DB.prepare(`INSERT INTO ${table} (${cols.join(',')}) VALUES (${placeholders})`).bind(...vals).run();
      const created = await env.DB.prepare(`SELECT * FROM ${table} WHERE id = ?`).bind(vals[0]).first();
      out.push(created);
    }
    return json(out, 201);
  }

  if (method === 'PATCH' || method === 'DELETE') {
    const id = url.searchParams.get('id');
    const postId = url.searchParams.get('post_id');
    const idFilter = id ? parseFilter(id) : null;
    const postFilter = postId ? parseFilter(postId) : null;

    if (table === 'votes' && postFilter) {
      await env.DB.batch([
        env.DB.prepare(`DELETE FROM votes WHERE post_id = ? AND author_id = ?`).bind(postFilter.values[0], user.id),
        env.DB.prepare(`UPDATE posts SET vote_count = (SELECT COUNT(*) FROM votes WHERE post_id = ?) WHERE id = ?`).bind(postFilter.values[0], postFilter.values[0]),
      ]);
      return json([]);
    }

    if (!idFilter) return bad('an id filter is required');
    const target = await env.DB.prepare(`SELECT * FROM ${table} WHERE id = ?`).bind(idFilter.values[0]).first();
    if (!target) return json([]);

    const owns = spec.owner && target[spec.owner] === user.id;
    if (!owns && !isAdmin(user, env)) return bad('not yours', 403);

    if (method === 'DELETE') {
      await env.DB.prepare(`DELETE FROM ${table} WHERE id = ?`).bind(idFilter.values[0]).run();
      return json([target]);
    }

    const patch = await request.json().catch(() => ({}));
    const sets = [], binds = [];
    for (const [k, v] of Object.entries(patch)) {
      if (!spec.cols.includes(k) || k === 'id' || k === spec.owner) continue;
      sets.push(`${k} = ?`); binds.push(v);
    }
    if (!sets.length) return json([target]);
    binds.push(idFilter.values[0]);
    await env.DB.prepare(`UPDATE ${table} SET ${sets.join(', ')} WHERE id = ?`).bind(...binds).run();
    const next = await env.DB.prepare(`SELECT * FROM ${table} WHERE id = ?`).bind(idFilter.values[0]).first();
    return json([next]);
  }

  return bad('method not allowed', 405);
}

/* ============================================================
   ROUTER
   ============================================================ */


/* ---------- moderators are told about new entries ------------
   Every new entry waits for a moderator. Two ways to know:
   1. always: a notification for each id of ADMIN_IDS, shown in
      the account menu next to the "Moderation" link;
   2. if a mail key is set: one email to ADMIN_EMAIL (comma list),
      sent through Resend (RESEND_API_KEY). Without the key the
      email part does nothing. */
async function notifyModerators(env, row, origin) {
  if (!row) return;
  const ids = String(env.ADMIN_IDS || '').split(',').map(s => s.trim()).filter(Boolean);
  const body = `New ${row.kind} waiting for review: « ${row.name} » ${row.version || ''} by ${row.display_name || row.author_name || 'someone'}.`.replace(/\s+\./, '.');
  for (const uid of ids) {
    await env.DB.prepare(
      `INSERT INTO notifications (id, user_id, actor_name, kind, body, link)
       VALUES (lower(hex(randomblob(16))), ?1, 'Moderation', 'review', ?2, '/admin/')`
    ).bind(uid, body).run().catch(() => {});
  }
  const to = String(env.ADMIN_EMAIL || '').split(',').map(s => s.trim()).filter(Boolean);
  if (!env.RESEND_API_KEY || !to.length) return;
  const link = (origin || 'https://eeg.studio') + '/admin/';
  const esc = v => String(v || '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  await fetch('https://api.resend.com/emails', {
    method: 'POST',
    headers: { authorization: 'Bearer ' + env.RESEND_API_KEY, 'content-type': 'application/json' },
    body: JSON.stringify({
      from: env.MAIL_FROM || 'Signal Studio <moderation@eeg.studio>',
      to,
      subject: `[Signal Studio] To review: ${row.name}`,
      text: body + '\n\nApprove or reject it here: ' + link,
      html: `<p>${esc(body)}</p><p><a href="${link}">Open the review queue</a></p>`,
    }),
  });
}

export async function onRequest(context) {
  const { request, env, params } = context;
  const parts = (params.route || []).filter(Boolean);
  const url = new URL(request.url);
  const method = request.method.toUpperCase();
  const seg = (i) => parts[i] || '';

  // Deux fichiers statiques vivent sous /api/ : la page de doc de
  // l'API et le rapport de validation. La Function attrape tout
  // /api/*, donc sans ceci les deux repondaient 404 (le lien "API
  // docs" du pied de page sur les 154 pages, et "Raw JSON").
  if ((seg(0) === 'docs' || seg(0) === 'validation.json') && (method === 'GET' || method === 'HEAD')) {
    if (env.ASSETS) return env.ASSETS.fetch(request);
  }

  if (!env.DB) return bad('database binding missing', 503);

  /* ---- /api/catalog/health ------------------------------- */
  if (seg(0) === 'catalog' && seg(1) === 'health') {
    try {
      const row = await env.DB.prepare(
        `SELECT COUNT(*) AS n FROM catalog WHERE published = 1`
      ).first();
      return json({ ok: true, items: row ? row.n : 0, at: nowIso() },
                   200, { 'cache-control': 'public, max-age=30' });
    } catch (e) {
      return json({ ok: false, error: 'database unavailable' }, 503);
    }
  }

  /* ---- /api/catalog ------------------------------------- */
  if (seg(0) === 'catalog' && !seg(1)) {
    if (method === 'GET') {
      const kind     = url.searchParams.get('kind');
      const q        = (url.searchParams.get('q') || '').trim();
      const category = (url.searchParams.get('category') || '').trim();
      const tag      = (url.searchParams.get('tag') || '').trim();
      const author   = (url.searchParams.get('author') || '').trim();
      const compat   = (url.searchParams.get('compat') || '').trim();  // app version
      const mine     = url.searchParams.get('mine') === '1';
      const limit    = Math.min(parseInt(url.searchParams.get('limit') || '200', 10) || 200, 500);

      // Quatre tris. `name` trie sans tenir compte de la casse, sinon
      // "Zeta" passerait avant "alpha".
      const SORTS = {
        downloads: 'downloads DESC, updated_at DESC',
        recent:    'updated_at DESC',
        rating:    'CASE WHEN rating_count = 0 THEN 0 ELSE (rating_sum * 1.0 / rating_count) END DESC, rating_count DESC',
        name:      'name COLLATE NOCASE ASC',
      };
      const sort = SORTS[url.searchParams.get('sort')] || SORTS.downloads;

      if (kind && !KINDS.has(kind)) return bad('unknown kind');
      if (!kind || kind === 'workflow') await ensureStandardWorkflows(env, request);

      const status = url.searchParams.get('status');
      let user = await verifyClerk(request, env);
      if (mine && !user) return bad('sign in required', 401);
      const admin = isAdmin(user, env);
      const seeAll = admin || (mine && !!user);
      // `all=1` est reserve aux administrateurs : la file de moderation
      // doit pouvoir atteindre n'importe quelle entree, quel que soit
      // son etat de visibilite.
      const seeEverything = url.searchParams.get('all') === '1' && admin;

      let sql, binds = [];
      const where = [];

      if (q) {
        sql = `SELECT c.* FROM catalog_fts f JOIN catalog c ON c.rowid = f.rowid WHERE catalog_fts MATCH ?1`;
        binds.push(q.replace(/["']/g, ' ') + '*');
      } else {
        sql = `SELECT c.* FROM catalog c WHERE 1=1`;
      }

      where.push('c.published = 1');
      if (seeEverything) { /* aucun filtre de visibilite */ }
      else if (!seeAll) {
        // Le public ne voit que l'approuve ET le public. Un auteur voit
        // ses brouillons ; une entree "unlisted" reste accessible par son
        // adresse directe mais ne sort jamais d'une liste.
        // Un auteur connecte voit aussi ses propres entrees en attente,
        // sinon ce qu'il vient de publier semble avoir disparu.
        if (user) {
          binds.push(user.id);
          where.push(`((c.approved = 1 AND c.visibility = 'public') OR c.author_id = ?${binds.length})`);
        } else {
          where.push("c.approved = 1");
          where.push("c.visibility = 'public'");
        }
      }
      if (kind)     { binds.push(kind);            where.push(`c.kind = ?${binds.length}`); }
      // `mine=1` liste vos publications. `all=1` est reserve aux
      // administrateurs et liste tout, quel que soit l'etat, pour que
      // la moderation puisse atteindre n'importe quelle entree.
      if (mine && !seeEverything) { binds.push(user.id); where.push(`c.author_id = ?${binds.length}`); }
      if (author)   { binds.push(author);          where.push(`c.publisher = ?${binds.length}`); }
      if (category) { binds.push('%"' + category + '"%'); where.push(`c.categories LIKE ?${binds.length}`); }
      if (tag)      { binds.push('%"' + tag + '"%');      where.push(`c.tags LIKE ?${binds.length}`); }
      if (status === 'pending'  && admin) where.push('c.approved = 0');
      if (status === 'rejected' && admin) where.push('c.approved = -1');

      sql += ' AND ' + where.join(' AND ');
      sql += ` ORDER BY ${sort.replace(/\b(downloads|updated_at|rating_sum|rating_count|name)\b/g, 'c.$1')}`;
      binds.push(limit);
      sql += ` LIMIT ?${binds.length}`;

      const { results } = await env.DB.prepare(sql).bind(...binds).all();
      let items = (results || []).map(rowToItem);

      // Compatibilite : filtre cote serveur sur min_app / max_app.
      if (compat) {
        const v = (x) => String(x || '0').split('.').map(n => parseInt(n, 10) || 0);
        const cmp = (a, b) => { const A = v(a), B = v(b);
          for (let i = 0; i < 3; i++) { if ((A[i]||0) !== (B[i]||0)) return (A[i]||0) - (B[i]||0); } return 0; };
        items = items.filter(it =>
          (!it.min_app || cmp(compat, it.min_app) >= 0) &&
          (!it.max_app || cmp(compat, it.max_app) <= 0));
      }

      // Facettes calculees sur le resultat, pour que l'interface puisse
      // afficher les compteurs sans une seconde requete.
      const facets = { kind: {}, category: {}, tag: {}, author: {} };
      for (const it of items) {
        facets.kind[it.kind] = (facets.kind[it.kind] || 0) + 1;
        for (const c of (it.categories || [])) facets.category[c] = (facets.category[c] || 0) + 1;
        for (const t of (it.tags || []))       facets.tag[t] = (facets.tag[t] || 0) + 1;
        const a = it.display_name || it.author_name;
        if (a) facets.author[a] = (facets.author[a] || 0) + 1;
      }

      return json({ ok: true, items, facets, count: items.length },
                   // une reponse qui contient les entrees en attente d'un
                   // compte ne doit jamais etre servie a quelqu'un d'autre
                   200, { 'cache-control': user ? 'private, no-store' : 'public, max-age=20' });
    }

    if (method === 'POST') {
      const user = await authenticate(request, env);
      if (!user) return bad('sign in required', 401);

      const b = await request.json().catch(() => null);
      if (!b || !b.name || !b.kind) return bad('name and kind are required');
      if (!KINDS.has(b.kind)) return bad('unknown kind');

      const slug    = slugify(b.slug || b.name);
      const version = String(b.version || '1.0.0');
      const id      = uuid();

      // A slug belongs to whoever published it first.
      const owner = await env.DB.prepare(
        `SELECT author_id FROM catalog WHERE kind = ?1 AND slug = ?2 LIMIT 1`
      ).bind(b.kind, slug).first();
      if (owner && owner.author_id !== user.id && !isAdmin(user, env)) {
        return bad('that slug belongs to another author', 409);
      }

      // Paper: the citation and the steps are read from the .sspaper and checked.
      let paperMeta = null;
      if (b.kind === 'paper') {
        let src = (b.metadata && typeof b.metadata === 'object' && b.metadata.paper) ? b.metadata : null;
        if (!src) src = await paperMetaFromFile(env, String(b.storage_path || ''));
        if (!src || !src.paper || !src.paper.title) {
          return bad('a paper needs its citation: upload a .sspaper file (format signal-studio.paper)');
        }
        paperMeta = cleanPaperMeta(src);
        if (!paperMeta.paper.doi && !paperMeta.paper.url) return bad('a paper needs a DOI or a URL');
      }

      // slug editeur : stable, derive du compte, jamais choisi par le client
      const pub = slugify(b.publisher || user.name || user.id).slice(0, 40);
      const arr = (v, n) => JSON.stringify(Array.isArray(v) ? v.slice(0, n) : []);

      try {
        await env.DB.prepare(
          `INSERT INTO catalog
             (id, kind, slug, version, name, summary, description, tags,
              author_id, author_name, storage_path, file_name, file_size, sha256,
              icon_path, display_name, publisher, unique_id, readme, changelog,
              screenshots, categories, repo_url, homepage, issues_url, license,
              min_app, max_app, platforms, dependencies, visibility, scan_status, org_slug, approved)
           VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,
                   ?15,?16,?17,?18,?19,?20,?21,?22,?23,?24,?25,?26,?27,?28,?29,?30,?31,?32,?33,?34)`
        ).bind(
          id, b.kind, slug, version, String(b.name).slice(0, 160),
          String(b.summary || '').slice(0, 400),
          String(b.description || '').slice(0, 20000),
          arr(b.tags, 12),
          user.id, user.name,
          String(b.storage_path || ''), String(b.file_name || ''),
          parseInt(b.file_size || 0, 10) || 0, String(b.sha256 || ''),
          String(b.icon_path || ''),
          String(b.display_name || user.name || '').slice(0, 120),
          pub, pub + '.' + slug,
          String(b.readme || '').slice(0, 60000),
          String(b.changelog || '').slice(0, 20000),
          arr(b.screenshots, 8), arr(b.categories, 6),
          String(b.repo_url || ''), String(b.homepage || ''),
          String(b.issues_url || ''), String(b.license || ''),
          String(b.min_app || ''), String(b.max_app || ''),
          arr(b.platforms, 4), arr(b.dependencies, 20),
          ['public','unlisted','draft'].includes(b.visibility) ? b.visibility : 'public',
          String(b.scan_status || 'pending'), String(b.org_slug || ''),
          // a moderator's own entry needs no second moderator
          isAdmin(user, env) ? 1 : 0
        ).run();
      } catch (e) {
        if (String(e.message || '').includes('UNIQUE')) {
          return bad('that version already exists', 409);
        }
        throw e;
      }

      if (paperMeta) {
        await env.DB.prepare(`UPDATE catalog SET metadata = ?1 WHERE id = ?2`)
          .bind(JSON.stringify(paperMeta), id).run()
          .catch(() => {});  // before migrate-008: the paper still lists, without its steps
      }

      const row = await env.DB.prepare(`SELECT * FROM catalog WHERE id = ?1`).bind(id).first();
      if (!isAdmin(user, env)) {
        const job = notifyModerators(env, row, url.origin).catch(() => {});
        if (context.waitUntil) context.waitUntil(job); else await job;
      }
      return json({ ok: true, item: rowToItem(row) }, 201);
    }

    return bad('method not allowed', 405);
  }

  /* ---- /api/catalog/:id --------------------------------- */
  if (seg(0) === 'catalog' && seg(1) && !seg(2)) {
    const id = seg(1);
    const row = await env.DB.prepare(`SELECT * FROM catalog WHERE id = ?1`).bind(id).first();
    if (!row) return bad('not found', 404);

    if (method === 'GET') return json({ ok: true, item: rowToItem(row) });

    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    if (row.author_id !== user.id && !isAdmin(user, env)) return bad('not yours', 403);

    if (method === 'PATCH') {
      const b = await request.json().catch(() => ({}));
      // Une modification de contenu par l'auteur repasse en attente.
      // Un admin peut editer sans declencher ce retour.
      const requeue = !isAdmin(user, env);
      if (!requeue && row.author_id !== user.id) {
        // Un moderateur qui edite l'entree de quelqu'un d'autre laisse
        // une trace. Sans cela, personne ne peut savoir qui a change quoi.
        await env.DB.prepare(
          `INSERT INTO moderation_log (actor_id, action, target, note) VALUES (?1,?2,?3,?4)`
        ).bind(user.id, 'catalog:edit', id,
               'edited fields: ' + Object.keys(b).join(', ')).run().catch(() => {});
      }
      await env.DB.prepare(
        `UPDATE catalog SET
           name = COALESCE(?2, name),
           summary = COALESCE(?3, summary),
           description = COALESCE(?4, description),
           tags = COALESCE(?5, tags),
           published = COALESCE(?6, published),
           readme = COALESCE(?7, readme),
           changelog = COALESCE(?8, changelog),
           icon_path = COALESCE(?9, icon_path),
           screenshots = COALESCE(?10, screenshots),
           categories = COALESCE(?11, categories),
           repo_url = COALESCE(?12, repo_url),
           homepage = COALESCE(?13, homepage),
           issues_url = COALESCE(?14, issues_url),
           license = COALESCE(?15, license),
           min_app = COALESCE(?16, min_app),
           platforms = COALESCE(?17, platforms),
           dependencies = COALESCE(?18, dependencies),
           display_name = COALESCE(?19, display_name),
           version = COALESCE(?26, version),
           slug = COALESCE(?27, slug),
           author_name = COALESCE(?28, author_name),
           summary = COALESCE(?3, summary),
           visibility = COALESCE(?21, visibility),
           deprecated = COALESCE(?22, deprecated),
           deprecated_note = COALESCE(?23, deprecated_note),
           superseded_by = COALESCE(?24, superseded_by),
           max_app = COALESCE(?25, max_app),
           approved = CASE WHEN ?20 = 1 THEN 0 ELSE approved END,
           updated_at = datetime('now')
         WHERE id = ?1`
      ).bind(
        id,
        b.name ?? null, b.summary ?? null, b.description ?? null,
        b.tags ? JSON.stringify(b.tags) : null,
        b.published === undefined ? null : (b.published ? 1 : 0),
        b.readme ?? null, b.changelog ?? null, b.icon_path ?? null,
        b.screenshots ? JSON.stringify(b.screenshots) : null,
        b.categories ? JSON.stringify(b.categories) : null,
        b.repo_url ?? null, b.homepage ?? null, b.issues_url ?? null,
        b.license ?? null, b.min_app ?? null,
        b.platforms ? JSON.stringify(b.platforms) : null,
        b.dependencies ? JSON.stringify(b.dependencies) : null,
        b.display_name ?? null,
        requeue ? 1 : 0,
        ['public','unlisted','draft'].includes(b.visibility) ? b.visibility : null,
        b.deprecated === undefined ? null : (b.deprecated ? 1 : 0),
        b.deprecated_note ?? null,
        b.superseded_by ?? null,
        b.max_app ?? null,
        // Version, identifiant et nom d'auteur : administrateurs
        // seulement. Un auteur qui renomme une version deja installee
        // casse la reproductibilite de tous ceux qui l'ont prise.
        isAdmin(user, env) ? (b.version ?? null) : null,
        isAdmin(user, env) ? (b.slug ?? null) : null,
        isAdmin(user, env) ? (b.author_name ?? null) : null
      ).run();
      const next = await env.DB.prepare(`SELECT * FROM catalog WHERE id = ?1`).bind(id).first();
      return json({ ok: true, item: rowToItem(next) });
    }

    if (method === 'DELETE') {
      if (row.storage_path && env.FILES && !/^https?:/i.test(row.storage_path)) {
        await env.FILES.delete(row.storage_path).catch(() => {});
      }
      await env.DB.prepare(`DELETE FROM catalog WHERE id = ?1`).bind(id).run();
      if (isAdmin(user, env) && row.author_id !== user.id) {
        await env.DB.prepare(
          `INSERT INTO moderation_log (actor_id, action, target) VALUES (?1,'delete',?2)`
        ).bind(user.id, id).run();
      }
      return json({ ok: true });
    }

    return bad('method not allowed', 405);
  }

  /* ---- /api/catalog/:id/download ------------------------ */
  if (seg(0) === 'catalog' && seg(1) && seg(2) === 'download' && method === 'POST') {
    const id = seg(1);
    await env.DB.prepare(`UPDATE catalog SET downloads = downloads + 1 WHERE id = ?1`).bind(id).run();

    // Si la personne est connectee, on retient qu'elle a installe cette
    // entree. C'est ce qui permet de marquer un avis comme venant de
    // quelqu'un qui s'en est reellement servi.
    const user = await verifyClerk(request, env);
    if (user) {
      const row = await env.DB.prepare(`SELECT slug, kind, version FROM catalog WHERE id = ?1`).bind(id).first();
      await env.DB.prepare(
        `INSERT INTO installs (id, item_id, slug, kind, user_id, version)
         VALUES (?1,?2,?3,?4,?5,?6)
         ON CONFLICT(item_id, user_id) DO UPDATE SET at = datetime('now'), version = excluded.version`
      ).bind(uuid(), id, row ? row.slug : '', row ? row.kind : '', user.id, row ? row.version : '')
       .run().catch(() => {});
    }
    return json({ ok: true });
  }

  /* ---- /api/files/* ------------------------------------- */
  if (seg(0) === 'files') {
    if (!env.FILES) return bad('storage binding missing', 503);
    const key = parts.slice(1).join('/');
    if (!key) return bad('missing key');

    if (method === 'GET' || method === 'HEAD') {
      const obj = await env.FILES.get(key);
      if (!obj) return bad('not found', 404);
      const headers = new Headers();
      obj.writeHttpMetadata(headers);
      headers.set('etag', obj.httpEtag);
      headers.set('cache-control', 'public, max-age=31536000, immutable');
      headers.set('content-disposition',
        'attachment; filename="' + key.split('/').pop().replace(/"/g, '') + '"');
      return new Response(method === 'HEAD' ? null : obj.body, { headers });
    }

    if (method === 'PUT') {
      const user = await authenticate(request, env);
      if (!user) return bad('sign in required', 401);
      // Keys are namespaced by user so one author cannot overwrite another's file.
      if (!key.startsWith(`u/${user.id}/`) && !isAdmin(user, env)) {
        return bad('upload path must start with u/<your id>/', 403);
      }
      const body = await request.arrayBuffer();
      if (body.byteLength > 200 * 1024 * 1024) return bad('file too large (200 MB limit)', 413);
      const digest = await crypto.subtle.digest('SHA-256', body);
      const sha = [...new Uint8Array(digest)].map(b => b.toString(16).padStart(2, '0')).join('');
      await env.FILES.put(key, body, {
        httpMetadata: { contentType: request.headers.get('content-type') || 'application/octet-stream' },
      });
      return json({ ok: true, key, size: body.byteLength, sha256: sha }, 201);
    }

    return bad('method not allowed', 405);
  }

  /* ---- /api/release/latest ------------------------------ */
  if (seg(0) === 'release' && (seg(1) === 'latest' || !seg(1))) {
    const asked = url.searchParams.get('channel');
    const channel = asked === 'beta' || asked === 'nightly' ? asked : 'stable';
    const m = await latestRelease(env, context, channel);
    if (!m) return json({ ok: false, error: 'no release published yet' }, 404);
    return json(m, 200, { 'cache-control': 'public, max-age=300' });
  }

  /* ---- /api/release/all --------------------------------
     Toutes les versions, tous canaux. La page d'archive en a
     besoin, et l'updater s'en sert pour trouver un chemin de
     mise a jour differentielle. */
  if (seg(0) === 'release' && seg(1) === 'all') {
    const repo = env.GITHUB_REPO;
    if (!repo) return json({ ok: false, error: 'no repository configured' }, 503);

    const cache = caches.default;
    const key = new Request('https://cache.eeg.studio/release/all');
    const hit = await cache.match(key);
    if (hit) return new Response(hit.body, hit);

    try {
      const r = await fetch(`https://api.github.com/repos/${repo}/releases?per_page=100`,
                            { headers: ghHeaders(env) });
      if (!r.ok) throw new Error(String(r.status));
      const rels = (await r.json()).filter(x => !x.draft);

      const items = [];
      for (const rel of rels) {
        const m = manifestFromGithubRelease(rel);
        m.channel = channelOf(rel);
        // Les deltas sont des assets nommes
        // SignalStudio-<from>-to-<to>-<platform>.patch
        m.deltas = (rel.assets || [])
          .filter(a => /\.patch$/i.test(a.name))
          .map(a => {
            const mm = a.name.match(/-([\d.]+)-to-([\d.]+)-(\w+)/);
            return mm ? { from: mm[1], to: mm[2], platform: mm[3],
                          url: a.browser_download_url, size: a.size, name: a.name } : null;
          }).filter(Boolean);
        items.push(m);
      }

      const out = json({ ok: true, items }, 200, { 'cache-control': 'public, max-age=600' });
      ctx.waitUntil(cache.put(key, out.clone()));
      return out;
    } catch (e) {
      // Repli sur la copie D1, pour que l'archive survive a une panne GitHub
      const { results } = await env.DB.prepare(
        `SELECT payload FROM releases ORDER BY published_at DESC LIMIT 100`).all();
      return json({ ok: true, items: (results || []).map(r => safeJson(r.payload, null)).filter(Boolean),
                    source: 'cache' });
    }
  }

  /* ---- /api/release/delta ------------------------------
     Le chemin de mise a jour le plus court entre deux versions.
     L'application demande "je suis en X, quelle est la suite",
     et recoit soit un correctif, soit l'installeur complet. */
  if (seg(0) === 'release' && seg(1) === 'delta') {
    const from = url.searchParams.get('from');
    const platform = url.searchParams.get('platform') || 'windows';
    const channel = url.searchParams.get('channel') || 'stable';
    if (!from) return bad('from is required');

    const latest = await latestRelease(env, context, channel);
    if (!latest) return json({ ok: false, error: 'no release published yet' }, 404);
    if (latest.version === from) return json({ ok: true, up_to_date: true });

    // Cherche un correctif direct de `from` vers la derniere version
    let delta = null;
    try {
      const all = await fetch(new URL('/api/release/all', request.url).toString())
        .then(r => r.json());
      const target = (all.items || []).find(x => x.version === latest.version);
      if (target && target.deltas) {
        delta = target.deltas.find(d => d.from === from && d.platform === platform) || null;
      }
    } catch { /* pas de correctif : on sert l'installeur complet */ }

    const full = (latest.assets || []).find(a => a.platform === platform);
    return json({
      ok: true,
      up_to_date: false,
      version: latest.version,
      channel: latest.channel,
      notes_url: latest.notes_url,
      delta,                       // null quand aucun correctif ne convient
      full: full || null,
      // Le gain, pour que l'application puisse dire pourquoi c'est rapide
      saving: (delta && full && full.size)
        ? Math.round(100 - (delta.size / full.size) * 100) : 0,
    }, 200, { 'cache-control': 'public, max-age=300' });
  }

  /* ---- /api/release/appcast.xml ------------------------- */
  if (seg(0) === 'release' && seg(1) === 'appcast.xml') {
    const m = await latestRelease(env, context, 'stable');
    if (!m) return new Response('<rss version="2.0"><channel><title>Signal Studio</title></channel></rss>',
      { headers: { 'content-type': 'application/xml' } });
    return new Response(appcastXml(m, env), {
      headers: { 'content-type': 'application/xml; charset=utf-8', 'cache-control': 'public, max-age=300' },
    });
  }

  /* ---- /api/forum/posts --------------------------------- */
  if (seg(0) === 'forum' && seg(1) === 'posts' && !seg(2)) {
    if (method === 'GET') {
      const q        = (url.searchParams.get('q') || '').trim();
      const category = (url.searchParams.get('category') || '').trim();
      const state    = url.searchParams.get('state');       // open | resolved
      const limit    = Math.min(parseInt(url.searchParams.get('limit') || '50', 10) || 50, 100);

      const SORTS = {
        recent: 'p.last_activity DESC',
        top:    'p.vote_count DESC, p.last_activity DESC',
        new:    'p.created_at DESC',
        unanswered: 'p.reply_count ASC, p.created_at DESC',
      };
      const sort = SORTS[url.searchParams.get('sort')] || SORTS.recent;

      const binds = [];
      let sql;
      if (q) {
        // FTS5 sur titre et corps. Sans lui la recherche etait un LIKE
        // dans le navigateur sur les cinquante derniers fils.
        binds.push(q.replace(/["']/g, ' ') + '*');
        sql = `SELECT p.* FROM posts_fts f JOIN posts p ON p.rowid = f.rowid
               WHERE posts_fts MATCH ?1 AND p.hidden = 0 AND p.merged_into = ''`;
      } else {
        sql = `SELECT p.* FROM posts p WHERE p.hidden = 0 AND p.merged_into = ''`;
      }
      if (category) { binds.push(category); sql += ` AND p.category = ?${binds.length}`; }
      if (state === 'open')     sql += ' AND p.resolved = 0';
      if (state === 'resolved') sql += ' AND p.resolved = 1';

      // Les fils epingles remontent toujours, quel que soit le tri.
      sql += ` ORDER BY p.pinned DESC, ${sort}`;
      binds.push(limit);
      sql += ` LIMIT ?${binds.length}`;

      const { results } = await env.DB.prepare(sql).bind(...binds).all();

      const cats = await env.DB.prepare(
        `SELECT category, COUNT(*) AS n FROM posts WHERE hidden = 0 AND merged_into = ''
         GROUP BY category ORDER BY n DESC`
      ).all();

      return json({ ok: true, items: results || [], categories: cats.results || [] },
                   200, { 'cache-control': 'public, max-age=15' });
    }
    if (method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const guard = await guardWrite(request, env, user, 'post');
      if (guard) return guard;

      const b = await request.json().catch(() => ({}));
      if (!b.title) return bad('a title is required');
      const id = uuid();
      const CATS = ['general', 'help', 'cards', 'workflows', 'bugs', 'showcase', 'meta'];
      await env.DB.prepare(
        `INSERT INTO posts (id, author_id, author_name, author_img, title, body, kind,
                            pipeline, category, last_activity)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,datetime('now'))`
      ).bind(id, user.id, user.name, user.img,
             String(b.title).slice(0, 200), String(b.body || '').slice(0, 20000),
             b.kind === 'pipeline' ? 'pipeline' : 'message',
             b.pipeline ? String(b.pipeline).slice(0, 20000) : null,
             CATS.includes(b.category) ? b.category : 'general').run();

      const mentioned = await recordMentions(env, b.body, user, id, '');
      const row = await env.DB.prepare(`SELECT * FROM posts WHERE id = ?1`).bind(id).first();
      return json({ ok: true, item: row, mentioned }, 201);
    }
    return bad('method not allowed', 405);
  }

  /* ---- /api/forum/posts/:id(/replies|/vote) ------------- */
  if (seg(0) === 'forum' && seg(1) === 'posts' && seg(2)) {
    const postId = seg(2);
    const sub = seg(3);

    if (!sub && method === 'GET') {
      const row = await env.DB.prepare(`SELECT * FROM posts WHERE id = ?1`).bind(postId).first();
      if (!row) return bad('not found', 404);
      return json({ ok: true, item: row });
    }

    if (sub === 'replies') {
      if (method === 'GET') {
        const { results } = await env.DB.prepare(
          `SELECT * FROM replies WHERE post_id = ?1 AND hidden = 0 ORDER BY created_at`
        ).bind(postId).all();
        return json({ ok: true, items: results || [] });
      }
      if (method === 'POST') {
        const user = await verifyClerk(request, env);
        if (!user) return bad('sign in required', 401);
        const guard = await guardWrite(request, env, user, 'reply');
        if (guard) return guard;

        const post = await env.DB.prepare(`SELECT * FROM posts WHERE id = ?1`).bind(postId).first();
        if (!post) return bad('no such thread', 404);
        if (post.locked && !isAdmin(user, env)) return bad('this thread is locked', 403);

        const b = await request.json().catch(() => ({}));
        if (!b.body) return bad('an empty reply cannot be posted');

        // Profondeur bornee a 5. Au dela, un fil devient illisible et
        // l'indentation mange la largeur.
        let depth = 0, parent = '';
        if (b.parent_id) {
          const pr = await env.DB.prepare(
            `SELECT id, depth FROM replies WHERE id = ?1 AND post_id = ?2`
          ).bind(b.parent_id, postId).first();
          if (pr) { parent = pr.id; depth = Math.min((pr.depth || 0) + 1, 5); }
        }

        const id = uuid();
        await env.DB.prepare(
          `INSERT INTO replies (id, post_id, author_id, author_name, author_img, body, parent_id, depth)
           VALUES (?1,?2,?3,?4,?5,?6,?7,?8)`
        ).bind(id, postId, user.id, user.name, user.img,
               String(b.body).slice(0, 20000), parent, depth).run();

        const mentioned = await recordMentions(env, b.body, user, postId, id);
        const row = await env.DB.prepare(`SELECT * FROM replies WHERE id = ?1`).bind(id).first();
        return json({ ok: true, item: row, mentioned }, 201);
      }
    }

    if (sub === 'vote' && method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const existing = await env.DB.prepare(
        `SELECT 1 AS v FROM votes WHERE post_id = ?1 AND author_id = ?2`
      ).bind(postId, user.id).first();
      if (existing) {
        await env.DB.batch([
          env.DB.prepare(`DELETE FROM votes WHERE post_id = ?1 AND author_id = ?2`).bind(postId, user.id),
          env.DB.prepare(`UPDATE posts SET vote_count = MAX(0, vote_count - 1) WHERE id = ?1`).bind(postId),
        ]);
        return json({ ok: true, voted: false });
      }
      await env.DB.batch([
        env.DB.prepare(`INSERT INTO votes (post_id, author_id) VALUES (?1, ?2)`).bind(postId, user.id),
        env.DB.prepare(`UPDATE posts SET vote_count = vote_count + 1 WHERE id = ?1`).bind(postId),
      ]);
      return json({ ok: true, voted: true });
    }

    return bad('method not allowed', 405);
  }

  /* ---- /api/db/:table  (community page compatibility) ---- */
  if (seg(0) === 'db' && seg(1)) {
    return tableRoute(seg(1), request, env, url, parts);
  }

  /* ---- /api/rpc/:name ----------------------------------- */
  if (seg(0) === 'rpc' && seg(1)) {
    const name = seg(1);
    const body = await request.json().catch(() => ({}));

    if (name === 'bump_download') {
      const id = body.card_id || body.id;
      if (id) await env.DB.prepare(`UPDATE catalog SET downloads = downloads + 1 WHERE id = ?`).bind(id).run();
      return json({ ok: true });
    }
    if (name === 'recount_replies' || name === 'recount') {
      await env.DB.prepare(
        `UPDATE posts SET reply_count =
           (SELECT COUNT(*) FROM replies WHERE replies.post_id = posts.id AND hidden = 0)`
      ).run();
      return json({ ok: true });
    }
    if (name === 'unanswered_posts' || name === 'unanswered') {
      const { results } = await env.DB.prepare(
        `SELECT id FROM posts WHERE hidden = 0 AND reply_count = 0 ORDER BY created_at DESC LIMIT 200`
      ).all();
      return json((results || []).map(r => r.id));
    }
    // Le tri "Unanswered" du forum attend des lignes { id }.
    if (name === 'unanswered_post_ids') {
      const { results } = await env.DB.prepare(
        `SELECT id FROM posts WHERE hidden = 0 AND reply_count = 0 ORDER BY created_at DESC LIMIT 200`
      ).all();
      return json(results || []);
    }
    // Appele apres un vote. Les votes passent par /api/db/votes, qui
    // recompte deja ; ceci recompte un fil, pour le cas ou.
    if (name === 'recount_votes') {
      const pid = body.p_id || body.post_id || body.id;
      if (!pid) return bad('p_id is required');
      await env.DB.prepare(
        `UPDATE posts SET vote_count = (SELECT COUNT(*) FROM votes WHERE post_id = ?1) WHERE id = ?1`
      ).bind(pid).run();
      return json({ ok: true });
    }
    // La barre de chiffres du forum. Elle appelait cette procedure,
    // qui n'existait pas : la barre restait vide.
    if (name === 'forum_stats') {
      const row = await env.DB.prepare(
        `SELECT
           (SELECT COUNT(*) FROM posts WHERE hidden = 0) AS total_posts,
           (SELECT COUNT(*) FROM replies WHERE hidden = 0) AS total_replies,
           (SELECT COUNT(*) FROM (SELECT author_id FROM posts UNION SELECT author_id FROM replies)) AS total_members`
      ).first();
      return json([row || { total_posts: 0, total_replies: 0, total_members: 0 }]);
    }
    if (name === 'post_reply_counts' || name === 'forum_reply_counts') {
      const { results } = await env.DB.prepare(
        `SELECT post_id, COUNT(*) AS n FROM replies WHERE hidden = 0 GROUP BY post_id`
      ).all();
      return json(results || []);
    }
    return bad('unknown procedure: ' + name, 404);
  }

  /* ---- /api/admin/queue --------------------------------- */
  /* La file de moderation. Reservee aux comptes d'ADMIN_IDS. */
  if (seg(0) === 'admin' && seg(1) === 'queue') {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('reserve aux administrateurs', 403);

    const state = url.searchParams.get('state') || 'pending';
    const flag = state === 'approved' ? 1 : state === 'rejected' ? -1 : 0;
    const { results } = await env.DB.prepare(
      `SELECT * FROM catalog WHERE approved = ?1 ORDER BY submitted_at DESC LIMIT 200`
    ).bind(flag).all();

    const counts = await env.DB.prepare(
      `SELECT
         SUM(CASE WHEN approved = 0  THEN 1 ELSE 0 END) AS pending,
         SUM(CASE WHEN approved = 1  THEN 1 ELSE 0 END) AS approved,
         SUM(CASE WHEN approved = -1 THEN 1 ELSE 0 END) AS rejected
       FROM catalog`
    ).first();

    return json({ ok: true, state, counts, items: (results || []).map(rowToItem) });
  }

  /* ---- /api/admin/review/:id ---------------------------- */
  if (seg(0) === 'admin' && seg(1) === 'review' && seg(2) && method === 'POST') {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('reserve aux administrateurs', 403);

    const b = await request.json().catch(() => ({}));
    const decision = b.decision;                    // approve | reject | requeue
    const flag = decision === 'approve' ? 1 : decision === 'reject' ? -1 : 0;
    if (!['approve', 'reject', 'requeue'].includes(decision)) return bad('decision inconnue');

    await env.DB.prepare(
      `UPDATE catalog SET approved = ?2, review_note = ?3,
                          reviewed_by = ?4, reviewed_at = datetime('now')
       WHERE id = ?1`
    ).bind(seg(2), flag, String(b.note || '').slice(0, 2000), user.id).run();

    await env.DB.prepare(
      `INSERT INTO moderation_log (actor_id, action, target, note) VALUES (?1,?2,?3,?4)`
    ).bind(user.id, decision, seg(2), String(b.note || '')).run();

    // L'auteur est prevenu dans ses notifications.
    const row = await env.DB.prepare(`SELECT author_id, name FROM catalog WHERE id = ?1`)
                            .bind(seg(2)).first();
    if (row) {
      const msg = decision === 'approve'
        ? `« ${row.name} » a ete approuve et est maintenant public.`
        : decision === 'reject'
          ? `« ${row.name} » a ete refuse. ${b.note || ''}`.trim()
          : `« ${row.name} » est repasse en attente de relecture.`;
      await env.DB.prepare(
        `INSERT INTO notifications (id, user_id, actor_name, kind, body)
         VALUES (lower(hex(randomblob(16))), ?1, 'Moderation', 'review', ?2)`
      ).bind(row.author_id, msg).run().catch(() => {});
    }

    return json({ ok: true, approved: flag });
  }

  /* ---- /api/reviews/:itemId ----------------------------- */
  if (seg(0) === 'reviews' && seg(1)) {
    const itemId = seg(1);

    if (method === 'GET') {
      const { results } = await env.DB.prepare(
        `SELECT * FROM reviews WHERE item_id = ?1 AND hidden = 0
         ORDER BY verified DESC, created_at DESC LIMIT 100`
      ).bind(itemId).all();
      return json({ ok: true, items: results || [] });
    }

    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);

    if (method === 'POST') {
      const b = await request.json().catch(() => ({}));
      const rating = Math.max(1, Math.min(5, parseInt(b.rating, 10) || 0));
      if (!rating) return bad('a rating from 1 to 5 is required');
      await env.DB.prepare(
        `INSERT INTO reviews (id, item_id, author_id, author_name, rating, body)
         VALUES (?1,?2,?3,?4,?5,?6)
         ON CONFLICT(item_id, author_id) DO UPDATE SET
           rating = excluded.rating, body = excluded.body, created_at = datetime('now')`
      ).bind(uuid(), itemId, user.id, user.name, rating,
             String(b.body || '').slice(0, 4000)).run();
      return json({ ok: true }, 201);
    }

    if (method === 'DELETE') {
      await env.DB.prepare(`DELETE FROM reviews WHERE item_id = ?1 AND author_id = ?2`)
                  .bind(itemId, user.id).run();
      return json({ ok: true });
    }
    return bad('method not allowed', 405);
  }

  /* ---- /api/publishers/:slug ---------------------------- */
  if (seg(0) === 'publishers') {
    if (seg(1) && method === 'GET') {
      const row = await env.DB.prepare(`SELECT * FROM publishers WHERE slug = ?1`)
                              .bind(seg(1)).first();
      const { results } = await env.DB.prepare(
        `SELECT * FROM catalog WHERE publisher = ?1 AND approved = 1 AND published = 1
           AND visibility = 'public'
         ORDER BY downloads DESC LIMIT 100`
      ).bind(seg(1)).all();
      const items = (results || []).map(rowToItem);
      const totals = items.reduce((a, it) => ({
        downloads: a.downloads + (it.downloads || 0),
        rated: a.rated + (it.rating_count || 0),
        sum: a.sum + (it.rating_sum || 0),
      }), { downloads: 0, rated: 0, sum: 0 });
      return json({ ok: true, publisher: row || null, items,
                    stats: { items: items.length, downloads: totals.downloads,
                             rating: totals.rated ? +(totals.sum / totals.rated).toFixed(2) : null } });
    }
    if (method === 'POST' || method === 'PATCH') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const b = await request.json().catch(() => ({}));
      const slug = slugify(b.slug || b.display_name || user.name || user.id).slice(0, 40);
      // Un nom d'editeur appartient a qui l'a pris en premier. Sans ce
      // test, la contrainte UNIQUE faisait tomber la requete en 500.
      const taken = await env.DB.prepare(`SELECT id FROM publishers WHERE slug = ?1`).bind(slug).first();
      if (taken && taken.id !== user.id) return bad('that publisher name is already taken', 409);
      await env.DB.prepare(
        `INSERT INTO publishers (id, slug, display_name, bio, affiliation, website,
                                 orcid, avatar, github, pronouns, location, updated_at)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,datetime('now'))
         ON CONFLICT(id) DO UPDATE SET
           display_name = excluded.display_name, bio = excluded.bio,
           affiliation = excluded.affiliation, website = excluded.website,
           orcid = excluded.orcid, avatar = excluded.avatar,
           github = excluded.github, pronouns = excluded.pronouns,
           location = excluded.location, updated_at = datetime('now')`
      ).bind(user.id, slug, String(b.display_name || user.name || '').slice(0, 120),
             String(b.bio || '').slice(0, 2000), String(b.affiliation || '').slice(0, 200),
             String(b.website || '').slice(0, 300), String(b.orcid || '').slice(0, 40),
             String(b.avatar || user.img || ''), String(b.github || '').slice(0, 60),
             String(b.pronouns || '').slice(0, 40), String(b.location || '').slice(0, 120)).run();
      const row = await env.DB.prepare(`SELECT * FROM publishers WHERE id = ?1`).bind(user.id).first();
      return json({ ok: true, publisher: row });
    }
  }

  /* ---- /api/stats --------------------------------------- */
  /* Ce que la page marketplace affiche en tete. Rien d'invente. */
  if (seg(0) === 'stats') {
    const byKind = await env.DB.prepare(
      `SELECT kind, COUNT(*) AS n, SUM(downloads) AS dl
       FROM catalog WHERE approved = 1 AND published = 1 GROUP BY kind`
    ).all();
    const authors = await env.DB.prepare(
      `SELECT COUNT(DISTINCT author_id) AS n FROM catalog WHERE approved = 1`
    ).first();
    return json({ ok: true, by_kind: byKind.results || [], authors: authors ? authors.n : 0 },
                 200, { 'cache-control': 'public, max-age=120' });
  }

  /* ---- /api/catalog/:id/versions ------------------------
     L'historique complet d'un slug, avec l'obsolescence. */
  if (seg(0) === 'catalog' && seg(1) && seg(2) === 'versions' && method === 'GET') {
    const row = await env.DB.prepare(`SELECT slug, kind FROM catalog WHERE id = ?1`).bind(seg(1)).first();
    if (!row) return bad('not found', 404);
    const { results } = await env.DB.prepare(
      `SELECT * FROM catalog WHERE slug = ?1 AND kind = ?2 AND approved = 1
       ORDER BY submitted_at DESC LIMIT 100`
    ).bind(row.slug, row.kind).all();
    return json({ ok: true, items: (results || []).map(rowToItem) });
  }

  /* ---- /api/catalog/:id/related -------------------------
     Entrees liees : meme categorie ou etiquettes communes,
     jamais la meme entree ni une autre version d'elle-meme. */
  if (seg(0) === 'catalog' && seg(1) && seg(2) === 'related' && method === 'GET') {
    const it = await env.DB.prepare(`SELECT * FROM catalog WHERE id = ?1`).bind(seg(1)).first();
    if (!it) return bad('not found', 404);
    const tags = safeJson(it.tags, []).concat(safeJson(it.categories, [])).slice(0, 6);
    if (!tags.length) {
      const { results } = await env.DB.prepare(
        `SELECT * FROM catalog WHERE kind = ?1 AND slug <> ?2 AND approved = 1
           AND visibility = 'public' ORDER BY downloads DESC LIMIT 6`
      ).bind(it.kind, it.slug).all();
      return json({ ok: true, items: (results || []).map(rowToItem) });
    }
    const likes = tags.map((_, i) => `(tags LIKE ?${i + 3} OR categories LIKE ?${i + 3})`).join(' OR ');
    const { results } = await env.DB.prepare(
      `SELECT * FROM catalog WHERE slug <> ?1 AND approved = 1 AND visibility = 'public'
         AND kind <> ?2 IS NOT TRUE AND (${likes})
       ORDER BY downloads DESC LIMIT 6`
    ).bind(it.slug, it.kind, ...tags.map(t => '%"' + t + '"%')).all();
    return json({ ok: true, items: (results || []).map(rowToItem) });
  }

  /* ---- /api/catalog/:id/report -------------------------- */
  if (seg(0) === 'catalog' && seg(1) && seg(2) === 'report' && method === 'POST') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const b = await request.json().catch(() => ({}));
    if (!b.reason) return bad('a reason is required');
    await env.DB.prepare(
      `INSERT INTO item_reports (id, item_id, reporter_id, reason, detail) VALUES (?1,?2,?3,?4,?5)`
    ).bind(uuid(), seg(1), user.id, String(b.reason).slice(0, 60),
           String(b.detail || '').slice(0, 4000)).run();
    return json({ ok: true }, 201);
  }

  /* ---- /api/collections --------------------------------- */
  if (seg(0) === 'collections') {
    if (!seg(1) && method === 'GET') {
      const { results } = await env.DB.prepare(
        `SELECT * FROM collections WHERE published = 1 ORDER BY position, title`
      ).all();
      const out = [];
      for (const c of (results || [])) {
        const { results: items } = await env.DB.prepare(
          `SELECT c2.* FROM collection_items ci JOIN catalog c2 ON c2.id = ci.item_id
           WHERE ci.collection_id = ?1 AND c2.approved = 1 AND c2.visibility = 'public'
           ORDER BY ci.position LIMIT 12`
        ).bind(c.id).all();
        out.push({ ...c, items: (items || []).map(rowToItem) });
      }
      return json({ ok: true, collections: out }, 200, { 'cache-control': 'public, max-age=300' });
    }
    if (seg(1) && method === 'GET') {
      const c = await env.DB.prepare(`SELECT * FROM collections WHERE slug = ?1`).bind(seg(1)).first();
      if (!c) return bad('not found', 404);
      const { results } = await env.DB.prepare(
        `SELECT c2.*, ci.note FROM collection_items ci JOIN catalog c2 ON c2.id = ci.item_id
         WHERE ci.collection_id = ?1 AND c2.approved = 1 ORDER BY ci.position`
      ).bind(c.id).all();
      return json({ ok: true, collection: c, items: (results || []).map(rowToItem) });
    }
    if (method === 'POST' || method === 'PATCH') {
      const user = await verifyClerk(request, env);
      if (!isAdmin(user, env)) return bad('administrators only', 403);
      const b = await request.json().catch(() => ({}));
      if (b.item_id && b.collection_slug) {
        const c = await env.DB.prepare(`SELECT id FROM collections WHERE slug = ?1`).bind(b.collection_slug).first();
        if (!c) return bad('no such collection', 404);
        await env.DB.prepare(
          `INSERT OR REPLACE INTO collection_items (collection_id, item_id, position, note)
           VALUES (?1,?2,?3,?4)`
        ).bind(c.id, b.item_id, parseInt(b.position || 100, 10), String(b.note || '')).run();
        return json({ ok: true });
      }
      return bad('item_id and collection_slug are required');
    }
  }

  /* ---- /api/admin/reports ------------------------------- */
  if (seg(0) === 'admin' && seg(1) === 'reports') {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('administrators only', 403);

    if (method === 'GET') {
      const state = url.searchParams.get('state') || 'open';
      const { results } = await env.DB.prepare(
        `SELECT r.*, c.name AS item_name, c.slug AS item_slug, c.kind AS item_kind
         FROM item_reports r LEFT JOIN catalog c ON c.id = r.item_id
         WHERE r.state = ?1 ORDER BY r.created_at DESC LIMIT 200`
      ).bind(state).all();
      return json({ ok: true, items: results || [] });
    }
    if (seg(2) && method === 'POST') {
      const b = await request.json().catch(() => ({}));
      await env.DB.prepare(
        `UPDATE item_reports SET state = ?2, resolution = ?3, resolved_by = ?4,
                                 resolved_at = datetime('now') WHERE id = ?1`
      ).bind(seg(2), b.state === 'dismissed' ? 'dismissed' : 'resolved',
             String(b.resolution || ''), user.id).run();
      await env.DB.prepare(
        `INSERT INTO moderation_log (actor_id, action, target, note) VALUES (?1,?2,?3,?4)`
      ).bind(user.id, 'report:' + (b.state || 'resolved'), seg(2), String(b.resolution || '')).run();
      return json({ ok: true });
    }
  }

  /* ---- /api/admin/log ----------------------------------- */
  if (seg(0) === 'admin' && seg(1) === 'log' && method === 'GET') {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('administrators only', 403);
    const { results } = await env.DB.prepare(
      `SELECT * FROM moderation_log ORDER BY at DESC LIMIT 300`
    ).all();
    return json({ ok: true, items: results || [] });
  }

  /* ---- /api/admin/scan/:id ------------------------------ */
  /* Le rapport d'analyse statique, stocke a la publication. */
  if (seg(0) === 'admin' && seg(1) === 'scan' && seg(2)) {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('administrators only', 403);
    if (method === 'GET') {
      const row = await env.DB.prepare(
        `SELECT scan_status, scan_report, scan_at FROM catalog WHERE id = ?1`
      ).bind(seg(2)).first();
      if (!row) return bad('not found', 404);
      return json({ ok: true, status: row.scan_status,
                    report: safeJson(row.scan_report, {}), at: row.scan_at });
    }
    if (method === 'POST') {
      const b = await request.json().catch(() => ({}));
      await env.DB.prepare(
        `UPDATE catalog SET scan_status = ?2, scan_report = ?3, scan_at = datetime('now') WHERE id = ?1`
      ).bind(seg(2), String(b.status || 'pending'), JSON.stringify(b.report || {})).run();
      return json({ ok: true });
    }
  }

  /* ---- /api/feed.xml and /api/feed.atom ----------------- */
  /* Nouveautes du marketplace. Deux formats parce que les
     lecteurs se partagent entre les deux, et que le cout est
     une fonction de rendu de plus. */
  if (seg(0) === 'feed.xml' || seg(0) === 'feed.atom') {
    const atom = seg(0) === 'feed.atom';
    const kind = url.searchParams.get('kind');
    let sql = `SELECT * FROM catalog WHERE approved = 1 AND visibility = 'public'`;
    const binds = [];
    if (kind && KINDS.has(kind)) { binds.push(kind); sql += ` AND kind = ?${binds.length}`; }
    sql += ` ORDER BY submitted_at DESC LIMIT 40`;
    const { results } = await env.DB.prepare(sql).bind(...binds).all();
    const items = (results || []).map(rowToItem);
    const site = 'https://eeg.studio';
    const updated = items.length ? new Date(items[0].updated_at + 'Z').toISOString() : new Date().toISOString();

    const body = atom
      ? `<?xml version="1.0" encoding="utf-8"?>
<feed xmlns="http://www.w3.org/2005/Atom">
  <title>Signal Studio marketplace</title>
  <link href="${site}/extensions/"/>
  <link rel="self" href="${site}/api/feed.atom"/>
  <id>${site}/</id>
  <updated>${updated}</updated>
${items.map(it => `  <entry>
    <title>${escapeXml(it.name)} ${escapeXml(it.version)}</title>
    <link href="${site}/extensions/item/?id=${escapeXml(it.id)}"/>
    <id>${site}/extensions/item/?id=${escapeXml(it.id)}</id>
    <updated>${new Date((it.updated_at || '') + 'Z').toISOString()}</updated>
    <author><name>${escapeXml(it.display_name || it.author_name)}</name></author>
    <category term="${escapeXml(it.kind)}"/>
    <summary>${escapeXml(it.summary || '')}</summary>
  </entry>`).join('\n')}
</feed>`
      : `<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0"><channel>
  <title>Signal Studio marketplace</title>
  <link>${site}/extensions/</link>
  <description>New cards, workflows, extensions and models</description>
  <language>en</language>
${items.map(it => `  <item>
    <title>${escapeXml(it.name)} ${escapeXml(it.version)}</title>
    <link>${site}/extensions/item/?id=${escapeXml(it.id)}</link>
    <guid isPermaLink="false">${escapeXml(it.id)}</guid>
    <pubDate>${new Date((it.submitted_at || it.updated_at || '') + 'Z').toUTCString()}</pubDate>
    <category>${escapeXml(it.kind)}</category>
    <description>${escapeXml(it.summary || '')}</description>
  </item>`).join('\n')}
</channel></rss>`;

    return new Response(body, {
      headers: { 'content-type': (atom ? 'application/atom+xml' : 'application/rss+xml') + '; charset=utf-8',
                 'cache-control': 'public, max-age=900' },
    });
  }

  /* ---- /api/tokens -------------------------------------- */
  if (seg(0) === 'tokens') {
    const user = await verifyClerk(request, env);   // jamais via jeton
    if (!user) return bad('sign in required', 401);

    if (method === 'GET') {
      const { results } = await env.DB.prepare(
        `SELECT id, name, prefix, scopes, created_at, last_used, last_ip, expires_at, revoked
         FROM api_tokens WHERE user_id = ?1 ORDER BY created_at DESC`
      ).bind(user.id).all();
      return json({ ok: true, items: (results || []).map(t => ({
        ...t, scopes: safeJson(t.scopes, []) })) });
    }

    if (method === 'POST') {
      const b = await request.json().catch(() => ({}));
      if (!b.name) return bad('a name is required');

      const token = randomToken();
      const hash = await sha256Hex(token);
      const id = uuid();
      const scopes = Array.isArray(b.scopes) && b.scopes.length
        ? b.scopes.filter(x => ['publish', 'read', 'manage'].includes(x))
        : ['publish'];

      let expires = null;
      const days = parseInt(b.expires_days, 10);
      if (days > 0) {
        expires = new Date(Date.now() + days * 86400000).toISOString();
      }

      await env.DB.prepare(
        `INSERT INTO api_tokens (id, user_id, name, prefix, hash, scopes, expires_at)
         VALUES (?1,?2,?3,?4,?5,?6,?7)`
      ).bind(id, user.id, String(b.name).slice(0, 80),
             token.slice(0, 11), hash, JSON.stringify(scopes), expires).run();

      await logAccount(env, user.id, 'token.create', String(b.name));

      // The only time the token is ever returned.
      return json({ ok: true, token, id, prefix: token.slice(0, 11), scopes, expires_at: expires }, 201);
    }

    if (seg(1) && method === 'DELETE') {
      const row = await env.DB.prepare(`SELECT user_id, name FROM api_tokens WHERE id = ?1`)
                              .bind(seg(1)).first();
      if (!row) return bad('not found', 404);
      if (row.user_id !== user.id) return bad('not yours', 403);
      await env.DB.prepare(`UPDATE api_tokens SET revoked = 1 WHERE id = ?1`).bind(seg(1)).run();
      await logAccount(env, user.id, 'token.revoke', row.name);
      return json({ ok: true });
    }
    return bad('method not allowed', 405);
  }

  /* ---- /api/orgs ---------------------------------------- */
  if (seg(0) === 'orgs') {
    if (!seg(1) && method === 'GET') {
      const user = await verifyClerk(request, env);
      if (!user) return json({ ok: true, items: [] });
      const { results } = await env.DB.prepare(
        `SELECT o.*, m.role FROM org_members m JOIN orgs o ON o.id = m.org_id
         WHERE m.user_id = ?1 ORDER BY o.name`
      ).bind(user.id).all();
      return json({ ok: true, items: results || [] });
    }

    if (!seg(1) && method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const b = await request.json().catch(() => ({}));
      if (!b.name) return bad('a name is required');
      const slug = slugify(b.slug || b.name).slice(0, 40);
      if (!slug) return bad('that name gives an empty identifier');

      const taken = await env.DB.prepare(`SELECT 1 AS v FROM orgs WHERE slug = ?1`).bind(slug).first();
      if (taken) return bad('that identifier is taken', 409);

      const id = uuid();
      await env.DB.batch([
        env.DB.prepare(
          `INSERT INTO orgs (id, slug, name, bio, website, ror, created_by, avatar)
           VALUES (?1,?2,?3,?4,?5,?6,?7,?8)`
        ).bind(id, slug, String(b.name).slice(0, 120), String(b.bio || '').slice(0, 2000),
               String(b.website || ''), String(b.ror || ''), user.id, String(b.avatar || '').slice(0, 500)),
        env.DB.prepare(
          `INSERT INTO org_members (org_id, user_id, role, name) VALUES (?1,?2,'owner',?3)`
        ).bind(id, user.id, user.name),
      ]);
      await logAccount(env, user.id, 'org.create', slug);
      const row = await env.DB.prepare(`SELECT * FROM orgs WHERE id = ?1`).bind(id).first();
      return json({ ok: true, org: row }, 201);
    }

    /* modifier : nom, description, site, ROR, logo. L'identifiant ne
       change pas, pour que les liens et les entrees publiees suivent. */
    if (seg(1) && !seg(2) && method === 'PATCH') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const org = await env.DB.prepare(`SELECT * FROM orgs WHERE slug = ?1`).bind(seg(1)).first();
      if (!org) return bad('not found', 404);
      const me = await env.DB.prepare(
        `SELECT role FROM org_members WHERE org_id = ?1 AND user_id = ?2`
      ).bind(org.id, user.id).first();
      if (!isAdmin(user, env) && (!me || (me.role !== 'owner' && me.role !== 'admin'))) {
        return bad('only owners and admins can edit the organisation', 403);
      }
      const b = await request.json().catch(() => ({}));
      if (b.name !== undefined && !String(b.name).trim()) return bad('a name is required');
      const opt = (v, n) => (v === undefined || v === null ? null : String(v).slice(0, n));
      await env.DB.prepare(
        `UPDATE orgs SET name = COALESCE(?2, name), bio = COALESCE(?3, bio),
           website = COALESCE(?4, website), ror = COALESCE(?5, ror), avatar = COALESCE(?6, avatar)
         WHERE id = ?1`
      ).bind(org.id, opt(b.name, 120), opt(b.bio, 2000), opt(b.website, 500),
             opt(b.ror, 200), opt(b.avatar, 500)).run();
      await logAccount(env, user.id, 'org.edit', seg(1));
      const row = await env.DB.prepare(`SELECT * FROM orgs WHERE id = ?1`).bind(org.id).first();
      return json({ ok: true, org: row });
    }

    if (seg(1) && !seg(2) && method === 'GET') {
      const org = await env.DB.prepare(`SELECT * FROM orgs WHERE slug = ?1`).bind(seg(1)).first();
      if (!org) return bad('not found', 404);
      const { results: members } = await env.DB.prepare(
        `SELECT user_id, role, name, added_at FROM org_members WHERE org_id = ?1 ORDER BY role, name`
      ).bind(org.id).all();
      const { results: items } = await env.DB.prepare(
        `SELECT * FROM catalog WHERE org_slug = ?1 AND approved = 1 AND visibility = 'public'
         ORDER BY downloads DESC LIMIT 100`
      ).bind(seg(1)).all();
      return json({ ok: true, org, members: members || [], items: (items || []).map(rowToItem) });
    }

    /* membres */
    if (seg(1) && seg(2) === 'members') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const org = await env.DB.prepare(`SELECT * FROM orgs WHERE slug = ?1`).bind(seg(1)).first();
      if (!org) return bad('not found', 404);
      const me = await env.DB.prepare(
        `SELECT role FROM org_members WHERE org_id = ?1 AND user_id = ?2`
      ).bind(org.id, user.id).first();
      if (!me || (me.role !== 'owner' && me.role !== 'admin')) {
        return bad('only owners and admins can change members', 403);
      }

      if (method === 'POST') {
        const b = await request.json().catch(() => ({}));
        if (!b.email) return bad('an email is required');
        await env.DB.prepare(
          `INSERT INTO org_invites (id, org_id, email, role, invited_by) VALUES (?1,?2,?3,?4,?5)`
        ).bind(uuid(), org.id, String(b.email).toLowerCase().slice(0, 200),
               ['member', 'admin'].includes(b.role) ? b.role : 'member', user.id).run();
        await logAccount(env, user.id, 'org.invite', seg(1) + ' ' + b.email);
        return json({ ok: true }, 201);
      }

      if (method === 'DELETE') {
        const target = url.searchParams.get('user_id');
        if (!target) return bad('user_id is required');
        if (target === org.created_by) return bad('the owner cannot be removed', 409);
        await env.DB.prepare(`DELETE FROM org_members WHERE org_id = ?1 AND user_id = ?2`)
                    .bind(org.id, target).run();
        await logAccount(env, user.id, 'org.remove', seg(1) + ' ' + target);
        return json({ ok: true });
      }
    }

    /* accepter une invitation en attente */
    if (seg(1) === 'accept' && method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const b = await request.json().catch(() => ({}));
      const email = String(b.email || '').toLowerCase();
      if (!email) return bad('an email is required');
      const inv = await env.DB.prepare(
        `SELECT * FROM org_invites WHERE email = ?1 AND accepted = 0 ORDER BY created_at DESC LIMIT 1`
      ).bind(email).first();
      if (!inv) return bad('no pending invitation for that address', 404);
      await env.DB.batch([
        env.DB.prepare(`INSERT OR IGNORE INTO org_members (org_id, user_id, role, name)
                        VALUES (?1,?2,?3,?4)`).bind(inv.org_id, user.id, inv.role, user.name),
        env.DB.prepare(`UPDATE org_invites SET accepted = 1 WHERE id = ?1`).bind(inv.id),
      ]);
      await logAccount(env, user.id, 'org.join', inv.org_id);
      return json({ ok: true });
    }
  }

  /* ---- /api/account/export ------------------------------
     Everything we hold about one person, in one JSON file.
     Article 20 of the GDPR calls this portability; it is also
     simply what someone is owed on asking. */
  if (seg(0) === 'account' && seg(1) === 'export' && method === 'GET') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);

    const q = async (sql, ...binds) => {
      const { results } = await env.DB.prepare(sql).bind(...binds).all();
      return results || [];
    };

    const data = {
      exported_at: new Date().toISOString(),
      account: { id: user.id, name: user.name },
      publisher_profile: await env.DB.prepare(`SELECT * FROM publishers WHERE id = ?1`)
                                     .bind(user.id).first(),
      published_items: await q(`SELECT * FROM catalog WHERE author_id = ?1`, user.id),
      forum_posts: await q(`SELECT * FROM posts WHERE author_id = ?1`, user.id),
      forum_replies: await q(`SELECT * FROM replies WHERE author_id = ?1`, user.id),
      votes: await q(`SELECT * FROM votes WHERE author_id = ?1`, user.id),
      reviews: await q(`SELECT * FROM reviews WHERE author_id = ?1`, user.id),
      installs: await q(`SELECT * FROM installs WHERE user_id = ?1`, user.id),
      notifications: await q(`SELECT * FROM notifications WHERE user_id = ?1`, user.id),
      organisations: await q(`SELECT o.slug, o.name, m.role, m.added_at FROM org_members m
                              JOIN orgs o ON o.id = m.org_id WHERE m.user_id = ?1`, user.id),
      api_tokens: await q(`SELECT id, name, prefix, scopes, created_at, last_used, revoked
                           FROM api_tokens WHERE user_id = ?1`, user.id),
      account_events: await q(`SELECT * FROM account_events WHERE user_id = ?1`, user.id),
      note: 'Token values are not included: only their SHA-256 is stored, by design.',
    };

    await logAccount(env, user.id, 'account.export', '');
    return new Response(JSON.stringify(data, null, 2), {
      headers: {
        'content-type': 'application/json; charset=utf-8',
        'content-disposition': 'attachment; filename="signal-studio-data.json"',
      },
    });
  }

  /* ---- /api/account (DELETE) ---------------------------- */
  if (seg(0) === 'account' && !seg(1) && method === 'DELETE') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const b = await request.json().catch(() => ({}));
    if (b.confirm !== 'DELETE') return bad('type DELETE to confirm', 400);

    const keepPublished = b.keep_published === true;

    const ops = [
      env.DB.prepare(`DELETE FROM votes WHERE author_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM reviews WHERE author_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM installs WHERE user_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM notifications WHERE user_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM api_tokens WHERE user_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM org_members WHERE user_id = ?1`).bind(user.id),
      env.DB.prepare(`DELETE FROM publishers WHERE id = ?1`).bind(user.id),
      // Posts and replies are kept but detached: deleting them would
      // gut conversations other people took part in.
      env.DB.prepare(`UPDATE posts SET author_id = 'deleted', author_name = '[deleted]',
                      author_img = NULL WHERE author_id = ?1`).bind(user.id),
      env.DB.prepare(`UPDATE replies SET author_id = 'deleted', author_name = '[deleted]',
                      author_img = NULL WHERE author_id = ?1`).bind(user.id),
    ];

    if (keepPublished) {
      ops.push(env.DB.prepare(
        `UPDATE catalog SET author_id = 'deleted', author_name = '[deleted]',
         display_name = '[deleted]' WHERE author_id = ?1`).bind(user.id));
    } else {
      ops.push(env.DB.prepare(`DELETE FROM catalog WHERE author_id = ?1`).bind(user.id));
    }

    await env.DB.batch(ops);
    return json({ ok: true, kept_published: keepPublished });
  }

  /* ---- /api/account/events ------------------------------ */
  if (seg(0) === 'account' && seg(1) === 'events' && method === 'GET') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const { results } = await env.DB.prepare(
      `SELECT * FROM account_events WHERE user_id = ?1 ORDER BY at DESC LIMIT 100`
    ).bind(user.id).all();
    return json({ ok: true, items: results || [] });
  }

  /* ---- /api/forum/posts/:id/accept ----------------------
     L'auteur du fil, ou un moderateur, marque une reponse comme
     celle qui a resolu la question. */
  if (seg(0) === 'forum' && seg(1) === 'posts' && seg(2) && seg(3) === 'accept' && method === 'POST') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const post = await env.DB.prepare(`SELECT * FROM posts WHERE id = ?1`).bind(seg(2)).first();
    if (!post) return bad('not found', 404);
    if (post.author_id !== user.id && !isAdmin(user, env)) {
      return bad('only the thread author can accept an answer', 403);
    }
    const b = await request.json().catch(() => ({}));
    const replyId = String(b.reply_id || '');

    const ops = [
      env.DB.prepare(`UPDATE replies SET accepted = 0 WHERE post_id = ?1`).bind(seg(2)),
    ];
    if (replyId) {
      ops.push(env.DB.prepare(`UPDATE replies SET accepted = 1 WHERE id = ?1 AND post_id = ?2`)
                     .bind(replyId, seg(2)));
      ops.push(env.DB.prepare(
        `UPDATE posts SET resolved = 1, accepted_reply_id = ?2 WHERE id = ?1`).bind(seg(2), replyId));
    } else {
      ops.push(env.DB.prepare(
        `UPDATE posts SET resolved = 0, accepted_reply_id = '' WHERE id = ?1`).bind(seg(2)));
    }
    await env.DB.batch(ops);

    if (replyId) {
      const r = await env.DB.prepare(`SELECT author_id FROM replies WHERE id = ?1`).bind(replyId).first();
      if (r && r.author_id !== user.id) {
        await env.DB.prepare(
          `INSERT INTO notifications (id, user_id, actor_name, kind, post_id, body, link)
           VALUES (lower(hex(randomblob(16))), ?1, ?2, 'accepted', ?3, ?4, ?5)`
        ).bind(r.author_id, user.name, seg(2),
               'Your answer was accepted on "' + post.title + '"',
               '/community/thread/?id=' + seg(2)).run().catch(() => {});
      }
    }
    return json({ ok: true, resolved: !!replyId });
  }

  /* ---- /api/forum/replies/:id/vote ---------------------- */
  if (seg(0) === 'forum' && seg(1) === 'replies' && seg(2) && seg(3) === 'vote' && method === 'POST') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const guard = await guardWrite(request, env, user, 'vote');
    if (guard) return guard;

    const existing = await env.DB.prepare(
      `SELECT 1 AS v FROM reply_votes WHERE reply_id = ?1 AND author_id = ?2`
    ).bind(seg(2), user.id).first();

    if (existing) {
      await env.DB.batch([
        env.DB.prepare(`DELETE FROM reply_votes WHERE reply_id = ?1 AND author_id = ?2`)
              .bind(seg(2), user.id),
        env.DB.prepare(`UPDATE replies SET vote_count = MAX(0, vote_count - 1) WHERE id = ?1`)
              .bind(seg(2)),
      ]);
      return json({ ok: true, voted: false });
    }
    await env.DB.batch([
      env.DB.prepare(`INSERT INTO reply_votes (reply_id, author_id) VALUES (?1,?2)`)
            .bind(seg(2), user.id),
      env.DB.prepare(`UPDATE replies SET vote_count = vote_count + 1 WHERE id = ?1`).bind(seg(2)),
    ]);
    return json({ ok: true, voted: true });
  }

  /* ---- /api/forum/moderate/:action/:id ------------------
     Epingler, verrouiller, masquer, fusionner, bannir. Toute
     action passe par le journal d'audit. */
  if (seg(0) === 'forum' && seg(1) === 'moderate' && seg(2) && seg(3)) {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('moderators only', 403);
    if (method !== 'POST') return bad('method not allowed', 405);

    const action = seg(2), id = seg(3);
    const b = await request.json().catch(() => ({}));

    const SIMPLE = {
      pin:    `UPDATE posts SET pinned = 1 WHERE id = ?1`,
      unpin:  `UPDATE posts SET pinned = 0 WHERE id = ?1`,
      lock:   `UPDATE posts SET locked = 1 WHERE id = ?1`,
      unlock: `UPDATE posts SET locked = 0 WHERE id = ?1`,
      hide:   `UPDATE posts SET hidden = 1 WHERE id = ?1`,
      unhide: `UPDATE posts SET hidden = 0 WHERE id = ?1`,
    };

    if (SIMPLE[action]) {
      await env.DB.prepare(SIMPLE[action]).bind(id).run();
    } else if (action === 'hide-reply') {
      await env.DB.prepare(`UPDATE replies SET hidden = 1 WHERE id = ?1`).bind(id).run();
    } else if (action === 'category') {
      await env.DB.prepare(`UPDATE posts SET category = ?2 WHERE id = ?1`)
            .bind(id, String(b.category || 'general')).run();
    } else if (action === 'merge') {
      // Les reponses migrent vers le fil cible, l'original devient une
      // redirection plutot que de disparaitre.
      const target = String(b.into || '');
      if (!target) return bad('a target thread is required');
      if (target === id) return bad('a thread cannot be merged into itself');
      const dst = await env.DB.prepare(`SELECT id FROM posts WHERE id = ?1`).bind(target).first();
      if (!dst) return bad('no such target thread', 404);
      await env.DB.batch([
        env.DB.prepare(`UPDATE replies SET post_id = ?2, parent_id = '', depth = 0 WHERE post_id = ?1`)
              .bind(id, target),
        env.DB.prepare(`UPDATE posts SET merged_into = ?2, hidden = 0 WHERE id = ?1`).bind(id, target),
        env.DB.prepare(
          `UPDATE posts SET reply_count = (SELECT COUNT(*) FROM replies WHERE post_id = ?1)
           WHERE id = ?1`).bind(target),
      ]);
    } else if (action === 'ban') {
      const days = parseInt(b.days, 10);
      const until = days > 0 ? new Date(Date.now() + days * 86400000).toISOString() : null;
      await env.DB.prepare(
        `INSERT INTO bans (user_id, reason, by_user, until, shadow) VALUES (?1,?2,?3,?4,?5)
         ON CONFLICT(user_id) DO UPDATE SET reason = excluded.reason, until = excluded.until,
                                            shadow = excluded.shadow, at = datetime('now')`
      ).bind(id, String(b.reason || ''), user.id, until, b.shadow ? 1 : 0).run();
    } else if (action === 'unban') {
      await env.DB.prepare(`DELETE FROM bans WHERE user_id = ?1`).bind(id).run();
    } else {
      return bad('unknown action: ' + action, 400);
    }

    await env.DB.prepare(
      `INSERT INTO moderation_log (actor_id, action, target, note) VALUES (?1,?2,?3,?4)`
    ).bind(user.id, 'forum:' + action, id, String(b.reason || b.into || b.category || '')).run();

    return json({ ok: true });
  }

  /* ---- /api/forum/bans ---------------------------------- */
  if (seg(0) === 'forum' && seg(1) === 'bans' && method === 'GET') {
    const user = await verifyClerk(request, env);
    if (!isAdmin(user, env)) return bad('moderators only', 403);
    const { results } = await env.DB.prepare(`SELECT * FROM bans ORDER BY at DESC LIMIT 200`).all();
    return json({ ok: true, items: results || [] });
  }

  /* ---- /api/notify/prefs -------------------------------- */
  if (seg(0) === 'notify' && seg(1) === 'prefs') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);

    if (method === 'GET') {
      const row = await env.DB.prepare(`SELECT * FROM notify_prefs WHERE user_id = ?1`)
                              .bind(user.id).first();
      return json({ ok: true, prefs: row || {
        user_id: user.id, digest: 'weekly', on_reply: 1, on_mention: 1, on_review: 1, email: '' } });
    }
    if (method === 'POST') {
      const b = await request.json().catch(() => ({}));
      const digest = ['off', 'daily', 'weekly'].includes(b.digest) ? b.digest : 'weekly';
      await env.DB.prepare(
        `INSERT INTO notify_prefs (user_id, email, digest, on_reply, on_mention, on_review,
                                   unsub_token, updated_at)
         VALUES (?1,?2,?3,?4,?5,?6,?7,datetime('now'))
         ON CONFLICT(user_id) DO UPDATE SET email = excluded.email, digest = excluded.digest,
           on_reply = excluded.on_reply, on_mention = excluded.on_mention,
           on_review = excluded.on_review, updated_at = datetime('now')`
      ).bind(user.id, String(b.email || '').slice(0, 200), digest,
             b.on_reply === false ? 0 : 1, b.on_mention === false ? 0 : 1,
             b.on_review === false ? 0 : 1, randomToken().slice(3, 27)).run();
      return json({ ok: true });
    }
  }

  /* ---- /api/notify/unsubscribe -------------------------
     Un lien de desabonnement doit marcher sans connexion, sinon
     ce n'est pas un lien de desabonnement. */
  if (seg(0) === 'notify' && seg(1) === 'unsubscribe') {
    const token = url.searchParams.get('t');
    if (!token) return bad('missing token');
    const row = await env.DB.prepare(`SELECT user_id FROM notify_prefs WHERE unsub_token = ?1`)
                            .bind(token).first();
    if (!row) return bad('unknown or already used link', 404);
    await env.DB.prepare(
      `UPDATE notify_prefs SET digest = 'off', on_reply = 0, on_mention = 0, on_review = 0,
                               updated_at = datetime('now') WHERE unsub_token = ?1`
    ).bind(token).run();
    return new Response(
      '<!doctype html><meta charset="utf-8"><title>Unsubscribed</title>' +
      '<body style="font-family:system-ui;max-width:40em;margin:80px auto;padding:0 20px">' +
      '<h1>Unsubscribed</h1><p>You will not receive digests or notification emails. ' +
      'You can turn them back on in your account at any time.</p>' +
      '<p><a href="https://eeg.studio/account/#privacy">Back to your account</a></p></body>',
      { headers: { 'content-type': 'text/html; charset=utf-8' } });
  }

  /* ---- /api/mentions ------------------------------------ */
  if (seg(0) === 'mentions' && method === 'GET') {
    const user = await verifyClerk(request, env);
    if (!user) return bad('sign in required', 401);
    const { results } = await env.DB.prepare(
      `SELECT * FROM mentions WHERE to_user = ?1 ORDER BY at DESC LIMIT 60`
    ).bind(user.id).all();
    return json({ ok: true, items: results || [] });
  }

  /* ---- /api/status --------------------------------------
     Ce qui repond et ce qui ne repond pas, mesure a l'appel
     plutot que declare. Une page d'etat qui dit "operationnel"
     sans avoir rien teste est pire que pas de page d'etat. */
  if (seg(0) === 'status') {
    const checks = [];
    const t0 = Date.now();

    // Base de donnees
    try {
      const a = Date.now();
      const row = await env.DB.prepare(`SELECT COUNT(*) AS n FROM catalog`).first();
      checks.push({ id: 'database', label: 'Database', status: 'up',
                    ms: Date.now() - a, detail: (row ? row.n : 0) + ' catalogue entries' });
    } catch (e) {
      checks.push({ id: 'database', label: 'Database', status: 'down',
                    ms: null, detail: 'not answering' });
    }

    // Stockage des fichiers
    try {
      const a = Date.now();
      if (env.FILES) { await env.FILES.head('__healthcheck__'); }
      checks.push({ id: 'storage', label: 'File storage', status: env.FILES ? 'up' : 'down',
                    ms: Date.now() - a, detail: env.FILES ? 'reachable' : 'binding missing' });
    } catch (e) {
      // head() sur une cle absente n'est pas une panne : R2 a repondu.
      checks.push({ id: 'storage', label: 'File storage', status: 'up',
                    ms: null, detail: 'reachable' });
    }

    // Flux des versions
    try {
      const a = Date.now();
      const rel = await latestRelease(env, context, 'stable');
      checks.push({ id: 'releases', label: 'Release feed',
                    status: rel ? 'up' : 'degraded', ms: Date.now() - a,
                    detail: rel ? 'serving ' + rel.version : 'no release published' });
    } catch (e) {
      checks.push({ id: 'releases', label: 'Release feed', status: 'degraded',
                    ms: null, detail: 'GitHub unreachable, serving cache' });
    }

    // Forum
    try {
      const a = Date.now();
      await env.DB.prepare(`SELECT 1 FROM posts LIMIT 1`).first();
      checks.push({ id: 'forum', label: 'Forum', status: 'up', ms: Date.now() - a, detail: 'answering' });
    } catch (e) {
      checks.push({ id: 'forum', label: 'Forum', status: 'down', ms: null, detail: 'not answering' });
    }

    const down = checks.filter(c => c.status === 'down').length;
    const degraded = checks.filter(c => c.status === 'degraded').length;
    const overall = down ? 'down' : degraded ? 'degraded' : 'up';

    return json({
      ok: true, overall, checks,
      total_ms: Date.now() - t0,
      at: new Date().toISOString(),
      region: request.cf ? request.cf.colo : null,
    }, 200, { 'cache-control': 'no-store' });
  }

  /* ---- /api/incidents ------------------------------------ */
  if (seg(0) === 'incidents') {
    if (method === 'GET') {
      const { results } = await env.DB.prepare(
        `SELECT * FROM incidents ORDER BY started_at DESC LIMIT 50`
      ).all().catch(() => ({ results: [] }));
      return json({ ok: true, items: results || [] },
                   200, { 'cache-control': 'public, max-age=120' });
    }
    if (method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!isAdmin(user, env)) return bad('administrators only', 403);
      const b = await request.json().catch(() => ({}));
      if (!b.title) return bad('a title is required');
      await env.DB.prepare(
        `INSERT INTO incidents (id, title, severity, component, started_at, ended_at,
                                summary, cause, fix, state)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10)`
      ).bind(uuid(), String(b.title).slice(0, 200),
             ['minor', 'major', 'outage'].includes(b.severity) ? b.severity : 'minor',
             String(b.component || 'site'), b.started_at || new Date().toISOString(),
             b.ended_at || null, String(b.summary || ''), String(b.cause || ''),
             String(b.fix || ''), b.ended_at ? 'resolved' : 'open').run();
      return json({ ok: true }, 201);
    }
  }

  /* ---- /api/errors -------------------------------------
     Suivi des erreurs, client et worker.

     Rien d'identifiant n'est stocke : pas d'IP, pas de compte,
     pas d'agent utilisateur complet. Une erreur sert a etre
     corrigee, pas a savoir qui l'a rencontree. Les occurrences
     identiques sont comptees sur une empreinte plutot que
     dupliquees, sinon un bug sur la page d'accueil remplit la
     table en une heure. */
  if (seg(0) === 'errors') {
    if (method === 'POST') {
      const b = await request.json().catch(() => ({}));
      if (!b.message) return bad('message is required');

      // Limite par IP, sinon une page en boucle d'erreur devient
      // une attaque involontaire contre notre propre base.
      const ip = request.headers.get('cf-connecting-ip') || 'unknown';
      const rl = await rateLimit(env, 'err:' + ip, 30, 10);
      if (!rl.ok) return json({ ok: true, throttled: true });

      const msg = String(b.message).slice(0, 500);
      const page = String(b.page || '').split('?')[0].slice(0, 200);
      const fp = await sha256Hex([b.side || 'client', msg, page,
                                  String(b.line || ''), String(b.col || '')].join('|'));

      // Famille de navigateur seulement. La chaine complete
      // identifie une machine de facon surprenante.
      const ua = String(request.headers.get('user-agent') || '');
      const family = /Firefox/.test(ua) ? 'Firefox'
                   : /Edg\//.test(ua) ? 'Edge'
                   : /Chrome/.test(ua) ? 'Chrome'
                   : /Safari/.test(ua) ? 'Safari' : 'other';

      await env.DB.prepare(
        `INSERT INTO error_log (id, side, kind, message, stack, page, release,
                                ua_family, colo, fingerprint)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10)
         ON CONFLICT(fingerprint) DO UPDATE SET
           count = count + 1, at = datetime('now'), resolved = 0`
      ).bind(uuid(), String(b.side || 'client').slice(0, 20),
             String(b.kind || 'error').slice(0, 30), msg,
             String(b.stack || '').slice(0, 4000), page,
             String(b.release || '').slice(0, 40), family,
             request.cf ? String(request.cf.colo) : '', fp)
       .run().catch(() => {});

      return json({ ok: true }, 202);
    }

    if (method === 'GET') {
      const user = await verifyClerk(request, env);
      if (!isAdmin(user, env)) return bad('administrators only', 403);
      const state = url.searchParams.get('state') === 'resolved' ? 1 : 0;
      const sort = url.searchParams.get('sort') === 'count' ? 'count DESC' : 'at DESC';
      const { results } = await env.DB.prepare(
        `SELECT * FROM error_log WHERE resolved = ?1 ORDER BY ${sort} LIMIT 200`
      ).bind(state).all();
      const totals = await env.DB.prepare(
        `SELECT SUM(CASE WHEN resolved = 0 THEN 1 ELSE 0 END) AS open,
                SUM(CASE WHEN resolved = 0 THEN count ELSE 0 END) AS occurrences
         FROM error_log`).first();
      return json({ ok: true, items: results || [], totals: totals || {} });
    }

    if (seg(1) && method === 'PATCH') {
      const user = await verifyClerk(request, env);
      if (!isAdmin(user, env)) return bad('administrators only', 403);
      const b = await request.json().catch(() => ({}));
      await env.DB.prepare(`UPDATE error_log SET resolved = ?2 WHERE id = ?1`)
            .bind(seg(1), b.resolved ? 1 : 0).run();
      return json({ ok: true });
    }
    return bad('method not allowed', 405);
  }

  /* ---- /api/uptime -------------------------------------- */
  if (seg(0) === 'uptime') {
    if (method === 'POST') {
      // Ecrit par le controle externe, pas par le navigateur.
      const key = request.headers.get('x-monitor-key') || '';
      if (!env.MONITOR_KEY || key !== env.MONITOR_KEY) return bad('forbidden', 403);
      const b = await request.json().catch(() => ({}));
      await env.DB.prepare(
        `INSERT INTO uptime_log (id, overall, ms, detail) VALUES (?1,?2,?3,?4)`
      ).bind(uuid(), String(b.overall || 'unknown'),
             parseInt(b.ms, 10) || 0, JSON.stringify(b.detail || {})).run();
      return json({ ok: true }, 201);
    }
    if (method === 'GET') {
      const days = Math.min(parseInt(url.searchParams.get('days') || '30', 10) || 30, 90);
      const { results } = await env.DB.prepare(
        `SELECT date(at) AS day,
                COUNT(*) AS checks,
                SUM(CASE WHEN overall = 'up' THEN 1 ELSE 0 END) AS up,
                ROUND(AVG(ms)) AS avg_ms
         FROM uptime_log WHERE at >= datetime('now', ?1)
         GROUP BY date(at) ORDER BY day DESC`
      ).bind('-' + days + ' days').all();
      return json({ ok: true, days: results || [] },
                   200, { 'cache-control': 'public, max-age=300' });
    }
  }

  /* ---- /api/search --------------------------------------
     Recherche unifiee : catalogue, forum, documentation.

     La doc est indexee cote client (assets/search-index.json,
     statique et deja charge par les pages de doc), donc elle
     n'est pas requetee ici : la palette fusionne les deux
     sources. Ce qui suit couvre ce qui vit en base. */
  if (seg(0) === 'search' && method === 'GET') {
    const q = (url.searchParams.get('q') || '').trim();
    if (q.length < 2) return json({ ok: true, groups: [] });

    const term = q.replace(/["']/g, ' ') + '*';
    const limit = Math.min(parseInt(url.searchParams.get('limit') || '6', 10) || 6, 20);
    const groups = [];

    // --- catalogue ---
    try {
      const { results } = await env.DB.prepare(
        `SELECT c.id, c.name, c.kind, c.slug, c.summary, c.display_name,
                c.author_name, c.icon_path, c.downloads
         FROM catalog_fts f JOIN catalog c ON c.rowid = f.rowid
         WHERE catalog_fts MATCH ?1 AND c.approved = 1 AND c.visibility = 'public'
         ORDER BY c.downloads DESC LIMIT ?2`
      ).bind(term, limit).all();
      if ((results || []).length) {
        groups.push({
          id: 'catalog', label: 'Marketplace',
          items: results.map(r => ({
            title: r.name,
            subtitle: (r.kind || '') + ' / ' + (r.display_name || r.author_name || ''),
            snippet: r.summary || '',
            url: '/extensions/item/?id=' + r.id,
            meta: r.downloads ? r.downloads + ' installs' : '',
          })),
        });
      }
    } catch { /* FTS absent : on saute ce groupe plutot que d'echouer */ }

    // --- forum ---
    try {
      const { results } = await env.DB.prepare(
        `SELECT p.id, p.title, p.body, p.author_name, p.category, p.resolved, p.reply_count
         FROM posts_fts f JOIN posts p ON p.rowid = f.rowid
         WHERE posts_fts MATCH ?1 AND p.hidden = 0 AND p.merged_into = ''
         ORDER BY p.last_activity DESC LIMIT ?2`
      ).bind(term, limit).all();
      if ((results || []).length) {
        groups.push({
          id: 'forum', label: 'Forum',
          items: results.map(r => ({
            title: r.title,
            subtitle: (r.category || 'general') + ' / ' + (r.author_name || ''),
            snippet: String(r.body || '').replace(/\s+/g, ' ').slice(0, 160),
            url: '/community/thread/?id=' + r.id,
            meta: (r.resolved ? 'resolved / ' : '') +
                  (r.reply_count || 0) + ' replies',
          })),
        });
      }
    } catch { /* idem */ }

    return json({ ok: true, q, groups },
                 200, { 'cache-control': 'public, max-age=30' });
  }

  /* ---- /api/me ------------------------------------------ */
  if (seg(0) === 'me') {
    const user = await verifyClerk(request, env);
    if (!user) return json({ ok: true, user: null });
    return json({ ok: true, user: { ...user, admin: isAdmin(user, env) } });
  }

  return bad('no such endpoint: /' + parts.join('/'), 404);
}
