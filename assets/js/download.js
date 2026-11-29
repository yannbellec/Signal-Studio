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
                'beta';   // only a beta is published for now
  if (!CHANNELS[channel]) channel = 'stable';

  /* ---------- the switcher (Carbon content switcher) ---------- */
  var host = document.getElementById('dlChannels');
  if (host) {
    host.innerHTML = '<div class="cp-switch" role="tablist" aria-label="Release channel">' +
      Object.keys(CHANNELS).map(function (c) {
        return '<button type="button" role="tab" class="cp-switch-btn" aria-selected="' + (c === channel) +
          '" data-ch="' + c + '">' + CHANNELS[c].label + ' <span>' + CHANNELS[c].sub + '</span></button>';
      }).join('') + '</div>' +
      '<p class="cp-switch-note" id="dlNote">' + NOTES[channel] + '</p>';

    host.querySelectorAll('[data-ch]').forEach(function (b) {
      b.addEventListener('click', function () {
        channel = b.getAttribute('data-ch');
        try { localStorage.setItem(KEY, channel); } catch (e) {}
        var p = new URLSearchParams(location.search);
        p.set('channel', channel);
        history.replaceState(null, '', '?' + p.toString());
        host.querySelectorAll('[data-ch]').forEach(function (x) {
          x.setAttribute('aria-selected', String(x.getAttribute('data-ch') === channel));
        });
        document.getElementById('dlNote').innerHTML = NOTES[channel];
        load();
      });
    });
  }

  /* ---------- checksums ---------- */
  var PLAT = { windows: 'Windows', macos: 'macOS', linux: 'Linux' };
  function checksums(rel) {
    var box = document.getElementById('dlFiles');
    if (!box) return;
    var files = (rel.assets || []).filter(function (a) { return a.name; });
    if (!files.length) {
      box.innerHTML = '<p class="cp-feed">No files published for this channel yet.</p>';
      return;
    }
    box.innerHTML = '<table class="cp-table"><thead><tr><th>Platform</th><th>Architecture</th><th>File</th>' +
      '<th class="num">Size</th><th>SHA-256</th></tr></thead><tbody>' +
      files.map(function (a) {
        var plat = a.platform || (/linux/i.test(a.name) ? 'linux' : /mac|darwin|\.dmg$/i.test(a.name) ? 'macos' : /win|\.msi$|\.exe$/i.test(a.name) ? 'windows' : '');
        return '<tr><td>' + esc(PLAT[plat] || plat) + '</td>' +
          '<td>' + esc(a.arch || '') + '</td>' +
          '<td><a href="' + esc(a.url) + '" download><code>' + esc(a.name) + '</code></a></td>' +
          '<td class="num">' + size(a.size) + '</td>' +
          '<td>' + (a.sha256
            ? '<code>' + esc(a.sha256.slice(0, 8)) + '&hellip;' + esc(a.sha256.slice(-8)) + '</code> ' +
              '<button type="button" class="cp-copy" data-hash="' + esc(a.sha256) + '">Copy</button>'
            : '<span class="cp-tag">not published</span>') + '</td></tr>';
      }).join('') + '</tbody></table>';

    box.querySelectorAll('.cp-copy').forEach(function (b) {
      b.addEventListener('click', function () {
        try { navigator.clipboard.writeText(b.getAttribute('data-hash')); } catch (e) {}
        b.textContent = 'Copied';
        setTimeout(function () { b.textContent = 'Copy'; }, 1500);
      });
    });
  }

  /* ---------- release notes, rendered ---------- */
  function md(src) {
    return esc(String(src || '').replace(/\r\n?/g, '\n')).split(/\n{2,}/).map(function (b) {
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
    }).join('')
      .replace(/`([^`]+)`/g, '<code>$1</code>')
      .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
      .replace(/(^|[\s(])(https:\/\/[^\s<)]+)/g, '$1<a class="link" href="$2" rel="noopener">$2</a>');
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
      '<p class="cp-notes-head"><b>' + esc(rel.version) + '</b>' +
        (rel.channel ? '<span class="cp-tag">' + esc(rel.channel) + '</span>' : '') +
        '<span>' + date(rel.published_at) + '</span>' +
        '<a href="' + esc(rel.notes_url || '#') + '" rel="noopener">On GitHub</a></p>' +
      '<div>' +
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

        /* Only a beta is published for now. The feed then answers every
           channel with that beta: say so, or the three tabs look dead. */
        var note = document.getElementById('dlNote');
        if (note) {
          var fb = note.querySelector('.cp-switch-fallback');
          if (!fb) { fb = document.createElement('span'); fb.className = 'cp-switch-fallback'; note.appendChild(fb); }
          fb.innerHTML = rel.channel && rel.channel !== channel
            ? '<br><b>No ' + esc(CHANNELS[channel].label.toLowerCase()) + ' build is published yet.</b> ' +
              'The files below are the newest build, ' + esc(rel.version) + ' (' + esc(rel.channel) + ').'
            : '';
        }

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
        var box = document.getElementById('dlFiles');
        if (box) box.innerHTML = '<p class="cp-feed">' +
          'The release feed is not answering. The files are also on <a href="https://github.com/NeuraCrypt/signalstudio-releases/releases">GitHub</a>.</p>';
        var notesBox = document.getElementById('dlNotes');
        if (notesBox) notesBox.innerHTML = '<span>Release notes unavailable while the feed is down.</span>';
      });
  }

  load();
})();
