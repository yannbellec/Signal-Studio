/* ============================================================
   publish.js: the publisher dashboard (/publish/)

   Lists your submissions (drafts, in review, sent back, live)
   and your published entries. Starting something new creates a
   draft on the server and opens it in /publish/edit/, where the
   steps are. Nothing is published from this page.

   Arriving with ?kind=&name=&summary=&min_app= (the app's
   right click > Publish on eeg.studio), ?new=1 (a Publish button
   of the site) or ?item=<entry id> (New version) creates the
   draft at once, prefilled, and opens it.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var dash = document.getElementById('pubDash');
  if (!dash) return;
  var $ = function (id) { return document.getElementById(id); };

  var STATE = {
    draft:             ['Draft', 'tag-wait'],
    in_review:         ['In review', 'tag-wait'],
    changes_requested: ['Changes requested', 'tag-red'],
    rejected:          ['Rejected', 'tag-red'],
    withdrawn:         ['Withdrawn', 'tag-wait'],
    approved:          ['Live', 'tag-ok'],
  };
  var KIND = { card: 'Card', extension: 'Extension', workflow: 'Workflow', model: 'Model',
               skin: 'Skin', paper: 'Paper', instrument: 'Instrument' };

  var subs = [], filter = 'all', started = false;

  function tag(state) {
    var s = STATE[state] || [state, 'tag-wait'];
    return '<span class="tag ' + s[1] + '">' + M.esc(s[0]) + '</span>';
  }
  function status(t, bad) {
    $('pubStatus').innerHTML = t ? (bad ? '<b class="pub-bad">' + M.esc(t) + '</b>' : M.esc(t)) : '';
  }
  function editUrl(id) { return '/publish/edit/?id=' + encodeURIComponent(id); }

  async function create(body) {
    var r = await M.api('/submissions', { method: 'POST', body: body });
    location.replace(editUrl(r.submission.id));
  }

  /* ---- what the address asks for, once signed in ---- */
  async function fromQuery() {
    var q = new URLSearchParams(location.search);
    var kind = (q.get('kind') || '').replace(/[^a-z]/g, '');
    if (q.get('item')) { await create({ item_id: q.get('item') }); return true; }
    if (q.get('new') || kind || q.get('name')) {
      var prefill = {};
      if (q.get('name')) prefill.name = q.get('name').slice(0, 120);
      if (q.get('summary')) prefill.summary = q.get('summary').slice(0, 200);
      if (q.get('min_app')) prefill.min_app = q.get('min_app').slice(0, 20);
      await create({ kind: KIND[kind] ? kind : '', prefill: prefill });
      return true;
    }
    return false;
  }

  function needsAction(s) { return s.state === 'changes_requested' || s.state === 'rejected' || s.state === 'withdrawn'; }

  function drawSubs() {
    var counts = { all: subs.length, draft: 0, in_review: 0, action: 0, approved: 0 };
    subs.forEach(function (s) {
      if (s.state === 'draft') counts.draft++;
      if (s.state === 'in_review') counts.in_review++;
      if (needsAction(s)) counts.action++;
      if (s.state === 'approved') counts.approved++;
    });
    document.querySelectorAll('#subTabs .adm-tab').forEach(function (b) {
      b.classList.toggle('active', b.dataset.f === filter);
      b.setAttribute('aria-selected', b.dataset.f === filter ? 'true' : 'false');
      b.querySelector('.n').textContent = counts[b.dataset.f];
    });
    var rows = subs.filter(function (s) {
      return filter === 'all' || (filter === 'action' ? needsAction(s) : s.state === filter);
    });
    if (!rows.length) {
      $('subList').innerHTML = '<div class="pub-empty">' + (subs.length
        ? 'Nothing here.'
        : 'No submission yet. Start one with <b>New submission</b>: you choose the type first, then fill in the steps.') + '</div>';
      return;
    }
    $('subList').innerHTML = '<div class="pub-scroll"><table class="pub-table"><thead><tr>' +
      '<th>Name</th><th>Status</th><th>Type</th><th>Version</th><th>Updated</th><th></th></tr></thead><tbody>' +
      rows.map(function (s) {
        var d = s.data || {};
        var open = s.state === 'draft' || needsAction(s) ? 'Continue' : 'Open';
        return '<tr><td><a class="nm" href="' + editUrl(s.id) + '">' + M.esc(d.name || 'Untitled draft') + '</a>' +
          (s.mode === 'version' ? ' <span class="pub-saved">new version</span>' : '') + '</td>' +
          '<td>' + tag(s.state) + '</td>' +
          '<td class="mono">' + M.esc(KIND[s.kind] || '-') + '</td>' +
          '<td class="mono">' + M.esc(d.version || '-') + '</td>' +
          '<td class="mono">' + M.esc(M.date(s.updated_at)) + '</td>' +
          '<td class="act"><a class="btn btn-secondary btn-sm" href="' + editUrl(s.id) + '">' + open + '</a></td></tr>';
      }).join('') + '</tbody></table></div>';
  }

  async function loadItems() {
    try {
      var r = await M.api('/catalog?mine=1&sort=recent&limit=500');
      // One row per entry: the newest version of each identifier.
      var by = {};
      (r.items || []).forEach(function (it) {
        var k = it.kind + '/' + it.slug;
        if (!by[k] || String(by[k].updated_at) < String(it.updated_at)) by[k] = Object.assign({}, it);
      });
      var counts = {};
      (r.items || []).forEach(function (it) { var k = it.kind + '/' + it.slug; counts[k] = (counts[k] || 0) + 1; });
      var items = Object.keys(by).map(function (k) { by[k].versions = counts[k]; return by[k]; });
      if (!items.length) {
        $('itemList').innerHTML = '<div class="pub-empty">Nothing published yet. Entries appear here once a moderator approves them.</div>';
        return;
      }
      $('itemList').innerHTML = '<div class="pub-scroll"><table class="pub-table"><thead><tr>' +
        '<th>Entry</th><th>Status</th><th>Type</th><th>Latest</th><th>Versions</th><th></th></tr></thead><tbody>' +
        items.map(function (it) {
          return '<tr><td><a class="nm" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' + M.esc(it.name) + '</a></td>' +
            '<td>' + M.badge(it.approved) + '</td>' +
            '<td class="mono">' + M.esc(KIND[it.kind] || it.kind) + '</td>' +
            '<td class="mono">' + M.esc(it.version) + '</td>' +
            '<td class="mono">' + it.versions + '</td>' +
            '<td class="act"><button class="btn btn-secondary btn-sm" type="button" data-version="' + M.esc(it.id) + '">New version</button></td></tr>';
        }).join('') + '</tbody></table></div>';
    } catch (e) {
      $('itemList').innerHTML = '<div class="pub-empty">Your entries could not be read: ' + M.esc(e.message) + '</div>';
    }
  }

  async function loadSubs() {
    try {
      var r = await M.api('/submissions');
      subs = r.items || [];
      drawSubs();
    } catch (e) {
      $('subList').innerHTML = '<div class="pub-empty">Your submissions could not be read: ' + M.esc(e.message) + '</div>';
    }
  }

  $('subTabs').addEventListener('click', function (e) {
    var b = e.target.closest('.adm-tab'); if (!b) return;
    filter = b.dataset.f; drawSubs();
  });
  $('pubNew').addEventListener('click', async function () {
    if (!M.user()) { M.requireSignIn(); return; }
    this.disabled = true; status('Creating a draft...');
    try { await create({}); } catch (e) { this.disabled = false; status(e.message, true); }
  });
  $('itemList').addEventListener('click', async function (e) {
    var b = e.target.closest('[data-version]'); if (!b) return;
    b.disabled = true; status('Preparing the new version...');
    try { await create({ item_id: b.dataset.version }); } catch (err) { b.disabled = false; status(err.message, true); }
  });
  $('pubSignIn').addEventListener('click', function () { M.requireSignIn(); });

  M.onClerk(async function () {
    var u = M.user();
    $('pubGate').hidden = !!u;
    dash.hidden = !u;
    if (!u || started) return;
    started = true;
    try {
      if (await fromQuery()) return;
    } catch (e) { status(e.message, true); }
    loadSubs();
    loadItems();
  });
})();
