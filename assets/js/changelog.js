/* ============================================================
   changelog.js - the real release history

   Reads the GitHub releases of NeuraCrypt/signalstudio-releases
   through our own API, so the page can never drift from what is
   actually published. The layout stays as designed; only the
   content comes from the feed.
   ============================================================ */
(function () {
  'use strict';
  var box = document.querySelector('[data-changelog]');
  if (!box) return;

  var REPO = 'https://github.com/NeuraCrypt/signalstudio-releases';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function date(s) {
    if (!s) return '';
    var d = new Date(s);
    return isNaN(d) ? '' : d.toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' });
  }
  function size(b) {
    if (!b) return '';
    return (b / 1048576).toFixed(0) + ' MB';
  }
  function md(src) {
    return esc(src || '').split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^#{1,3} /.test(b)) return '<h4 style="margin:16px 0 6px">' + b.replace(/^#{1,3} /, '') + '</h4>';
      if (/^[-*] /m.test(b)) {
        return '<ul style="margin:0 0 12px 20px">' + b.split('\n')
          .filter(function (l) { return /^[-*] /.test(l.trim()); })
          .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('') + '</ul>';
      }
      return '<p style="margin-bottom:10px">' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('').replace(/`([^`]+)`/g, '<code>$1</code>');
  }

  function entry(rel) {
    var win = (rel.assets || []).filter(function (a) { return a.platform === 'windows'; });
    var mac = (rel.assets || []).filter(function (a) { return a.platform === 'macos'; });

    function dl(list, label) {
      if (!list.length) {
        return '<span class="chip" style="opacity:.6">' + label + ': not published</span>';
      }
      return list.map(function (a) {
        return '<a class="btn btn-secondary" style="border-radius:3px" href="' +
          esc(a.url) + '" download>' + label + ' ' + esc(a.ext || '') +
          ' <span style="opacity:.65">' + size(a.size) + '</span></a>';
      }).join(' ');
    }

    return '<article style="border:1px solid var(--line);border-radius:var(--r-md);background:var(--bg-card);padding:24px;margin-bottom:16px">' +
      '<div style="display:flex;align-items:baseline;gap:12px;flex-wrap:wrap;margin-bottom:6px">' +
        '<h3 style="font-size:22px;margin:0">' + esc(rel.version || rel.tag) + '</h3>' +
        (rel.channel === 'beta' ? '<span class="beta-word">beta</span>' : '') +
        '<span style="font-family:var(--mono);font-size:12px;color:var(--ink-3)">' + date(rel.published_at) + '</span>' +
        '<a class="link small" style="margin-left:auto" href="' + esc(rel.notes_url || REPO) + '" rel="noopener">On GitHub</a>' +
      '</div>' +
      '<div style="color:var(--ink-2);line-height:1.65;font-size:14.5px">' + md(rel.notes) + '</div>' +
      '<div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:16px;padding-top:14px;border-top:1px solid var(--line)">' +
        dl(win, 'Windows') + ' ' + dl(mac, 'macOS') +
      '</div>' +
    '</article>';
  }

  fetch('/api/release/latest?channel=beta', { headers: { accept: 'application/json' } })
    .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
    .then(function (rel) {
      if (!rel || rel.ok === false) throw new Error('empty');
      box.innerHTML = entry(rel) +
        '<p style="color:var(--ink-3);font-size:13.5px;margin-top:18px">' +
        'Every release, with its notes and installers, is published on ' +
        '<a class="link" href="' + REPO + '/releases" rel="noopener">GitHub</a>.</p>';
    })
    .catch(function () {
      box.innerHTML =
        '<div class="cat-empty"><b>Release history unavailable.</b>' +
        '<span>The feed is not answering. You can read it directly on GitHub.</span>' +
        '<a class="btn btn-secondary" href="' + REPO + '/releases" rel="noopener">Open on GitHub</a></div>';
    });
})();
