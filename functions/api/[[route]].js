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
    channel: rel.prerelease ? 'beta' : 'stable',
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
          rel = channel === 'beta'
            ? (live.find(x => x.prerelease) || live[0])
            : live[0];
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
    const row = await env.DB.prepare(
      `SELECT payload FROM releases WHERE channel = ?1 ORDER BY published_at DESC LIMIT 1`
    ).bind(channel).first();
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

/* ---------- catalog ---------------------------------------- */

const KINDS = new Set(['extension', 'card', 'workflow', 'model', 'skin']);

const MK_FIELDS = [
  'icon_path','display_name','publisher','unique_id','readme','changelog',
  'repo_url','homepage','issues_url','license','min_app','submitted_at',
  'approved','review_note','rating_sum','rating_count',
  'visibility','deprecated','deprecated_note','superseded_by','max_app',
  'signature','scan_status','report_count',
];

function rowToItem(r) {
  const extra = {};
  for (const f of MK_FIELDS) if (r[f] !== undefined) extra[f] = r[f];
  for (const f of ['screenshots','categories','platforms','dependencies']) {
    if (r[f] !== undefined) extra[f] = safeJson(r[f], []);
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
  notifications: { cols: ['id','created_at','user_id','actor_name','kind','post_id','reply_id','body','read'],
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

export async function onRequest(context) {
  const { request, env, params } = context;
  const parts = (params.route || []).filter(Boolean);
  const url = new URL(request.url);
  const method = request.method.toUpperCase();
  const seg = (i) => parts[i] || '';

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

      const status = url.searchParams.get('status');
      let user = await verifyClerk(request, env);
      if (mine && !user) return bad('sign in required', 401);
      const admin = isAdmin(user, env);
      const seeAll = admin || (mine && !!user);

      let sql, binds = [];
      const where = [];

      if (q) {
        sql = `SELECT c.* FROM catalog_fts f JOIN catalog c ON c.rowid = f.rowid WHERE catalog_fts MATCH ?1`;
        binds.push(q.replace(/["']/g, ' ') + '*');
      } else {
        sql = `SELECT c.* FROM catalog c WHERE 1=1`;
      }

      where.push('c.published = 1');
      if (!seeAll) {
        // Le public ne voit que l'approuve ET le public. Un auteur voit
        // ses brouillons ; une entree "unlisted" reste accessible par son
        // adresse directe mais ne sort jamais d'une liste.
        where.push("c.approved = 1");
        where.push("c.visibility = 'public'");
      }
      if (kind)     { binds.push(kind);            where.push(`c.kind = ?${binds.length}`); }
      if (mine)     { binds.push(user.id);         where.push(`c.author_id = ?${binds.length}`); }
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

                   200, { 'cache-control': 'public, max-age=20' });
    }

    if (method === 'POST') {
      const user = await verifyClerk(request, env);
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
              min_app, max_app, platforms, dependencies, visibility, scan_status, approved)
           VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,
                   ?15,?16,?17,?18,?19,?20,?21,?22,?23,?24,?25,?26,?27,?28,?29,?30,?31,0)`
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
          String(b.scan_status || 'pending')
        ).run();
      } catch (e) {
        if (String(e.message || '').includes('UNIQUE')) {
          return bad('that version already exists', 409);
        }
        throw e;
      }

      const row = await env.DB.prepare(`SELECT * FROM catalog WHERE id = ?1`).bind(id).first();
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
        b.max_app ?? null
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
      const user = await verifyClerk(request, env);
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
    const channel = url.searchParams.get('channel') === 'beta' ? 'beta' : 'stable';
    const m = await latestRelease(env, context, channel);
    if (!m) return json({ ok: false, error: 'no release published yet' }, 404);
    return json(m, 200, { 'cache-control': 'public, max-age=300' });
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
      const sort = url.searchParams.get('sort') === 'top' ? 'vote_count DESC' : 'created_at DESC';
      const limit = Math.min(parseInt(url.searchParams.get('limit') || '50', 10) || 50, 100);
      const { results } = await env.DB.prepare(
        `SELECT * FROM posts WHERE hidden = 0 ORDER BY ${sort} LIMIT ?1`
      ).bind(limit).all();
      return json({ ok: true, items: results || [] }, 200, { 'cache-control': 'public, max-age=15' });
    }
    if (method === 'POST') {
      const user = await verifyClerk(request, env);
      if (!user) return bad('sign in required', 401);
      const b = await request.json().catch(() => ({}));
      if (!b.title) return bad('a title is required');
      const id = uuid();
      await env.DB.prepare(
        `INSERT INTO posts (id, author_id, author_name, author_img, title, body, kind, pipeline)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8)`
      ).bind(id, user.id, user.name, user.img,
             String(b.title).slice(0, 200), String(b.body || '').slice(0, 20000),
             b.kind === 'pipeline' ? 'pipeline' : 'message',
             b.pipeline ? String(b.pipeline).slice(0, 20000) : null).run();
      const row = await env.DB.prepare(`SELECT * FROM posts WHERE id = ?1`).bind(id).first();
      return json({ ok: true, item: row }, 201);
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
        const b = await request.json().catch(() => ({}));
        if (!b.body) return bad('an empty reply cannot be posted');
        const id = uuid();
        await env.DB.prepare(
          `INSERT INTO replies (id, post_id, author_id, author_name, author_img, body)
           VALUES (?1,?2,?3,?4,?5,?6)`
        ).bind(id, postId, user.id, user.name, user.img, String(b.body).slice(0, 20000)).run();
        const row = await env.DB.prepare(`SELECT * FROM replies WHERE id = ?1`).bind(id).first();
        return json({ ok: true, item: row }, 201);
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
      if (!rating) return bad('une note de 1 a 5 est requise');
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
      await env.DB.prepare(
        `INSERT INTO publishers (id, slug, display_name, bio, affiliation, website, orcid, avatar)
         VALUES (?1,?2,?3,?4,?5,?6,?7,?8)
         ON CONFLICT(id) DO UPDATE SET
           display_name = excluded.display_name, bio = excluded.bio,
           affiliation = excluded.affiliation, website = excluded.website,
           orcid = excluded.orcid, avatar = excluded.avatar`
      ).bind(user.id, slug, String(b.display_name || user.name || '').slice(0, 120),
             String(b.bio || '').slice(0, 2000), String(b.affiliation || '').slice(0, 200),
             String(b.website || '').slice(0, 300), String(b.orcid || '').slice(0, 40),
             user.img || '').run();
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

  /* ---- /api/me ------------------------------------------ */
  if (seg(0) === 'me') {
    const user = await verifyClerk(request, env);
    if (!user) return json({ ok: true, user: null });
    return json({ ok: true, user: { ...user, admin: isAdmin(user, env) } });
  }

  return bad('no such endpoint: /' + parts.join('/'), 404);
}
