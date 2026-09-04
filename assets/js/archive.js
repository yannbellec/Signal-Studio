/* ============================================================
   archive.js - every published version
   ============================================================ */
(function () {
  'use strict';
  var box = document.getElementById('arcList');
  if (!box) return;

  var all = [], fCh = '', fPl = '';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function size(b) { return b ? (b / 1048576).toFixed(0) + ' MB' : ''; }
  function date(s) {
    var d = new Date(s);
    return isNaN(d) ? '' : d.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric' });
  }
  function plain(md) {
    return String(md || '').replace(/[#*`>-]/g, '').replace(/\s+/g, ' ').trim();
  }

  function row(r) {
    var assets = (r.assets || []).filter(function (a) { return !fPl || a.platform === fPl; });
    return '<div class="arc-row">' +
      '<div><div class="arc-ver">' + esc(r.version) + '</div>' +
        '<span class="cl-semver ' + (r.channel === 'stable' ? 'patch' : r.channel === 'beta' ? 'minor' : 'major') +
        '">' + esc(r.channel) + '</span></div>' +
      '<div class="small muted" style="white-space:nowrap">' + date(r.published_at) + '</div>' +
      '<div><div class="arc-notes">' + esc(plain(r.notes).slice(0, 180) || 'No notes.') + '</div>' +
        '<div class="arc-assets" style="margin-top:8px">' +
          (assets.length ? assets.map(function (a) {
            return '<a class="arc-asset" href="' + esc(a.url) + '" download>' +
              esc(a.platform || 'file') + ' ' + esc(a.ext || '') +
              ' <span style="opacity:.6">' + size(a.size) + '</span></a>';
          }).join('') : '<span class="small muted">no files for this filter</span>') +
          ((r.deltas || []).length
            ? '<span class="arc-asset" style="border-style:dashed">' + r.deltas.length +
              ' delta patch' + (r.deltas.length > 1 ? 'es' : '') + '</span>' : '') +
        '</div></div>' +
      '<a class="link small" href="' + esc(r.notes_url || '#') + '" rel="noopener">Notes</a>' +
    '</div>';
  }

  function paint() {
    var items = all.filter(function (r) { return !fCh || r.channel === fCh; });
    box.innerHTML = items.length
      ? '<p class="small muted" style="margin-bottom:12px">' + items.length +
        ' release' + (items.length > 1 ? 's' : '') + '</p>' + items.map(row).join('')
      : '<div class="cat-empty"><b>Nothing matches.</b></div>';
  }

  ['arcChannel', 'arcPlatform'].forEach(function (id) {
    var el = document.getElementById(id);
    if (el) el.addEventListener('change', function () {
      if (id === 'arcChannel') fCh = el.value; else fPl = el.value;
      paint();
    });
  });

  fetch('/api/release/all', { headers: { accept: 'application/json' } })
    .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
    .then(function (d) {
      all = d.items || [];
      if (!all.length) {
        box.innerHTML = '<div class="cat-empty"><b>No releases published yet.</b></div>';
        return;
      }
      paint();
    })
    .catch(function () {
      box.innerHTML = '<div class="cat-empty cat-err"><b>The archive is not answering.</b>' +
        '<span>You can browse the releases directly on GitHub.</span>' +
        '<a class="btn btn-secondary" href="https://github.com/NeuraCrypt/signalstudio-releases/releases" rel="noopener">Open on GitHub</a></div>';
    });
})();
