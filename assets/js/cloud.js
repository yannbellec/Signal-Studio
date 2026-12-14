/* ============================================================
   cloud.js - the Cloud page (/cloud/)

   Shows the balance, buys credit, starts, switches and stops a
   machine, lists the cloud files, the jobs sent from the desktop
   app and the credit history. Everything goes through
   /api/cloud/... (backend/cloud/router.js).

   Signed out visitors only see the machines and their prices.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var $ = function (id) { return document.getElementById(id); };
  if (!$('clApp')) return;

  var cfg = null, machines = [], account = null, pollTimer = null, started = false;

  function usd(cents) { return (cents < 0 ? '-$' : '$') + (Math.abs(cents) / 100).toFixed(2); }
  function status(t, bad) { $('clStatus').innerHTML = t ? (bad ? '<b class="pub-bad">' + M.esc(t) + '</b>' : M.esc(t)) : ''; }
  function banner(html, kind) { $('clBanner').innerHTML = html ? '<div class="pub-banner ' + (kind || '') + '">' + html + '</div>' : ''; }
  function machine(id) { for (var i = 0; i < machines.length; i++) if (machines[i].id === id) return machines[i]; return null; }
  function label(id) { var m = machine(id); return m ? m.label : id; }
  function mins(a, b) {
    var t0 = Date.parse(String(a).replace(' ', 'T') + 'Z'), t1 = b ? Date.parse(String(b).replace(' ', 'T') + 'Z') : Date.now();
    if (isNaN(t0)) return 0;
    return Math.max(0, Math.round((t1 - t0) / 60000));
  }
  function duration(m) { return m < 60 ? m + ' min' : Math.floor(m / 60) + ' h ' + (m % 60) + ' min'; }

  /* ---------- prices, for everybody ---------- */
  function drawPrices() {
    var rows = machines.map(function (m) {
      return '<tr' + (m.available ? '' : ' class="off"') + '><td><div class="nm">' + M.esc(m.label) + '</div><div class="cl-kind">' +
        (m.kind === 'gpu' ? 'GPU' : 'CPU only') + (m.available ? '' : ' - not available now') + '</div></td>' +
        '<td>' + M.esc(m.note) + '</td><td class="mono">' + m.vcpu + ' vCPU</td><td class="mono">' + m.ram_gb + ' GB</td>' +
        '<td class="mono">' + (m.vram_gb ? m.vram_gb + ' GB' : '-') + '</td><td class="mono price">' + usd(m.price_cents_h) + '</td></tr>';
    });
    $('clPriceRows').innerHTML = rows.join('') || '<tr><td colspan="6">No machine is offered right now.</td></tr>';
    if (cfg) {
      document.querySelectorAll('[data-cl="free_gb"]').forEach(function (e) { e.textContent = cfg.rules.free_storage_gb; });
      document.querySelectorAll('[data-cl="months"]').forEach(function (e) { e.textContent = cfg.rules.credit_months; });
      document.querySelectorAll('[data-cl="trial"]').forEach(function (e) { e.textContent = usd(cfg.rules.trial_cents); });
    }
  }

  async function loadPublic() {
    try {
      cfg = await M.api('/cloud/config');
      machines = (await M.api('/cloud/machines')).items || [];
    } catch (e) { status('Prices could not be loaded: ' + e.message, true); }
    drawPrices();
  }

  /* ---------- balance, packs, plan ---------- */
  function drawAccount() {
    var a = account;
    var b = $('clBalance');
    b.textContent = usd(a.balance_cents);
    b.className = 'cl-bal' + (a.balance_cents < 0 ? ' neg' : (a.balance_cents < 100 ? ' low' : ''));
    var cpu = machine('cpu'), gpu = machine('gpu-standard');
    var notes = [];
    if (cpu && a.balance_cents > 0) notes.push(duration(Math.floor(a.balance_cents * 60 / cpu.price_cents_h)) + ' on ' + cpu.label);
    if (gpu && a.balance_cents > 0) notes.push(duration(Math.floor(a.balance_cents * 60 / gpu.price_cents_h)) + ' on ' + gpu.label);
    if (!a.card_verified) notes.push('Buy a pack once to start machines.' + (a.trial_granted ? '' : ' The first purchase adds ' + usd(a.rules.trial_cents) + ' of welcome bonus.'));
    if (a.blocked) notes.push('This account is blocked: ' + a.blocked_reason);
    $('clBalanceNote').textContent = notes.join('. ');

    var packs = (cfg && cfg.packs) || [];
    $('clPacks').innerHTML = packs.map(function (p) {
      return '<button class="btn btn-sm" type="button" data-pack="' + M.esc(p.id) + '"' + (p.available ? '' : ' disabled') + '>' + usd(p.cents) + '</button>';
    }).join('');
    $('clPackNote').textContent = cfg && cfg.payments === 'none' ? 'Payments are not open yet.' : 'Credit is valid for ' + a.rules.credit_months + ' months.';

    var plus = cfg && cfg.plus;
    if (a.plan === 'plus') {
      $('clPlan').innerHTML = '<div class="nm">Active</div><div class="pub-note">' + (a.plan_until ? 'Renews or ends on ' + M.date(a.plan_until) + '. ' : '') +
        'Adds ' + usd(plus.credit_cents) + ' of credit each month and ' + plus.free_storage_gb + ' GB of free storage.</div>' +
        '<button class="btn btn-sm" type="button" id="clPlanCancel" style="margin-top:8px">Cancel</button>';
    } else if (plus) {
      $('clPlan').innerHTML = '<div class="pub-note" style="margin-top:0">' + usd(plus.price_cents_month) + ' per month. Adds ' + usd(plus.credit_cents) +
        ' of credit each month and ' + plus.free_storage_gb + ' GB of free storage. Cancel at any time.</div>' +
        '<button class="btn btn-sm" type="button" id="clPlanGo" style="margin-top:8px"' + (plus.available ? '' : ' disabled') + '>Subscribe</button>';
    }
    $('clIdle').value = String(a.idle_minutes);
    var st = a.storage;
    $('clUsage').textContent = M.size(st.bytes) + ' used, ' + st.free_gb + ' GB free';
    drawSession();
  }

  /* ---------- the machine ---------- */
  var STATE_TEXT = {
    starting: 'Starting. This takes one to three minutes and is not billed.',
    running: 'Running.',
    stopping: 'Saving your files, then stopping.',
  };

  function drawSession() {
    var live = account.sessions || [];
    if (!live.length) {
      var rows = machines.map(function (m) {
        return '<tr' + (m.available ? '' : ' class="off"') + '><td><div class="nm">' + M.esc(m.label) + '</div><div class="cl-kind">' + (m.kind === 'gpu' ? 'GPU' : 'CPU only') + '</div></td>' +
          '<td class="mono price">' + usd(m.price_cents_h) + ' / h</td>' +
          '<td class="act"><button class="btn btn-primary btn-sm" type="button" data-start="' + M.esc(m.id) + '"' +
          (m.available && account.card_verified && !account.blocked ? '' : ' disabled') + '>Start</button></td></tr>';
      });
      $('clSession').innerHTML = '<div class="pub-scroll"><table class="pub-table cl-machines"><thead><tr><th>Machine</th><th>Price</th><th></th></tr></thead><tbody>' +
        rows.join('') + '</tbody></table></div>';
      return;
    }
    $('clSession').innerHTML = live.map(function (s) {
      var m = machine(s.machine);
      var running = s.state === 'running';
      var opts = machines.filter(function (x) { return x.id !== s.machine && x.available; })
        .map(function (x) { return '<option value="' + M.esc(x.id) + '">' + M.esc(x.label) + ' - ' + usd(x.price_cents_h) + ' / h</option>'; }).join('');
      var used = s.ready_at ? mins(s.ready_at, null) : 0;
      return '<div class="cl-live ' + (running ? '' : 'wait') + '">' +
        '<div class="row"><div class="grow"><div class="nm">' + M.esc(m ? m.label : s.machine) + (s.mode === 'job' ? ' (jobs)' : '') + '</div>' +
        '<div class="meta">' + M.esc(STATE_TEXT[s.state] || s.state) + (s.ready_at ? ' ' + duration(used) + ' so far, ' + usd(s.billed_cents) + ' billed.' : '') + '</div>' +
        (s.wait_for ? '<div class="meta">Opens your files once the previous machine has saved them.</div>' : '') + '</div>' +
        (running && s.mode !== 'job' ? '<button class="btn btn-primary btn-sm" type="button" data-open="' + s.id + '">Open</button>' : '') +
        (running && opts ? '<select data-switch-to="' + s.id + '" aria-label="Switch to">' + opts + '</select><button class="btn btn-sm" type="button" data-switch="' + s.id + '">Switch</button>' : '') +
        (s.state !== 'stopping' ? '<button class="btn btn-sm" type="button" data-stop="' + s.id + '">Stop</button>' : '') +
        '</div></div>';
    }).join('');
  }

  /* ---------- files ---------- */
  async function loadFiles() {
    var items = [];
    try { items = (await M.api('/cloud/files')).items || []; } catch (e) { $('clFiles').innerHTML = '<div class="pub-empty">' + M.esc(e.message) + '</div>'; return; }
    items = items.filter(function (f) { return f.path.indexOf('jobs/') !== 0; });
    if (!items.length) { $('clFiles').innerHTML = '<div class="pub-empty">No files yet. Upload data here, or save into the Cloud folder from a machine.</div>'; return; }
    $('clFiles').innerHTML = '<div class="pub-scroll"><table class="pub-table"><thead><tr><th>File</th><th>Size</th><th>Changed</th><th></th></tr></thead><tbody>' +
      items.map(function (f) {
        return '<tr><td class="mono">' + M.esc(f.path) + '</td><td class="mono">' + M.size(f.size) + '</td><td class="mono">' + M.date(f.updated_at) + '</td>' +
          '<td class="act"><button class="btn btn-sm" type="button" data-dl="' + M.esc(f.path) + '">Download</button> ' +
          '<button class="btn btn-sm" type="button" data-rm="' + M.esc(f.path) + '">Delete</button></td></tr>';
      }).join('') + '</tbody></table></div>';
  }

  async function download(path) {
    status('Downloading ' + path + '...');
    var r = await fetch('/api/cloud/files/get?path=' + encodeURIComponent(path), { headers: await M.headers() });
    if (!r.ok) { status('Download failed (' + r.status + ').', true); return; }
    var blob = await r.blob();
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = path.split('/').pop();
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(function () { URL.revokeObjectURL(a.href); }, 10000);
    status('');
  }

  /* Files up to 90 MB go in one request. Bigger files go in parts
     of 32 MB, because one request to the site is limited to 100 MB. */
  async function upload(file) {
    var path = file.name;
    var h = await M.headers({ 'content-type': 'application/octet-stream' });
    if (file.size <= 90 * 1024 * 1024) {
      var r = await fetch('/api/cloud/files/put?path=' + encodeURIComponent(path), { method: 'PUT', headers: h, body: file });
      if (!r.ok) throw new Error((await r.json().catch(function () { return {}; })).error || ('upload failed (' + r.status + ')'));
      return;
    }
    var st = await M.api('/cloud/files/upload/start', { method: 'POST', body: { path: path, size: file.size } });
    var size = st.part_size, parts = [];
    try {
      for (var i = 0, n = 1; i < file.size; i += size, n++) {
        status('Uploading ' + path + ': ' + Math.round(i * 100 / file.size) + ' %');
        var pr = await fetch('/api/cloud/files/upload/part?path=' + encodeURIComponent(path) + '&upload_id=' + encodeURIComponent(st.upload_id) + '&n=' + n,
                             { method: 'PUT', headers: h, body: file.slice(i, i + size) });
        var pj = await pr.json().catch(function () { return {}; });
        if (!pr.ok) throw new Error(pj.error || ('part ' + n + ' failed'));
        parts.push(pj.part);
      }
      await M.api('/cloud/files/upload/complete', { method: 'POST', body: { path: path, upload_id: st.upload_id, parts: parts } });
    } catch (e) {
      M.api('/cloud/files/upload/abort', { method: 'POST', body: { path: path, upload_id: st.upload_id } }).catch(function () {});
      throw e;
    }
  }

  /* ---------- jobs, history, devices ---------- */
  var JOB = { uploading: ['Uploading', 'tag-wait'], queued: ['Queued', 'tag-wait'], running: ['Running', 'tag-wait'],
              done: ['Done', 'tag-ok'], failed: ['Failed', 'tag-red'], cancelled: ['Cancelled', 'tag-wait'] };
  async function loadJobs() {
    var items = [];
    try { items = (await M.api('/cloud/jobs')).items || []; } catch (e) { return; }
    if (!items.length) { $('clJobs').innerHTML = '<div class="pub-empty">No jobs yet.</div>'; return; }
    $('clJobs').innerHTML = '<div class="pub-scroll"><table class="pub-table"><thead><tr><th>Workflow</th><th>Machine</th><th>State</th><th>Started</th><th></th></tr></thead><tbody>' +
      items.map(function (j) {
        var s = JOB[j.state] || [j.state, 'tag-wait'];
        var prog = j.state === 'running' ? '<div class="cl-bar"><i style="width:' + Math.round(j.progress * 100) + '%"></i></div>' : '';
        return '<tr><td class="nm">' + M.esc(j.name) + (j.error ? '<div class="pub-note pub-bad">' + M.esc(j.error) + '</div>' : '') + '</td>' +
          '<td>' + M.esc(label(j.machine)) + '</td><td><span class="tag ' + s[1] + '">' + s[0] + '</span>' + prog + '</td>' +
          '<td class="mono">' + M.date(j.started_at || j.created_at) + '</td><td class="act">' +
          (j.result_path ? '<button class="btn btn-sm" type="button" data-dl="' + M.esc(j.result_path) + '">Results</button> ' : '') +
          (['queued', 'running', 'uploading'].indexOf(j.state) >= 0 ? '<button class="btn btn-sm" type="button" data-cancel="' + j.id + '">Cancel</button>' : '') +
          '</td></tr>';
      }).join('') + '</tbody></table></div>';
  }

  var KIND = { purchase: 'Credit pack', plan: 'Cloud Plus', gift: 'Bonus', usage: 'Machine', storage: 'Storage',
               refund: 'Refund', expiry: 'Expired credit', correction: 'Correction' };
  async function loadLedger() {
    var items = [];
    try { items = (await M.api('/cloud/ledger')).items || []; } catch (e) { return; }
    items = items.filter(function (x) { return x.amount !== 0; });
    if (!items.length) { $('clLedger').innerHTML = '<div class="pub-empty">Nothing yet.</div>'; return; }
    $('clLedger').innerHTML = '<div class="pub-scroll"><table class="pub-table"><thead><tr><th>Date</th><th>What</th><th>Detail</th><th>Amount</th></tr></thead><tbody>' +
      items.map(function (x) {
        return '<tr><td class="mono">' + M.esc(String(x.created_at).slice(0, 16)) + '</td><td>' + M.esc(KIND[x.kind] || x.kind) + '</td>' +
          '<td>' + M.esc(x.note) + '</td><td class="mono">' + (x.amount > 0 ? '+' : '') + usd(x.amount) + '</td></tr>';
      }).join('') + '</tbody></table></div>';
  }

  async function loadDevices() {
    var items = [];
    try { items = (await M.api('/tokens')).items || []; } catch (e) { return; }
    items = items.filter(function (t) { return !t.revoked && (t.scopes || []).indexOf('cloud') >= 0; });
    $('clDevices').innerHTML = items.length ? '<table class="pub-table" style="margin-bottom:0"><tbody>' + items.map(function (t) {
      return '<tr><td>' + M.esc(t.name) + '</td><td class="mono">Last used ' + M.date(t.last_used) + '</td>' +
        '<td class="act"><button class="btn btn-sm" type="button" data-unlink="' + M.esc(t.id) + '">Remove</button></td></tr>';
    }).join('') + '</tbody></table>' : '<div class="pub-note" style="margin-top:0">No computer is linked.</div>';
  }

  /* ---------- refresh ---------- */
  async function refresh() {
    try { account = await M.api('/cloud/account'); } catch (e) { status(e.message, true); return; }
    drawAccount();
    clearTimeout(pollTimer);
    var live = account.sessions || [];
    var busy = live.some(function (s) { return s.state !== 'running'; });
    if (live.length) pollTimer = setTimeout(function () { refresh(); loadJobs(); }, busy ? 4000 : 15000);
  }

  async function act(fn) {
    try { status(''); await fn(); } catch (e) { status(e.message, true); }
  }

  document.addEventListener('click', function (ev) {
    var t = ev.target.closest('button');
    if (!t) return;
    var d = t.dataset;
    if (d.pack) act(async function () {
      t.disabled = true;
      var r = await M.api('/cloud/checkout', { method: 'POST', body: { pack: d.pack } });
      location.href = r.url;
    });
    else if (t.id === 'clPlanGo') act(async function () {
      var r = await M.api('/cloud/plan', { method: 'POST', body: { action: 'subscribe' } });
      location.href = r.url;
    });
    else if (t.id === 'clPlanCancel') act(async function () {
      var r = await M.api('/cloud/plan', { method: 'POST', body: { action: 'cancel' } });
      status(r.message); refresh();
    });
    else if (d.start) act(async function () {
      t.disabled = true;
      var r = await M.api('/cloud/sessions', { method: 'POST', body: { machine: d.start, mode: 'browser' } });
      location.href = '/cloud/session/?id=' + encodeURIComponent(r.session.id);
    });
    else if (d.open) act(async function () {
      var r = await M.api('/cloud/sessions/' + d.open + '/connect', { method: 'POST', body: {} });
      window.open(r.url, '_blank', 'noopener');
    });
    else if (d.switch) act(async function () {
      var sel = document.querySelector('[data-switch-to="' + d.switch + '"]');
      t.disabled = true;
      var r = await M.api('/cloud/sessions/' + d.switch + '/switch', { method: 'POST', body: { machine: sel.value } });
      location.href = '/cloud/session/?id=' + encodeURIComponent(r.session.id);
    });
    else if (d.stop) act(async function () {
      t.disabled = true;
      await M.api('/cloud/sessions/' + d.stop + '/stop', { method: 'POST', body: {} });
      refresh();
    });
    else if (d.dl) act(function () { return download(d.dl); });
    else if (d.rm) act(async function () {
      await M.api('/cloud/files?path=' + encodeURIComponent(d.rm), { method: 'DELETE' });
      loadFiles(); refresh();
    });
    else if (d.cancel) act(async function () {
      await M.api('/cloud/jobs/' + d.cancel + '/cancel', { method: 'POST', body: {} });
      loadJobs();
    });
    else if (d.unlink) act(async function () {
      await M.api('/tokens/' + encodeURIComponent(d.unlink), { method: 'DELETE' });
      loadDevices();
    });
  });

  $('clIdle').addEventListener('change', function () {
    act(async function () {
      account = await M.api('/cloud/account', { method: 'PATCH', body: { idle_minutes: parseInt($('clIdle').value, 10) } });
      drawAccount();
      status('Saved.');
    });
  });

  $('clUpload').addEventListener('change', function () {
    var files = Array.prototype.slice.call($('clUpload').files || []);
    act(async function () {
      for (var i = 0; i < files.length; i++) { status('Uploading ' + files[i].name + '...'); await upload(files[i]); }
      $('clUpload').value = '';
      status(files.length + ' file' + (files.length > 1 ? 's' : '') + ' uploaded.');
      loadFiles(); refresh();
    });
  });

  $('clSignIn').addEventListener('click', M.requireSignIn);

  var q = new URLSearchParams(location.search);
  if (q.get('paid')) banner('<b>Payment received.</b> The credit appears in your balance within a minute.', 'ok');
  if (q.get('mock_checkout')) banner('<b>Test mode.</b> No payment provider is connected on this server, so nothing was charged.', 'warn');

  loadPublic().then(function () {
    M.onClerk(function () {
      var signed = !!M.user();
      $('clGate').hidden = signed;
      $('clApp').hidden = !signed;
      if (!signed || started) return;
      started = true;
      refresh(); loadFiles(); loadJobs(); loadLedger(); loadDevices();
      // After a payment, the credit arrives with the webhook: look again.
      if (q.get('paid')) setTimeout(function () { refresh(); loadLedger(); }, 8000);
    });
  });
})();
