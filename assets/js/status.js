/* ============================================================
   status.js - live availability and past incidents

   Each check is performed when the page loads. Nothing here is
   pre-computed, so the board cannot claim a service is up while
   it is down.
   ============================================================ */
(function () {
  'use strict';

  var board = document.getElementById('stBoard');
  var inc = document.getElementById('stIncidents');

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function date(s) {
    if (!s) return 'ongoing';
    var d = new Date(s);
    return isNaN(d) ? '' : d.toLocaleDateString('en-GB',
      { day: 'numeric', month: 'short', year: 'numeric' });
  }
  function duration(a, b) {
    if (!a || !b) return '';
    var h = Math.round((new Date(b) - new Date(a)) / 3600000);
    if (h < 24) return h + ' h';
    return Math.round(h / 24) + ' days';
  }

  var WORDS = {
    up: 'Operational', degraded: 'Degraded', down: 'Not answering',
  };

  if (board) {
    fetch('/api/status', { cache: 'no-store', headers: { accept: 'application/json' } })
      .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
      .then(function (d) {
        board.innerHTML =
          '<div class="val-banner ' + (d.overall === 'up' ? 'ok' : 'bad') + '">' +
            '<div class="val-big">' + (d.overall === 'up' ? '&check;' : '!') + '</div>' +
            '<div><b>' + (d.overall === 'up'
              ? 'Everything is answering.'
              : d.overall === 'degraded'
                ? 'Running, with something degraded.'
                : 'Something is down.') + '</b>' +
              '<div class="small">Checked just now, in ' + d.total_ms + ' ms' +
              (d.region ? ', from ' + esc(d.region) : '') + '.</div></div>' +
            '<a class="btn btn-secondary" href="/api/status" style="margin-left:auto;border-radius:3px">Raw JSON</a>' +
          '</div>' +
          '<table class="spec">' +
            '<tr><th>Service</th><th>Status</th><th>Response</th><th>Detail</th></tr>' +
            (d.checks || []).map(function (c) {
              return '<tr><td><b>' + esc(c.label) + '</b></td>' +
                '<td><span class="val-dot ' + (c.status === 'up' ? 'pass' : 'fail') + '"></span>' +
                  (WORDS[c.status] || c.status) + '</td>' +
                '<td class="metric">' + (c.ms != null ? c.ms + ' ms' : '-') + '</td>' +
                '<td class="small muted">' + esc(c.detail || '') + '</td></tr>';
            }).join('') +
          '</table>';
      })
      .catch(function () {
        board.innerHTML = '<div class="val-banner bad">' +
          '<div class="val-big">?</div>' +
          '<div><b>The status endpoint itself is not answering.</b>' +
          '<div class="small">Which is, in its way, an answer. The site is likely down.</div></div></div>';
      });
  }

  if (inc) {
    fetch('/api/incidents', { headers: { accept: 'application/json' } })
      .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
      .then(function (d) {
        var items = d.items || [];
        if (!items.length) {
          inc.innerHTML = '<p style="color:var(--ink-3)">No incidents recorded yet.</p>';
          return;
        }
        inc.innerHTML = items.map(function (i) {
          return '<div class="cl-entry">' +
            '<div class="cl-head">' +
              '<h3 class="cl-ver" style="font-size:17px">' + esc(i.title) + '</h3>' +
              '<span class="cl-semver ' + (i.severity === 'outage' ? 'major'
                : i.severity === 'major' ? 'minor' : 'patch') + '">' + esc(i.severity) + '</span>' +
              '<span class="th-badge ' + (i.state === 'resolved' ? 'resolved' : 'locked') + '">' +
                esc(i.state) + '</span>' +
              '<span style="font-family:var(--mono);font-size:12px;color:var(--ink-3)">' +
                date(i.started_at) + ' to ' + date(i.ended_at) +
                (duration(i.started_at, i.ended_at) ? ' / ' + duration(i.started_at, i.ended_at) : '') +
              '</span>' +
            '</div>' +
            (i.summary ? '<p style="color:var(--ink-2);line-height:1.65;margin-bottom:10px">' +
              esc(i.summary) + '</p>' : '') +
            (i.cause ? '<p style="color:var(--ink-2);line-height:1.65;margin-bottom:10px">' +
              '<b>Cause.</b> ' + esc(i.cause) + '</p>' : '') +
            (i.fix ? '<p style="color:var(--ink-2);line-height:1.65;margin:0">' +
              '<b>What changed.</b> ' + esc(i.fix) + '</p>' : '') +
          '</div>';
        }).join('');
      })
      .catch(function () {
        inc.innerHTML = '<p style="color:var(--ink-3)">The incident history is not reachable.</p>';
      });
  }
})();
