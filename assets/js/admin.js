/* ============================================================
   admin.js — la file de relecture

   Visible uniquement pour les comptes listes dans ADMIN_IDS.
   Le controle qui compte est cote serveur : cette page se
   contente de ne pas afficher ce que l'API refuserait.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var list = document.getElementById('admList');
  if (!list) return;

  var state = 'pending';

  function detail(it) {
    var rows = [
      ['identifiant', it.unique_id || (it.publisher + '.' + it.slug)],
      ['type', it.kind],
      ['version', it.version],
      ['auteur', (it.display_name || it.author_name) + ' — ' + it.author_id],
      ['resume', it.summary],
      ['licence', it.license],
      ['version mini', it.min_app],
      ['plateformes', (it.platforms || []).join(', ')],
      ['dependances', (it.dependencies || []).join(', ') || '—'],
      ['fichier', (it.file_name || '') + ' — ' + M.size(it.file_size)],
      ['sha256', it.sha256 || '—'],
      ['depot', it.repo_url || '—'],
      ['accueil', it.homepage || '—'],
      ['soumis le', M.date(it.submitted_at)],
    ].map(function (r) {
      return '<dt>' + M.esc(r[0]) + '</dt><dd>' + M.esc(r[1] || '—') + '</dd>';
    }).join('');

    return '<div class="adm-detail">' +
      '<dl>' + rows + '</dl>' +
      '<div style="margin-top:16px">' +
        '<div style="font-family:var(--mono);font-size:11px;letter-spacing:.12em;text-transform:uppercase;color:var(--ink-4);margin-bottom:8px">Description soumise</div>' +
        '<div class="mk-content" style="font-size:13.5px">' + M.md(it.readme || it.description || '—') + '</div>' +
      '</div>' +
      '<input class="adm-note" placeholder="Motif, transmis a l\'auteur en cas de refus…" />' +
      '<div style="display:flex;gap:8px;margin-top:12px">' +
        '<a class="btn btn-secondary" href="' + M.esc(it.url || '#') + '" download>Telecharger le paquet</a>' +
        '<a class="btn btn-secondary" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">Voir la fiche</a>' +
      '</div>' +
    '</div>';
  }

  function item(it) {
    var acts = state === 'pending'
      ? '<button class="btn btn-primary" data-act="approve">Approuver</button>' +
        '<button class="btn btn-secondary" data-act="reject">Refuser</button>'
      : '<button class="btn btn-secondary" data-act="requeue">Remettre en attente</button>' +
        (state === 'approved' ? '<button class="btn btn-secondary" data-act="reject">Retirer</button>' : '');

    return '<article class="adm-item" data-id="' + M.esc(it.id) + '">' +
      '<div class="adm-item-head">' +
        M.icon(it, 'adm-thumb') +
        '<div>' +
          '<div class="adm-title">' + M.esc(it.name) + ' ' + M.badge(it.approved) + '</div>' +
          '<div class="adm-sub">' + M.esc(it.kind) + ' · v' + M.esc(it.version) + ' · ' +
            M.esc(it.display_name || it.author_name) + ' · ' + M.date(it.submitted_at) + '</div>' +
        '</div>' +
        '<div class="adm-acts">' +
          '<button class="btn btn-secondary" data-act="toggle">Examiner</button>' + acts +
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
      alert(e.message);
    }
  }

  async function load() {
    list.innerHTML = '<div class="mk-loading">Chargement…</div>';
    try {
      var r = await M.api('/admin/queue?state=' + state);
      var c = r.counts || {};
      document.querySelectorAll('.adm-tab').forEach(function (t) {
        var k = t.getAttribute('data-state');
        t.querySelector('.n').textContent = c[k] != null ? c[k] : 0;
      });

      var items = r.items || [];
      list.innerHTML = items.length
        ? items.map(item).join('')
        : '<div class="cat-empty"><b>Rien ici.</b><span>' +
          (state === 'pending' ? 'Aucune publication n\'attend de relecture.'
                               : 'Aucune entree dans cet etat.') + '</span></div>';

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
        ? '<div class="cat-empty"><b>Reserve aux administrateurs.</b>' +
          '<span>Ce compte n\'est pas dans la liste de moderation.</span>' +
          '<a class="btn btn-secondary" href="/extensions/">Retour au marketplace</a></div>'
        : '<div class="cat-empty cat-err"><b>La file ne repond pas.</b>' +
          '<button class="btn btn-secondary" onclick="location.reload()">Reessayer</button></div>';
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

  M.onClerk(function () {
    if (!M.user()) {
      list.innerHTML = '<div class="cat-empty"><b>Connexion requise.</b>' +
        '<button class="btn btn-primary" onclick="Clerk.openSignIn()">Se connecter</button></div>';
      return;
    }
    load();
  });
})();
