/* ============================================================
   admin.js - la file de relecture

   Visible uniquement pour les comptes listes dans ADMIN_IDS.
   Le controle qui compte est cote serveur : cette page se
   contente de ne pas afficher ce que l'API rejectedrait.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var list = document.getElementById('admList');
  if (!list) return;

  var state = 'pending';

  /* Le rapport d'analyse statique, produit a la publication.
     C'est ce que le relecteur lit avant d'ouvrir le code. */
  function scanBlock(it) {
    var rep = it.scan_report && typeof it.scan_report === 'object' ? it.scan_report : null;
    var verdict = it.scan_status || 'pending';
    var head = '<div style="display:flex;align-items:center;gap:10px;margin:16px 0 8px">' +
      '<span style="font-family:var(--mono);font-size:11px;letter-spacing:.12em;text-transform:uppercase;color:var(--ink-4)">Static analysis</span>' +
      '<span class="scan-verdict ' + M.esc(verdict) + '">' + M.esc(verdict) + '</span></div>';
    if (!rep || !rep.findings) {
      return head + '<div style="font-size:13px;color:var(--ink-3)">' +
        (verdict === 'pending'
          ? 'Not scanned. Run <code>python3 tools/scan_package.py &lt;file&gt; --json</code> and post the result to /api/admin/scan/' + M.esc(it.id) + '.'
          : 'No report stored.') + '</div>';
    }
    var f = rep.findings.slice(0, 40);
    if (!f.length) return head + '<div style="font-size:13px;color:#2e7d32">Nothing flagged.</div>';
    return head + '<div style="border:1px solid var(--line);border-radius:3px;padding:10px 12px;background:var(--bg-soft)">' +
      f.map(function (x) {
        return '<div class="scan-find">' +
          '<span class="scan-sev ' + M.esc(x.severity) + '">' + M.esc(x.severity) + '</span>' +
          '<div><span class="scan-where">' + M.esc(x.file) + ':' + x.line + '</span><br />' +
          M.esc(x.message) + '</div></div>';
      }).join('') +
      (rep.findings.length > 40 ? '<div style="font-size:12px;color:var(--ink-4);padding-top:8px">' +
        (rep.findings.length - 40) + ' more not shown.</div>' : '') +
      '</div>';
  }

  function detail(it) {
    var rows = [
      ['identifier', it.unique_id || (it.publisher + '.' + it.slug)],
      ['type', it.kind],
      ['version', it.version],
      ['auteur', (it.display_name || it.author_name) + ' - ' + it.author_id],
      ['resume', it.summary],
      ['licence', it.license],
      ['version mini', it.min_app],
      ['plateformes', (it.platforms || []).join(', ')],
      ['dependances', (it.dependencies || []).join(', ') || '-'],
      ['fichier', (it.file_name || '') + ' - ' + M.size(it.file_size)],
      ['sha256', it.sha256 || '-'],
      ['depot', it.repo_url || '-'],
      ['accueil', it.homepage || '-'],
      ['soumis le', M.date(it.submitted_at)],
    ].map(function (r) {
      return '<dt>' + M.esc(r[0]) + '</dt><dd>' + M.esc(r[1] || '-') + '</dd>';
    }).join('');

    return '<div class="adm-detail">' +
      '<dl>' + rows + '</dl>' +
      '<div style="margin-top:16px">' +
        '<div style="font-family:var(--mono);font-size:11px;letter-spacing:.12em;text-transform:uppercase;color:var(--ink-4);margin-bottom:8px">Submitted description</div>' +
        '<div class="mk-content" style="font-size:13.5px">' + M.md(it.readme || it.description || '-') + '</div>' +
      '</div>' +
      '<input class="adm-note" placeholder="Motif, transmis a l\'auteur en cas de refus…" />' +
      '<div style="display:flex;gap:8px;margin-top:12px">' +
        '<a class="btn btn-secondary" href="' + M.esc(it.url || '#') + '" download>Download le paquet</a>' +
        '<a class="btn btn-secondary" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">View la fiche</a>' +
      '</div>' +
    '</div>';
  }

  function item(it) {
    var acts = state === 'pending'
      ? '<button class="btn btn-primary" data-act="approve">Approvedr</button>' +
        '<button class="btn btn-secondary" data-act="reject">Rejectedr</button>'
      : '<button class="btn btn-secondary" data-act="requeue">Send back to pending</button>' +
        (state === 'approved' ? '<button class="btn btn-secondary" data-act="reject">Remove</button>' : '');

    return '<article class="adm-item" data-id="' + M.esc(it.id) + '">' +
      '<div class="adm-item-head">' +
        M.icon(it, 'adm-thumb') +
        '<div>' +
          '<div class="adm-title">' + M.esc(it.name) + ' ' + M.badge(it.approved) + '</div>' +
          '<div class="adm-sub">' + M.esc(it.kind) + ' / v' + M.esc(it.version) + ' / ' +
            M.esc(it.display_name || it.author_name) + ' / ' + M.date(it.submitted_at) + '</div>' +
        '</div>' +
        '<div class="adm-acts">' +
          '<button class="btn btn-secondary" data-act="toggle">Review</button>' +
          '<button class="btn btn-secondary" data-edit="' + M.esc(it.id) + '">Edit</button>' + acts +
        '</div>' +
      '</div>' + detail(it) +
    '</article>';
  }

  async function decide(el, id, decision) {
    var note = el.querySelector('.adm-note');
    if (decision === 'reject' && !(note.value || '').trim()) {
      note.focus();
      note.style.borderColor = '#c0392b';
      el.classList.add('open');
      return;
    }
    el.style.opacity = '.5';
    try {
      await M.api('/admin/review/' + encodeURIComponent(id),
                  { method: 'POST', body: { decision: decision, note: note.value } });
      load();
    } catch (e) {
      el.style.opacity = '1';
      (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message));
    }
  }

  /* ---------- signalements ---------- */
  async function loadReports() {
    if (window.Skeleton) Skeleton.rows(list, 4);
    else list.innerHTML = '<div class="mk-loading">Loading…</div>';
    try {
      var r = await M.api('/admin/reports?state=open');
      var items = r.items || [];
      document.querySelector('.adm-tab[data-state="reports"] .n').textContent = items.length;
      list.innerHTML = items.length ? items.map(function (rp) {
        return '<article class="adm-item" data-report="' + M.esc(rp.id) + '">' +
          '<div class="adm-item-head">' +
            '<div class="adm-thumb"><span class="ph">!</span></div>' +
            '<div><div class="adm-title">' + M.esc(rp.item_name || rp.item_id) +
              ' <span class="mk-deprecated">' + M.esc(rp.reason) + '</span></div>' +
              '<div class="adm-sub">' + M.esc(rp.item_kind || '') + ' / reported ' + M.date(rp.created_at) + '</div>' +
              (rp.detail ? '<div style="font-size:13.5px;color:var(--ink-2);margin-top:8px;max-width:70ch">' +
                M.esc(rp.detail) + '</div>' : '') +
            '</div>' +
            '<div class="adm-acts">' +
              '<a class="btn btn-secondary" href="/extensions/item/?id=' + encodeURIComponent(rp.item_id) + '">Open</a>' +
              '<button class="btn btn-primary" data-rep="resolved">Resolve</button>' +
              '<button class="btn btn-secondary" data-rep="dismissed">Dismiss</button>' +
            '</div>' +
          '</div></article>';
      }).join('') : '<div class="cat-empty"><b>No open reports.</b></div>';

      list.querySelectorAll('[data-rep]').forEach(function (b) {
        b.addEventListener('click', async function () {
          var el = b.closest('[data-report]');
          var note = prompt('Resolution note (optional)') || '';
          try {
            await M.api('/admin/reports/' + encodeURIComponent(el.getAttribute('data-report')),
                        { method: 'POST', body: { state: b.getAttribute('data-rep'), resolution: note } });
            loadReports();
          } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
        });
      });
    } catch (e) {
      list.innerHTML = '<div class="cat-empty cat-err"><b>Reports unavailable.</b></div>';
    }
  }

  /* ---------- journal d'audit ---------- */
  async function loadLog() {
    if (window.Skeleton) Skeleton.rows(list, 4);
    else list.innerHTML = '<div class="mk-loading">Loading…</div>';
    try {
      var r = await M.api('/admin/log');
      var items = r.items || [];
      list.innerHTML = items.length
        ? '<table class="spec"><thead><tr><th>When</th><th>Action</th><th>Target</th><th>Actor</th><th>Note</th></tr></thead><tbody>' +
          items.map(function (l) {
            return '<tr><td style="white-space:nowrap">' + M.date(l.at) + '</td>' +
              '<td><code>' + M.esc(l.action) + '</code></td>' +
              '<td><a class="link" href="/extensions/item/?id=' + encodeURIComponent(l.target) + '">' +
                M.esc(String(l.target).slice(0, 8)) + '</a></td>' +
              '<td style="font-family:var(--mono);font-size:11px">' + M.esc(String(l.actor_id).slice(0, 14)) + '</td>' +
              '<td>' + M.esc(l.note || '') + '</td></tr>';
          }).join('') + '</tbody></table>'
        : '<div class="cat-empty"><b>Nothing logged yet.</b></div>';
    } catch (e) {
      list.innerHTML = '<div class="cat-empty cat-err"><b>Log unavailable.</b></div>';
    }
  }

  /* ---------- erreurs ---------- */
  async function loadErrors() {
    if (window.Skeleton) Skeleton.rows(list, 4);
    else list.innerHTML = '<div class="mk-loading">Loading…</div>';
    try {
      var r = await M.api('/errors?sort=count');
      var items = r.items || [];
      var t = r.totals || {};
      document.querySelector('.adm-tab[data-state="errors"] .n').textContent = t.open || 0;

      list.innerHTML =
        '<div class="val-banner ' + (items.length ? 'bad' : 'ok') + '" style="margin-bottom:18px">' +
          '<div class="val-big">' + (t.open || 0) + '</div>' +
          '<div><b>' + (items.length ? 'Open error groups' : 'No open errors') + '</b>' +
          '<div class="small">' + M.n(t.occurrences || 0) + ' occurrences in total. ' +
          'Identical errors are counted, not duplicated.</div></div></div>' +
        (items.length ? items.map(function (e) {
          return '<article class="adm-item" data-err="' + M.esc(e.id) + '">' +
            '<div class="adm-item-head">' +
              '<div class="adm-thumb"><span class="ph">' + (e.count > 9 ? '!' : e.count) + '</span></div>' +
              '<div><div class="adm-title">' + M.esc(e.message) + '</div>' +
                '<div class="adm-sub">' + M.esc(e.side) + ' / ' + M.esc(e.kind) + ' / ' +
                  M.esc(e.page || '-') + ' / ' + M.esc(e.ua_family || '') +
                  ' / ' + e.count + '&times; / last ' + M.date(e.at) + '</div>' +
                (e.stack ? '<pre style="margin-top:10px;font-size:11px;color:var(--ink-3);' +
                  'white-space:pre-wrap;max-height:120px;overflow:auto">' +
                  M.esc(e.stack.slice(0, 900)) + '</pre>' : '') +
              '</div>' +
              '<div class="adm-acts"><button class="btn btn-secondary" data-fixed="' +
                M.esc(e.id) + '">Mark fixed</button></div>' +
            '</div></article>';
        }).join('') : '<div class="cat-empty"><b>Nothing is failing.</b>' +
          '<span>Client and worker errors would appear here.</span></div>');

      list.querySelectorAll('[data-fixed]').forEach(function (b) {
        b.addEventListener('click', async function () {
          try {
            await M.api('/errors/' + encodeURIComponent(b.getAttribute('data-fixed')),
                        { method: 'PATCH', body: { resolved: true } });
            loadErrors();
          } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
        });
      });
    } catch (e) {
      list.innerHTML = '<div class="cat-empty cat-err"><b>Error log unavailable.</b></div>';
    }
  }

  /* ---------- toutes les entrees, editables ----------
     La file de relecture ne montre qu'un etat a la fois. Ici on
     atteint n'importe quelle entree, approuvee ou non, pour la
     corriger. C'est ce qui manquait : l'API l'autorisait deja,
     rien ne permettait de le faire. */
  async function loadAll(q) {
    var bar = document.getElementById('admSearch');
    if (bar) bar.style.display = '';
    if (window.Skeleton) Skeleton.rows(list, 6);
    try {
      var r = await M.api('/catalog?mine=1&all=1&limit=300&sort=recent' +
                          (q ? '&q=' + encodeURIComponent(q) : ''));
      var items = r.items || [];
      document.querySelector('.adm-tab[data-state="all"] .n').textContent = items.length;

      list.innerHTML = items.length ? items.map(function (it) {
        return '<article class="adm-item" data-id="' + M.esc(it.id) + '">' +
          '<div class="adm-item-head">' +
            M.icon(it, 'adm-thumb') +
            '<div><div class="adm-title">' + M.esc(it.name) + ' ' + M.badge(it.approved) +
              (it.visibility && it.visibility !== 'public'
                ? ' <span class="mk-vis ' + M.esc(it.visibility) + '">' + M.esc(it.visibility) + '</span>' : '') +
              (it.deprecated ? ' <span class="mk-deprecated">deprecated</span>' : '') +
            '</div>' +
            '<div class="adm-sub">' + M.esc(it.kind) + ' / v' + M.esc(it.version) + ' / ' +
              M.esc(it.display_name || it.author_name) + ' / ' + M.n(it.downloads) + ' installs' +
              (it.report_count ? ' / <span style="color:#a3341f">' + it.report_count + ' reports</span>' : '') +
            '</div></div>' +
            '<div class="adm-acts">' +
              '<button class="btn btn-primary" data-edit="' + M.esc(it.id) + '">Edit</button>' +
              '<a class="btn btn-secondary" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">View</a>' +
              '<button class="btn btn-secondary danger" data-del="' + M.esc(it.id) + '">Delete</button>' +
            '</div>' +
          '</div></article>';
      }).join('') : '<div class="cat-empty"><b>Nothing published yet.</b></div>';

      bindEdit();
      list.querySelectorAll('[data-del]').forEach(function (b) {
        b.addEventListener('click', async function () {
          if (!confirm('Delete this entry permanently? The file goes too.')) return;
          try {
            await M.api('/catalog/' + encodeURIComponent(b.getAttribute('data-del')), { method: 'DELETE' });
            Toast.ok('Deleted'); loadAll(q);
          } catch (e) { Toast.error('Could not delete', { detail: e.message }); }
        });
      });
    } catch (e) {
      list.innerHTML = '<div class="cat-empty cat-err"><b>Could not load the catalogue.</b></div>';
    }
  }

  function bindEdit() {
    list.querySelectorAll('[data-edit]').forEach(function (b) {
      b.addEventListener('click', function (e) {
        e.stopPropagation();
        if (window.ItemEditor) {
          ItemEditor.open(b.getAttribute('data-edit'), function () { load(); });
        }
      });
    });
  }

  async function load() {
    var bar = document.getElementById('admSearch');
    if (bar) bar.style.display = state === 'all' ? '' : 'none';
    if (state === 'all') return loadAll(document.getElementById('admQ') ?
                                        document.getElementById('admQ').value.trim() : '');
    if (state === 'errors') return loadErrors();
    if (state === 'reports') return loadReports();
    if (state === 'log') return loadLog();
    if (window.Skeleton) Skeleton.rows(list, 4);
    else list.innerHTML = '<div class="mk-loading">Loading…</div>';
    try {
      var r = await M.api('/admin/queue?state=' + state);
      var c = r.counts || {};
      document.querySelectorAll('.adm-tab').forEach(function (t) {
        var k = t.getAttribute('data-state');
        if (c[k] != null) t.querySelector('.n').textContent = c[k];
      });

      var items = r.items || [];
      list.innerHTML = items.length
        ? items.map(item).join('')
        : '<div class="cat-empty"><b>Nothing here.</b><span>' +
          (state === 'pending' ? 'Aucune publication n\'attend de relecture.'
                               : 'No entry in this state.') + '</span></div>';

      bindEdit();
      list.querySelectorAll('.adm-item').forEach(function (el) {
        el.querySelectorAll('[data-act]').forEach(function (b) {
          b.addEventListener('click', function () {
            var act = b.getAttribute('data-act');
            if (act === 'toggle') { el.classList.toggle('open'); return; }
            decide(el, el.getAttribute('data-id'), act);
          });
        });
      });
    } catch (e) {
      list.innerHTML = e.status === 403
        ? '<div class="cat-empty"><b>Administrators only.</b>' +
          '<span>Ce compte n\'est pas dans la liste de moderation.</span>' +
          '<a class="btn btn-secondary" href="/extensions/">Back to the marketplace</a></div>'
        : '<div class="cat-empty cat-err"><b>The queue is not answering.</b>' +
          '<button class="btn btn-secondary" onclick="location.reload()">Try again</button></div>';
    }
  }

  document.querySelectorAll('.adm-tab').forEach(function (t) {
    t.addEventListener('click', function () {
      document.querySelectorAll('.adm-tab').forEach(function (x) { x.classList.remove('active'); });
      t.classList.add('active');
      state = t.getAttribute('data-state');
      load();
    });
  });

  var adminQ = document.getElementById('admQ');
  if (adminQ) {
    var t = null;
    adminQ.addEventListener('input', function () {
      clearTimeout(t);
      t = setTimeout(function () { if (state === 'all') loadAll(adminQ.value.trim()); }, 260);
    });
  }

  M.onClerk(function () {
    if (!M.user()) {
      list.innerHTML = '<div class="cat-empty"><b>Sign-in required.</b>' +
        '<button class="btn btn-primary" onclick="Clerk.openSignIn()">Sign in</button></div>';
      return;
    }
    load();
  });
})();
