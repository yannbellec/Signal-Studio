/* Signal Studio — Cards catalog client (site)
   Upload/download cards against the shared Supabase DB + Storage.
   Requires: Clerk (for author identity) already loaded via auth.js.       */
(function () {
  'use strict';

  // ── Config ────────────────────────────────────────────────
  var SUPABASE_URL = 'https://rzhvbfkppvzynfescydf.supabase.co';
  var SUPABASE_ANON = 'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InJ6aHZiZmtwcHZ6eW5mZXNjeWRmIiwicm9sZSI6ImFub24iLCJpYXQiOjE3ODAzNTY1OTAsImV4cCI6MjA5NTkzMjU5MH0.70GkR3fsJrR2huEK6VPkKsARP15FXyPUEaGLpYbsDZU';   // safe to expose; RLS protects data
  var BUCKET = 'cards';

  var REST = SUPABASE_URL + '/rest/v1';
  var STORAGE = SUPABASE_URL + '/storage/v1/object';
  var HEADERS = {
    apikey: SUPABASE_ANON,
    Authorization: 'Bearer ' + SUPABASE_ANON,
  };

  // ── Helpers ───────────────────────────────────────────────
  async function sha256Hex(bytes) {
    var buf = await crypto.subtle.digest('SHA-256', bytes);
    return Array.from(new Uint8Array(buf))
      .map(function (b) { return b.toString(16).padStart(2, '0'); })
      .join('');
  }

  function currentUser() {
    var u = window.Clerk && window.Clerk.user;
    if (!u) return null;
    return {
      id: u.id,
      name: u.fullName || u.username || 'Anonymous',
    };
  }

  // ── List catalog (site + app read the SAME endpoint) ──────
  // kind optional: 'card' | 'workflow' | 'extension'
  async function listCards(kind) {
    var q = REST + '/cards?select=*&order=updated_at.desc';
    if (kind) q += '&kind=eq.' + encodeURIComponent(kind);
    var res = await fetch(q, { headers: HEADERS });
    if (!res.ok) throw new Error('list failed: ' + res.status);
    return res.json();
  }

  // ── Upload a card ─────────────────────────────────────────
  // file: File (JSON or .py). meta: {slug, version, name, description, kind, min_app_ver}
  async function uploadCard(file, meta) {
    var user = currentUser();
    if (!user) throw new Error('Sign in to upload.');

    var bytes = await file.arrayBuffer();
    var hash = await sha256Hex(bytes);
    var kind = meta.kind || 'card';
    var path = kind + '/' + meta.slug + '/' + meta.version + '/' + file.name;

    // 1) upload the file to Storage (upsert so re-upload of same version works)
    var up = await fetch(STORAGE + '/' + BUCKET + '/' + path, {
      method: 'POST',
      headers: Object.assign({}, HEADERS, {
        'Content-Type': file.type || 'application/octet-stream',
        'x-upsert': 'true',
      }),
      body: bytes,
    });
    if (!up.ok) throw new Error('storage upload failed: ' + up.status + ' ' + (await up.text()));

    // 2) insert / upsert the catalog row
    var row = {
      kind: kind,
      slug: meta.slug,
      version: meta.version,
      name: meta.name,
      description: meta.description || '',
      author_id: user.id,
      author_name: user.name,
      storage_path: path,
      file_size: bytes.byteLength,
      sha256: hash,
      min_app_ver: meta.min_app_ver || null,
      metadata: meta.metadata || {},
    };
    var ins = await fetch(REST + '/cards?on_conflict=kind,slug,version', {
      method: 'POST',
      headers: Object.assign({}, HEADERS, {
        'Content-Type': 'application/json',
        Prefer: 'resolution=merge-duplicates,return=representation',
      }),
      body: JSON.stringify(row),
    });
    if (!ins.ok) throw new Error('catalog insert failed: ' + ins.status + ' ' + (await ins.text()));
    return (await ins.json())[0];
  }

  // ── Download a card (public URL) ──────────────────────────
  function downloadUrl(card) {
    return STORAGE + '/public/' + BUCKET + '/' + card.storage_path;
  }

  async function download(card) {
    // bump counter (fire and forget)
    fetch(REST + '/rpc/bump_download', {
      method: 'POST',
      headers: Object.assign({}, HEADERS, { 'Content-Type': 'application/json' }),
      body: JSON.stringify({ card_id: card.id }),
    }).catch(function () {});
    // trigger browser download
    var a = document.createElement('a');
    a.href = downloadUrl(card);
    a.download = card.storage_path.split('/').pop();
    document.body.appendChild(a); a.click(); a.remove();
  }

  window.SSCards = { listCards: listCards, uploadCard: uploadCard, download: download, downloadUrl: downloadUrl };
})();
