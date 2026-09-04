/* ============================================================
   download.js - the download page

   Channel switcher, live release data, and the checksum table.
   The channel is kept in the URL and in localStorage, so someone
   on beta stays on beta between visits without being surprised.
   ============================================================ */
(function () {
  'use strict';

  var KEY = 'ss-channel';
  var CHANNELS = {
    stable:  { label: 'Stable',  sub: 'recommended' },
    beta:    { label: 'Beta',    sub: 'early access' },
    nightly: { label: 'Nightly', sub: 'unreviewed' },
  };

  var NOTES = {
    stable: '<b>Stable.</b> The build most people should use. It has been through ' +
            'review and the validation harness before publication.',
    beta: '<b>Beta.</b> Features that are finished but not yet proven on many ' +
          'machines. Expect rough edges. Pipelines saved here open in stable, but ' +
          'a pipeline using a new card will not.',
    nightly: '<b>Nightly.</b> Built from the latest source, automatically, with no ' +
             'review. Things break here first, and that is the point of it. Do not ' +
             'run an analysis that matters on a nightly build.',
  };

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function size(b) {
    if (!b) return '';
    return b < 1048576 ? Math.round(b / 1024) + ' KB' : (b / 1048576).toFixed(0) + ' MB';
  }
  function date(s) {
    if (!s) return '';
    var d = new Date(s);
    return isNaN(d) ? '' : d.toLocaleDateString('en-GB',
      { day: 'numeric', month: 'short', year: 'numeric' });
  }

  var channel = new URLSearchParams(location.search).get('channel') ||
                (function () { try { return localStorage.getItem(KEY); } catch (e) { return null; } })() ||
                'stable';
  if (!CHANNELS[channel]) channel = 'stable';

  /* ---------- the switcher ---------- */
  var host = document.getElementById('dlChannels');
  if (host) {
    host.innerHTML = '<div class="dl-channels">' +
      Object.keys(CHANNELS).map(function (c) {
        return '<button class="dl-channel' + (c === channel ? ' active' : '') +
          '" data-ch="' + c + '"><span>' + CHANNELS[c].label + '</span>' +
          '<span class="sub">' + CHANNELS[c].sub + '</span></button>';
      }).join('') + '</div>' +
      '<div class="dl-note ' + channel + '" id="dlNote">' + NOTES[channel] + '</div>';

    host.querySelectorAll('.dl-channel').forEach(function (b) {
      b.addEventListener('click', function () {
        channel = b.getAttribute('data-ch');
        try { localStorage.setItem(KEY, channel); } catch (e) {}
        var p = new URLSearchParams(location.search);
        p.set('channel', channel);
        history.replaceState(null, '', '?' + p.toString());
        host.querySelectorAll('.dl-channel').forEach(function (x) {
          x.classList.toggle('active', x.getAttribute('data-ch') === channel);
        });
        var note = document.getElementById('dlNote');
        note.className = 'dl-note ' + channel;
        note.innerHTML = NOTES[channel];
        load();
      });
    });
  }

  /* ---------- checksums ---------- */
  function checksums(rel) {
    var box = document.querySelector('[data-checksums]');
    if (!box) return;
    var withHash = (rel.assets || []).filter(function (a) { return a.name; });
    if (!withHash.length) {
      box.innerHTML = '<div class="pane-body"><span class="small muted">' +
        'No files published for this channel yet.</span></div>';
      return;
    }
    box.innerHTML = '<table class="sum-table">' +
      '<tr><th>File</th><th>Size</th><th>SHA-256</th></tr>' +
      withHash.map(function (a) {
        return '<tr><td><a class="link" href="' + esc(a.url) + '" download>' +
            esc(a.name) + '</a></td>' +
          '<td style="white-space:nowrap">' + size(a.size) + '</td>' +
          '<td>' + (a.sha256
            ? '<div class="sum-hash"><span>' + esc(a.sha256) + '</span>' +
              '<button class="sum-copy" data-hash="' + esc(a.sha256) + '">copy</button></div>'
            : '<span class="small muted">not published for this release</span>') + '</td></tr>';
      }).join('') + '</table>';

    box.querySelectorAll('.sum-copy').forEach(function (b) {
      b.addEventListener('click', function () {
        navigator.clipboard.writeText(b.getAttribute('data-hash'));
        b.textContent = 'copied'; b.classList.add('done');
        setTimeout(function () { b.textContent = 'copy'; b.classList.remove('done'); }, 1500);
      });
    });
  }

  /* ---------- release notes, rendered ---------- */
  function md(src) {
    return esc(src || '').split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^#{1,3} /.test(b)) return '<h3 style="font-size:16px;margin:16px 0 6px">' +
        b.replace(/^#{1,3} /, '') + '</h3>';
      if (/^[-*] /m.test(b)) {
        return '<ul style="margin:0 0 12px 20px">' + b.split('\n')
          .filter(function (l) { return /^[-*] /.test(l.trim()); })
          .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('') + '</ul>';
      }
      return '<p style="margin-bottom:10px">' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('').replace(/`([^`]+)`/g, '<code>$1</code>');
  }

  function notes(rel) {
    var box = document.getElementById('dlNotes');
    if (!box) return;
    var breaking = [];
    var rest = String(rel.notes || '').split('\n').filter(function (l) {
      var m = l.match(/^\s*[-*]?\s*BREAKING:\s*(.+)$/i);
      if (m) { breaking.push(m[1]); return false; }
      return true;
    }).join('\n');

    box.innerHTML =
      '<div class="pane-bar"><b>' + esc(rel.version) + '</b>' +
        (rel.channel ? '<span class="cl-semver patch">' + esc(rel.channel) + '</span>' : '') +
        '<span>' + date(rel.published_at) + '</span>' +
        '<span class="right"><a class="link" href="' + esc(rel.notes_url || '#') +
        '" rel="noopener">On GitHub</a></span></div>' +
      '<div class="pane-body">' +
        (breaking.length
          ? '<div class="cl-breaking"><div><b>Breaking change.</b><ul style="margin:6px 0 0 18px">' +
            breaking.map(function (b) { return '<li>' + esc(b) + '</li>'; }).join('') +
            '</ul></div></div>' : '') +
        (rest.trim() ? md(rest) : '<p class="small muted">No notes for this release.</p>') +
      '</div>';
  }

  /* ---------- load ---------- */
  function load() {
    fetch('/api/release/latest?channel=' + channel, { headers: { accept: 'application/json' } })
      .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
      .then(function (rel) {
        if (!rel || rel.ok === false) throw new Error('empty');

        document.querySelectorAll('[data-release-version]').forEach(function (el) {
          el.textContent = rel.version;
        });
        document.querySelectorAll('[data-release-channel]').forEach(function (el) {
          el.textContent = rel.channel;
        });

        document.querySelectorAll('[data-platform]').forEach(function (card) {
          var id = card.getAttribute('data-platform');
          var a = (rel.assets || []).filter(function (x) { return x.platform === id; })[0];
          var meta = card.querySelector('[data-asset-meta]');
          var link = card.querySelector('[data-asset-link]');
          if (!a) {
            if (meta) meta.textContent = 'not published on ' + rel.channel;
            if (link) { link.classList.add('btn-secondary'); }
            return;
          }
          if (meta) meta.textContent = [rel.version, a.arch, size(a.size)].filter(Boolean).join(' / ');
          if (link) { link.setAttribute('href', a.url); link.setAttribute('download', ''); }
        });

        checksums(rel);
        notes(rel);
      })
      .catch(function () {
        document.querySelectorAll('[data-asset-meta]').forEach(function (el) {
          el.textContent = 'release feed unreachable';
        });
        var box = document.querySelector('[data-checksums]');
        if (box) box.innerHTML = '<div class="pane-body"><span class="small muted">' +
          'Checksums unavailable while the feed is down.</span></div>';
      });
  }

  load();
})();
