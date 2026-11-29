/* ============================================================
   changelog.js - the release history, read from GitHub.

   Marks the semantic version step by comparing each release to the
   one before it, and lifts any line starting with BREAKING: into its
   own box.
   ============================================================ */
(function () {
  'use strict';
  var box = document.getElementById('clList');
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
  function size(b) { return b ? (b / 1048576).toFixed(0) + ' MB' : ''; }

  function parts(v) {
    return String(v || '0').replace(/^v/, '').split('.').map(function (n) { return parseInt(n, 10) || 0; });
  }

  /* Le pas de version se deduit en comparant a la release precedente. */
  function step(cur, prev) {
    if (!prev) return 'minor';
    var a = parts(cur), b = parts(prev);
    if (a[0] !== b[0]) return 'major';
    if (a[1] !== b[1]) return 'minor';
    return 'patch';
  }

  /* Les lignes BREAKING: sortent du corps et vont dans leur propre encadre. */
  function splitBreaking(notes) {
    var breaking = [], rest = [];
    String(notes || '').split('\n').forEach(function (line) {
      var m = line.match(/^\s*[-*]?\s*BREAKING:\s*(.+)$/i);
      if (m) breaking.push(m[1].trim()); else rest.push(line);
    });
    return { breaking: breaking, rest: rest.join('\n') };
  }

  function md(src) {
    return esc(String(src || '').replace(/\r\n?/g, '\n')).split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^#{1,3} /.test(b)) return '<h4 style="margin:16px 0 6px">' + b.replace(/^#{1,3} /, '') + '</h4>';
      if (/^[-*] /m.test(b)) {
        return '<ul style="margin:0 0 12px 20px">' + b.split('\n')
          .filter(function (l) { return /^[-*] /.test(l.trim()); })
          .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('') + '</ul>';
      }
      return '<p style="margin-bottom:10px">' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('')
      .replace(/`([^`]+)`/g, '<code>$1</code>')
      .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
      .replace(/(^|[\s(])(https:\/\/[^\s<)]+)/g, '$1<a class="link" href="$2" rel="noopener">$2</a>');
  }

  function entry(rel, prev) {
    var sp = step(rel.version, prev && prev.version);
    var split = splitBreaking(rel.notes);
    var win = (rel.assets || []).filter(function (a) { return a.platform === 'windows'; });
    var mac = (rel.assets || []).filter(function (a) { return a.platform === 'macos'; });
    var lin = (rel.assets || []).filter(function (a) { return a.platform === 'linux' || /linux/i.test(a.name || ''); });

    function dl(list, label) {
      if (!list.length) return '<span class="chip" style="opacity:.6">' + label + ': not published</span>';
      return list.map(function (a) {
        return '<a class="btn btn-secondary" style="border-radius:3px" href="' + esc(a.url) +
          '" download>' + label + (list.length > 1 ? ' ' + esc((a.name || '').replace(/^.*?(\.tar\.gz|\.[a-z0-9]+)$/i, '$1')) : '') + ' <span style="opacity:.65">' + size(a.size) + '</span></a>';
      }).join(' ');
    }

    return '<article class="cl-entry">' +
      '<div class="cl-head">' +
        '<h3 class="cl-ver">' + esc(rel.version || rel.tag) + '</h3>' +
        '<span class="cl-semver ' + sp + '">' + sp + '</span>' +
        (rel.channel === 'beta' ? '<span class="beta-word">beta</span>' : '') +
        '<span style="font-family:var(--mono);font-size:12px;color:var(--ink-3)">' + date(rel.published_at) + '</span>' +
        '<a class="link small" style="margin-left:auto" href="' + esc(rel.notes_url || REPO) + '" rel="noopener">On GitHub</a>' +
      '</div>' +
      (split.breaking.length
        ? '<div class="cl-breaking"><svg viewBox="0 0 24 24" width="17" height="17" fill="none" stroke="currentColor" stroke-width="2" style="flex:none;color:#a3341f;margin-top:1px"><path d="M12 9v4M12 17h.01M10.3 3.9 1.8 18a2 2 0 0 0 1.7 3h17a2 2 0 0 0 1.7-3L13.7 3.9a2 2 0 0 0-3.4 0Z"/></svg>' +
          '<div><b>Breaking change.</b><ul style="margin:6px 0 0 18px">' +
          split.breaking.map(function (b) { return '<li>' + esc(b) + '</li>'; }).join('') +
          '</ul></div></div>'
        : '') +
      '<div style="color:var(--ink-2);line-height:1.65;font-size:14.5px">' + md(split.rest) + '</div>' +
      '<div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:16px;padding-top:14px;border-top:1px solid var(--line)">' +
        dl(win, 'Windows') + ' ' + dl(mac, 'macOS') + ' ' + dl(lin, 'Linux') +
      '</div>' +
    '</article>';
  }

  fetch('/api/release/latest?channel=beta', { headers: { accept: 'application/json' } })
    .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
    .then(function (rel) {
      if (!rel || rel.ok === false) throw new Error('empty');
      box.innerHTML = entry(rel, null) +
        '<p style="color:var(--ink-3);font-size:13.5px;margin-top:18px">' +
        'Every release, with its notes and installers, is on ' +
        '<a class="link" href="' + REPO + '/releases" rel="noopener">GitHub</a>.</p>';
    })
    .catch(function () {
      box.innerHTML = '<div class="cat-empty"><b>Release history unavailable.</b>' +
        '<span>The feed is not answering. You can read it directly on GitHub.</span>' +
        '<a class="btn btn-secondary" href="' + REPO + '/releases" rel="noopener">Open on GitHub</a></div>';
    });
})();
