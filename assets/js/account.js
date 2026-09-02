/* ============================================================
   account.js - le tableau de bord du compte

   Branche pour de vrai : mes cards, mes workflows, mes
   extensions, mes modeles, mes habillages, le profil publisher
   et les notifications. Tout vient de l'API ; ce qui n'existe
   pas se dit vide au lieu de rester en chargement.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var body = document.getElementById('accBody');
  if (!body) return;

  var KINDS = { card: 'card', workflow: 'workflow', extension: 'extension',
                model: 'model', skin: 'habillage' };
  var mine = [];
  var me = null;
  var tab = 'overview';

  function gate(msg) {
    body.innerHTML = '<div class="cat-empty"><b>' + msg + '</b>' +
      '<button class="btn btn-primary" onclick="Clerk.openSignIn()">Sign in</button></div>';
  }

  function itemRow(it) {
    var kind = KINDS[it.kind] || it.kind;
    return '<div class="acc-item">' +
      M.icon(it, 'acc-thumb') +
      '<div>' +
        '<div class="acc-item-name">' +
          '<a href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' + M.esc(it.name) + '</a>' +
          M.badge(it.approved) +
          (it.visibility && it.visibility !== 'public'
            ? ' <span class="mk-vis ' + M.esc(it.visibility) + '">' + M.esc(it.visibility) + '</span>' : '') +
          (it.deprecated ? ' <span class="mk-deprecated">deprecated</span>' : '') +
        '</div>' +
        '<div class="acc-item-sub">' + M.esc(kind) + ' / v' + M.esc(it.version) + ' / ' +
          M.n(it.downloads) + ' installs / ' + M.size(it.file_size) +
          ' / updated ' + M.date(it.updated_at) +
          (it.approved === -1 && it.review_note
            ? ' / <span style="color:#a3341f">' + M.esc(it.review_note) + '</span>' : '') +
        '</div>' +
      '</div>' +
      '<div class="acc-item-acts">' +
        '<a class="btn btn-secondary" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">View</a>' +
        '<select class="btn btn-secondary" data-vis="' + M.esc(it.id) + '" style="padding:5px 8px">' +
          ['public', 'unlisted', 'draft'].map(function (v) {
            return '<option value="' + v + '"' + (it.visibility === v ? ' selected' : '') + '>' + v + '</option>';
          }).join('') + '</select>' +
        '<button class="btn btn-secondary" data-dep="' + M.esc(it.id) + '">' +
          (it.deprecated ? 'Undeprecate' : 'Deprecate') + '</button>' +
        '<button class="btn btn-secondary" data-del="' + M.esc(it.id) + '">Delete</button>' +
      '</div>' +
    '</div>';
  }

  function bindDelete() {
    body.querySelectorAll('[data-vis]').forEach(function (sel) {
      sel.addEventListener('change', async function () {
        try {
          await M.api('/catalog/' + encodeURIComponent(sel.getAttribute('data-vis')),
                      { method: 'PATCH', body: { visibility: sel.value } });
          await load();
        } catch (e) { alert(e.message); }
      });
    });
    body.querySelectorAll('[data-dep]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var on = b.textContent.trim() === 'Deprecate';
        var note = on ? (prompt('Why is this deprecated? (shown to users)') || '') : '';
        if (on && note === null) return;
        try {
          await M.api('/catalog/' + encodeURIComponent(b.getAttribute('data-dep')),
                      { method: 'PATCH', body: { deprecated: on, deprecated_note: note } });
          await load();
        } catch (e) { alert(e.message); }
      });
    });
    body.querySelectorAll('[data-del]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var id = b.getAttribute('data-del');
        if (!confirm('Delete definitivement cette publication ? Le fichier est efface aussi.')) return;
        b.disabled = true;
        try { await M.api('/catalog/' + encodeURIComponent(id), { method: 'DELETE' }); await load(); }
        catch (e) { b.disabled = false; alert(e.message); }
      });
    });
  }

  function renderList(kind) {
    var items = mine.filter(function (x) { return x.kind === kind; });
    if (!items.length) {
      body.innerHTML = '<div class="cat-empty">' +
        '<b>Tu n\'as encore rien publie dans cette categorie.</b>' +
        '<span>Une publication passe en relecture avant d\'apparaitre dans le marketplace.</span>' +
        '<a class="btn btn-primary" href="/publish/">Publish</a></div>';
      return;
    }
    body.innerHTML = items.map(itemRow).join('');
    bindDelete();
  }

  function renderOverview() {
    if (!mine.length) {
      body.innerHTML = '<div class="cat-empty">' +
        '<b>Rien de publie pour l\'instant.</b>' +
        '<span>Cards, workflows, models or skins: everything goes through the same publishing page.</span>' +
        '<a class="btn btn-primary" href="/publish/">Publish</a></div>';
      return;
    }
    var pending = mine.filter(function (x) { return x.approved === 0; });
    var rejected = mine.filter(function (x) { return x.approved === -1; });
    var html = '';
    if (pending.length) {
      html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Pending de relecture</h2>' +
              pending.map(itemRow).join('') + '<div style="height:24px"></div>';
    }
    if (rejected.length) {
      html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Rejected</h2>' +
              rejected.map(itemRow).join('') + '<div style="height:24px"></div>';
    }
    var live = mine.filter(function (x) { return x.approved === 1; });
    html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Live</h2>' +
            (live.length ? live.map(itemRow).join('')
                         : '<p style="color:var(--ink-3)">Aucune publication approvede pour l\'instant.</p>');
    body.innerHTML = html;
    bindDelete();
  }

  async function renderProfile() {
    body.innerHTML = '<div class="mk-loading">Loading du profil&hellip;</div>';
    var p = {};
    try {
      var slug = M.slugify(me.fullName || me.username || me.id);
      var r = await M.api('/publishers/' + encodeURIComponent(slug));
      p = r.publisher || {};
    } catch (e) {}

    body.innerHTML = '<div class="acc-form">' +
      '<div class="pub-field"><label>Display name</label>' +
        '<input type="text" id="p-name" value="' + M.esc(p.display_name || me.fullName || me.username || '') + '" />' +
        '<div class="hint">C\'est le nom qui apparait sous chaque publication.</div></div>' +
      '<div class="pub-field"><label>Affiliation</label>' +
        '<input type="text" id="p-aff" value="' + M.esc(p.affiliation || '') + '" placeholder="University of Alabama at Birmingham" /></div>' +
      '<div class="pub-field"><label>Bio</label>' +
        '<textarea id="p-bio" rows="5" placeholder="Ce sur quoi tu travailles, et ce que tu publies ici.">' + M.esc(p.bio || '') + '</textarea></div>' +
      '<div class="pub-grid-2">' +
        '<div class="pub-field"><label>Website</label><input type="url" id="p-web" value="' + M.esc(p.website || '') + '" /></div>' +
        '<div class="pub-field"><label>ORCID</label><input type="text" id="p-orcid" value="' + M.esc(p.orcid || '') + '" placeholder="0000-0000-0000-0000" /></div>' +
      '</div>' +
      '<button class="btn btn-primary" id="p-save" style="border-radius:3px">Save</button>' +
      '<span id="p-msg" style="margin-left:12px;font-size:13px;color:var(--ink-3)"></span>' +
    '</div>';

    document.getElementById('p-save').addEventListener('click', async function () {
      var msg = document.getElementById('p-msg');
      msg.textContent = 'Saving…';
      try {
        await M.api('/publishers', { method: 'POST', body: {
          display_name: document.getElementById('p-name').value,
          affiliation: document.getElementById('p-aff').value,
          bio: document.getElementById('p-bio').value,
          website: document.getElementById('p-web').value,
          orcid: document.getElementById('p-orcid').value,
        }});
        msg.textContent = 'Saved.';
      } catch (e) { msg.textContent = e.message; }
    });
  }

  async function renderNotifs() {
    body.innerHTML = '<div class="mk-loading">Loading&hellip;</div>';
    try {
      var rows = await M.api('/db/notifications?order=created_at.desc&limit=60');
      body.innerHTML = (rows && rows.length)
        ? rows.map(function (nf) {
            return '<div class="acc-notif' + (nf.read ? '' : ' unread') + '">' +
              M.esc(nf.body || '') +
              '<div class="when">' + M.esc(nf.actor_name || '') + ' / ' + M.date(nf.created_at) + '</div></div>';
          }).join('')
        : '<div class="cat-empty"><b>No notifications.</b><span>Review decisions and replies to your messages land here.</span></div>';
    } catch (e) {
      body.innerHTML = '<div class="cat-empty cat-err"><b>Notifications are not answering.</b></div>';
    }
  }

  function stats() {
    var el = document.getElementById('accStats');
    var dl = mine.reduce(function (a, x) { return a + (x.downloads || 0); }, 0);
    var pending = mine.filter(function (x) { return x.approved === 0; }).length;
    var live = mine.filter(function (x) { return x.approved === 1; }).length;
    var rated = mine.filter(function (x) { return x.rating_count; });
    var avg = rated.length
      ? (rated.reduce(function (a, x) { return a + x.rating; }, 0) / rated.length).toFixed(1)
      : '-';
    el.innerHTML =
      '<div class="acc-stat"><div class="v">' + mine.length + '</div><div class="k">publications</div></div>' +
      '<div class="acc-stat"><div class="v">' + live + '</div><div class="k">live</div></div>' +
      '<div class="acc-stat' + (pending ? ' warn' : '') + '"><div class="v">' + pending + '</div><div class="k">pending</div></div>' +
      '<div class="acc-stat"><div class="v">' + M.n(dl) + '</div><div class="k">installs</div></div>' +
      '<div class="acc-stat"><div class="v">' + avg + '</div><div class="k">average rating</div></div>';
  }

  function paint() {
    if (tab === 'overview') return renderOverview();
    if (tab === 'profile')  return renderProfile();
    if (tab === 'notifs')   return renderNotifs();
    renderList(tab);
  }

  async function load() {
    try {
      var r = await M.api('/catalog?mine=1&limit=300&sort=recent');
      mine = r.items || [];
      stats();
      paint();
    } catch (e) {
      if (e.status === 401) { gate('Sign in pour voir tes publications.'); return; }
      body.innerHTML = '<div class="cat-empty cat-err"><b>The catalogue is not answering.</b>' +
        '<button class="btn btn-secondary" onclick="location.reload()">Try again</button></div>';
    }
  }

  document.querySelectorAll('.acc-tab').forEach(function (t) {
    t.addEventListener('click', function () {
      document.querySelectorAll('.acc-tab').forEach(function (x) { x.classList.remove('active'); });
      t.classList.add('active');
      tab = t.getAttribute('data-tab');
      paint();
    });
  });

  M.onClerk(async function () {
    me = M.user();
    if (!me) { gate('Sign in pour acceder a ton compte.'); return; }
    document.getElementById('accName').textContent = me.fullName || me.username || 'My account';
    document.getElementById('accSub').textContent =
      (me.primaryEmailAddress ? me.primaryEmailAddress.emailAddress + ' / ' : '') + me.id;
    var av = document.getElementById('accAvatar');
    av.innerHTML = me.imageUrl
      ? '<img src="' + M.esc(me.imageUrl) + '" alt="" />'
      : M.esc((me.fullName || '?').slice(0, 1).toUpperCase());

    try {
      var who = await M.api('/me');
      if (who.user && who.user.admin) {
        var a = document.getElementById('accAdminLink');
        a.href = '/admin/'; a.style.display = '';
      }
    } catch (e) {}

    if (!body.dataset.loaded) { body.dataset.loaded = '1'; load(); }
  });
})();
