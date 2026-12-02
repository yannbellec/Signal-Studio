/* ============================================================
   account.js - the account dashboard

   Nine tabs. The tab is taken from the URL hash, so the links in
   the user menu land on the right one instead of always opening
   the overview. That was the bug: the menu pointed at relative
   .html files that do not exist.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var body = document.getElementById('accBody');
  if (!body || !M) return;

  var KINDS = { card: 'card', workflow: 'workflow', extension: 'extension',
                model: 'model', skin: 'skin' };
  var mine = [], me = null, tab = 'overview';

  /* ---------- the tab comes from the hash ---------- */
  function tabFromHash() {
    var h = (location.hash || '').replace('#', '');
    var known = ['overview', 'card', 'workflow', 'extension', 'model', 'skin',
                 'profile', 'orgs', 'tokens', 'notifs', 'privacy'];
    return known.indexOf(h) !== -1 ? h : 'overview';
  }

  function selectTab(t) {
    tab = t;
    document.querySelectorAll('.acc-tab').forEach(function (x) {
      x.classList.toggle('active', x.getAttribute('data-tab') === t);
    });
    if (location.hash.replace('#', '') !== t) {
      history.replaceState(null, '', t === 'overview' ? location.pathname : '#' + t);
    }
    paint();
  }

  function gate(msg) {
    body.innerHTML = '<div class="cat-empty"><b>' + msg + '</b>' +
      '<button class="btn btn-primary" onclick="Clerk.openSignIn()">Sign in</button></div>';
  }

  /* ================= publications ================= */
  function itemRow(it) {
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
        '<div class="acc-item-sub">' + M.esc(KINDS[it.kind] || it.kind) + ' / v' + M.esc(it.version) +
          ' / ' + M.n(it.downloads) + ' installs / ' + M.size(it.file_size) +
          ' / updated ' + M.date(it.updated_at) +
          (it.approved === -1 && it.review_note
            ? ' / <span style="color:#a3341f">' + M.esc(it.review_note) + '</span>' : '') +
        '</div>' +
      '</div>' +
      '<div class="acc-item-acts">' +
        '<select class="btn btn-secondary" data-vis="' + M.esc(it.id) + '" style="padding:5px 8px">' +
          ['public', 'unlisted', 'draft'].map(function (v) {
            return '<option value="' + v + '"' + (it.visibility === v ? ' selected' : '') + '>' + v + '</option>';
          }).join('') + '</select>' +
        '<button class="btn btn-primary" data-edit="' + M.esc(it.id) + '">Edit</button>' +
        '<button class="btn btn-secondary" data-dep="' + M.esc(it.id) + '">' +
          (it.deprecated ? 'Undeprecate' : 'Deprecate') + '</button>' +
        '<button class="btn btn-secondary" data-del="' + M.esc(it.id) + '">Delete</button>' +
      '</div>' +
    '</div>';
  }

  function bindItemActions() {
    body.querySelectorAll('[data-edit]').forEach(function (b) {
      b.addEventListener('click', function () {
        if (window.ItemEditor) ItemEditor.open(b.getAttribute('data-edit'), load);
      });
    });
    body.querySelectorAll('[data-vis]').forEach(function (sel) {
      sel.addEventListener('change', async function () {
        try {
          await M.api('/catalog/' + encodeURIComponent(sel.getAttribute('data-vis')),
                      { method: 'PATCH', body: { visibility: sel.value } });
          await load();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
    body.querySelectorAll('[data-dep]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var on = b.textContent.trim() === 'Deprecate';
        var note = on ? (prompt('Why is this deprecated? (shown to users)') || '') : '';
        try {
          await M.api('/catalog/' + encodeURIComponent(b.getAttribute('data-dep')),
                      { method: 'PATCH', body: { deprecated: on, deprecated_note: note } });
          await load();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
    body.querySelectorAll('[data-del]').forEach(function (b) {
      b.addEventListener('click', async function () {
        if (!confirm('Permanently delete this publication? The file is deleted too.')) return;
        b.disabled = true;
        try { await M.api('/catalog/' + encodeURIComponent(b.getAttribute('data-del')),
                          { method: 'DELETE' }); await load(); }
        catch (e) { b.disabled = false; (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
  }

  function renderList(kind) {
    var items = mine.filter(function (x) { return x.kind === kind; });
    if (!items.length) {
      body.innerHTML = '<div class="cat-empty">' +
        '<b>You have not published anything in this category yet.</b>' +
        '<span>A submission goes through review before it appears in the marketplace.</span>' +
        '<a class="btn btn-primary" href="/publish/">Publish</a></div>';
      return;
    }
    body.innerHTML = items.map(itemRow).join('');
    bindItemActions();
  }

  function renderOverview() {
    if (!mine.length) {
      body.innerHTML = '<div class="cat-empty"><b>Nothing published yet.</b>' +
        '<span>Cards, workflows, models or skins: everything goes through the same publishing page.</span>' +
        '<a class="btn btn-primary" href="/publish/">Publish</a></div>';
      return;
    }
    var pending = mine.filter(function (x) { return x.approved === 0; });
    var rejected = mine.filter(function (x) { return x.approved === -1; });
    var live = mine.filter(function (x) { return x.approved === 1; });
    var html = '';
    if (pending.length) html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Awaiting review</h2>' +
      pending.map(itemRow).join('') + '<div style="height:24px"></div>';
    if (rejected.length) html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Rejected</h2>' +
      rejected.map(itemRow).join('') + '<div style="height:24px"></div>';
    html += '<h2 style="font-size:17px;font-weight:500;margin:0 0 12px">Live</h2>' +
      (live.length ? live.map(itemRow).join('')
                   : '<p style="color:var(--ink-3)">No approved publication yet.</p>');
    body.innerHTML = html;
    bindItemActions();
  }

  /* ================= profile ================= */
  async function renderProfile() {
    body.innerHTML = '<div class="mk-loading">Loading the profile...</div>';
    var p = {};
    try {
      var slug = M.slugify(me.fullName || me.username || me.id);
      var r = await M.api('/publishers/' + encodeURIComponent(slug));
      p = r.publisher || {};
    } catch (e) {}

    function f(id, label, val, hint, type) {
      return '<div class="pub-field"><label for="' + id + '">' + label + '</label>' +
        '<input type="' + (type || 'text') + '" id="' + id + '" value="' + M.esc(val || '') + '" />' +
        (hint ? '<div class="hint">' + hint + '</div>' : '') + '</div>';
    }

    body.innerHTML = '<div class="acc-form">' +
      M.imageField('p-avatar', 'Avatar', p.avatar || me.imageUrl || '',
        'Upload a picture, or paste its address. Leave empty to use the picture from your sign-in account.') +

      f('p-name', 'Display name', p.display_name || me.fullName || me.username || '',
        'The name shown under everything you publish.') +
      f('p-aff', 'Affiliation', p.affiliation, 'University, hospital or company.') +
      '<div class="pub-field"><label for="p-bio">Bio</label>' +
        '<textarea id="p-bio" rows="5" placeholder="What you work on, and what you publish here.">' +
        M.esc(p.bio || '') + '</textarea>' +
        '<div class="hint">Shown on your publisher page. Plain text.</div></div>' +

      '<div class="pub-grid-2">' +
        f('p-web', 'Website', p.website, '', 'url') +
        f('p-github', 'GitHub username', p.github, 'Without the @.') +
      '</div>' +
      '<div class="pub-grid-2">' +
        f('p-orcid', 'ORCID', p.orcid, 'Format 0000-0000-0000-0000.') +
        f('p-loc', 'Location', p.location, 'City and country, if you want it shown.') +
      '</div>' +
      f('p-pronouns', 'Pronouns', p.pronouns, 'Optional.') +

      '<div style="display:flex;gap:10px;align-items:center;margin-top:8px">' +
        '<button class="btn btn-primary" id="p-save">Save</button>' +
        (p.slug ? '<a class="btn btn-secondary" href="/publisher/?slug=' +
          encodeURIComponent(p.slug) + '">View public page</a>' : '') +
        '<span id="p-msg" style="font-size:13px;color:var(--ink-3)"></span>' +
      '</div>' +
    '</div>';

    M.bindImage('p-avatar', 'avatar');

    document.getElementById('p-save').addEventListener('click', async function () {
      var msg = document.getElementById('p-msg');
      var orcid = document.getElementById('p-orcid').value.trim();
      if (orcid && !/^\d{4}-\d{4}-\d{4}-\d{3}[\dX]$/.test(orcid)) {
        msg.innerHTML = '<b style="color:#c0392b">ORCID should look like 0000-0000-0000-0000.</b>';
        return;
      }
      msg.textContent = 'Saving...';
      try {
        await M.api('/publishers', { method: 'POST', body: {
          display_name: document.getElementById('p-name').value,
          affiliation: document.getElementById('p-aff').value,
          bio: document.getElementById('p-bio').value,
          website: document.getElementById('p-web').value,
          github: document.getElementById('p-github').value,
          orcid: orcid,
          location: document.getElementById('p-loc').value,
          pronouns: document.getElementById('p-pronouns').value,
          avatar: document.getElementById('p-avatar').value,
        }});
        msg.textContent = 'Saved.';
      } catch (e) { msg.textContent = e.message; }
    });
  }

  /* Edit an organisation: name, description, website, ROR, logo.
     Before, an organisation once created could not be changed, and
     its logo could not be added at all. */
  function editOrg(o) {
    var el = document.createElement('div');
    el.className = 'cat-modal open';
    el.setAttribute('role', 'dialog'); el.setAttribute('aria-modal', 'true');
    el.innerHTML = '<div class="cat-modal-box">' +
      '<button class="cat-modal-x" aria-label="Close">&times;</button>' +
      '<p class="cat-modal-label">Organisation</p>' +
      '<h3 class="cat-modal-title">Edit ' + M.esc(o.name) + '</h3>' +
      '<p class="cat-modal-sub"><code>' + M.esc(o.slug) + '</code> &middot; the identifier does not change, so links keep working.</p>' +
      '<div class="cm-body">' +
        '<div class="pub-field"><label for="oe-name">Name</label><input type="text" id="oe-name" value="' + M.esc(o.name) + '" /></div>' +
        '<div class="pub-field"><label for="oe-bio">Description</label><textarea id="oe-bio" rows="3">' + M.esc(o.bio || '') + '</textarea></div>' +
        '<div class="pub-grid-2">' +
          '<div class="pub-field"><label for="oe-web">Website</label><input type="url" id="oe-web" value="' + M.esc(o.website || '') + '" /></div>' +
          '<div class="pub-field"><label for="oe-ror">ROR identifier</label><input type="text" id="oe-ror" value="' + M.esc(o.ror || '') + '" /></div>' +
        '</div>' +
        M.imageField('oe-logo', 'Logo', o.avatar || '', 'Square PNG, JPEG, WebP or SVG, 2 MB max.') +
      '</div>' +
      '<div class="cat-modal-foot"><span class="cat-status" role="status"></span><div class="cat-modal-btns">' +
        '<button class="btn btn-secondary m-cancel">Cancel</button>' +
        '<button class="btn btn-primary m-ok">Save changes</button>' +
      '</div></div></div>';
    document.body.appendChild(el);
    var logo = M.bindImage('oe-logo', 'org');
    function close() { el.remove(); }
    el.querySelector('.cat-modal-x').addEventListener('click', close);
    el.querySelector('.m-cancel').addEventListener('click', close);
    el.addEventListener('click', function (e) { if (e.target === el) close(); });
    el.querySelector('.m-ok').addEventListener('click', async function () {
      var st = el.querySelector('.cat-status');
      st.textContent = 'Saving...';
      try {
        await M.api('/orgs/' + encodeURIComponent(o.slug), { method: 'PATCH', body: {
          name: el.querySelector('#oe-name').value.trim(),
          bio: el.querySelector('#oe-bio').value,
          website: el.querySelector('#oe-web').value.trim(),
          ror: el.querySelector('#oe-ror').value.trim(),
          avatar: logo() }});
        close(); renderOrgs();
      } catch (e) { st.textContent = e.message; }
    });
  }

  /* ================= API tokens ================= */
  async function renderTokens() {
    if (window.Skeleton) Skeleton.rows(body, 4);
    else body.innerHTML = '<div class="mk-loading">Loading...</div>';
    var items = [];
    try { items = (await M.api('/tokens')).items || []; }
    catch (e) {
      body.innerHTML = '<div class="cat-empty cat-err"><b>Tokens unavailable.</b></div>';
      return;
    }

    body.innerHTML =
      '<p style="max-width:70ch;color:var(--ink-2);line-height:1.65;margin-bottom:18px">' +
      'A token lets a script or a CI job publish on your behalf, without your ' +
      'password. Send it as <code>Authorization: Bearer ss_...</code>.</p>' +

      '<div class="beta-notice" style="margin-bottom:22px">' +
        '<h4>A token is shown once</h4>' +
        '<p>Only its SHA-256 is stored, so if someone reads the database they cannot ' +
        'use what they find. It also means we can never send you a lost token: ' +
        'revoke it and make another. Treat it like a password, and never commit it ' +
        'to a repository.</p></div>' +

      '<div id="tokNew"></div>' +

      '<div class="acc-form" style="margin-bottom:26px">' +
        '<div class="pub-grid-2">' +
          '<div class="pub-field"><label for="t-name">Name</label>' +
            '<input type="text" id="t-name" placeholder="CI publishing" />' +
            '<div class="hint">So you know which one to revoke later.</div></div>' +
          '<div class="pub-field"><label for="t-exp">Expires</label>' +
            '<select id="t-exp">' +
              '<option value="90">In 90 days</option>' +
              '<option value="365">In a year</option>' +
              '<option value="0">Never</option>' +
            '</select>' +
            '<div class="hint">A token that never expires is one you will forget about.</div></div>' +
        '</div>' +
        '<div class="pub-field"><label>Scopes</label>' +
          '<div style="display:flex;gap:16px;flex-wrap:wrap;font-size:14px" id="t-scopes">' +
            '<label style="font-weight:400"><input type="checkbox" value="publish" checked /> publish</label>' +
            '<label style="font-weight:400"><input type="checkbox" value="read" /> read</label>' +
          '</div>' +
          '<div class="hint">Give the least it needs. A publishing token does not need to read.</div></div>' +
        '<button class="btn btn-primary" id="t-create">Create token</button>' +
      '</div>' +

      (items.length
        ? items.map(function (t) {
            return '<div class="tok-row' + (t.revoked ? ' revoked' : '') + '">' +
              '<div><div class="tok-name">' + M.esc(t.name) +
                (t.revoked ? ' <span class="mk-deprecated">revoked</span>' : '') +
                (t.scopes || []).map(function (sc) {
                  return ' <span class="tok-scope">' + M.esc(sc) + '</span>'; }).join('') +
              '</div>' +
              '<div class="tok-meta">' + M.esc(t.prefix) + '... / created ' + M.date(t.created_at) +
                (t.last_used ? ' / last used ' + M.date(t.last_used) : ' / never used') +
                (t.expires_at ? ' / expires ' + M.date(t.expires_at) : ' / no expiry') +
              '</div></div>' +
              (t.revoked ? '<span></span>'
                : '<button class="btn btn-secondary" data-revoke="' + M.esc(t.id) +
                  '">Revoke</button>') +
            '</div>';
          }).join('')
        : '<p style="color:var(--ink-3)">No tokens yet.</p>');

    document.getElementById('t-create').addEventListener('click', async function () {
      var name = document.getElementById('t-name').value.trim();
      if (!name) { (window.Toast ? Toast.info('Give the token a name.') : alert('Give the token a name.')); return; }
      var scopes = Array.prototype.slice.call(
        document.querySelectorAll('#t-scopes input:checked')).map(function (b) { return b.value; });
      try {
        var r = await M.api('/tokens', { method: 'POST', body: {
          name: name, scopes: scopes,
          expires_days: parseInt(document.getElementById('t-exp').value, 10) }});
        document.getElementById('tokNew').innerHTML =
          '<div class="tok-new"><h4>Token created. Copy it now.</h4>' +
          '<p style="font-size:13.5px;color:var(--ink-2);margin:0">This is the only time it is shown.</p>' +
          '<div class="tok-value"><span id="tokVal">' + M.esc(r.token) + '</span>' +
          '<button id="tokCopy">copy</button></div></div>';
        document.getElementById('tokCopy').addEventListener('click', function () {
          navigator.clipboard.writeText(r.token);
          this.textContent = 'copied';
        });
        document.getElementById('t-name').value = '';
        setTimeout(function () { renderTokens(); }, 60000);
      } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
    });

    body.querySelectorAll('[data-revoke]').forEach(function (b) {
      b.addEventListener('click', async function () {
        if (!confirm('Revoke this token? Anything using it stops working immediately.')) return;
        try { await M.api('/tokens/' + encodeURIComponent(b.getAttribute('data-revoke')),
                          { method: 'DELETE' }); renderTokens(); }
        catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
  }

  /* ================= organisations ================= */
  async function renderOrgs() {
    if (window.Skeleton) Skeleton.rows(body, 4);
    else body.innerHTML = '<div class="mk-loading">Loading...</div>';
    var items = [];
    try { items = (await M.api('/orgs')).items || []; }
    catch (e) {
      body.innerHTML = '<div class="cat-empty cat-err"><b>Organisations unavailable.</b></div>';
      return;
    }

    body.innerHTML =
      '<p style="max-width:70ch;color:var(--ink-2);line-height:1.65;margin-bottom:18px">' +
      'An organisation lets a lab publish under one name instead of under whoever ' +
      'happened to press the button. Work stays attributed to the lab when people ' +
      'come and go, which is usually what you want in research.</p>' +

      (items.length ? items.map(function (o) {
        return '<div class="org-row">' +
          '<div class="org-avatar">' + (o.avatar
            ? '<img src="' + M.esc(o.avatar) + '" alt="" />'
            : M.esc(o.name.slice(0, 1).toUpperCase())) + '</div>' +
          '<div><div class="tok-name">' + M.esc(o.name) +
            ' <span class="org-role ' + M.esc(o.role) + '">' + M.esc(o.role) + '</span>' +
            (o.verified ? ' <span class="pub-verified">verified</span>' : '') + '</div>' +
            '<div class="tok-meta">' + M.esc(o.slug) +
              (o.ror ? ' / ROR ' + M.esc(o.ror) : '') + '</div></div>' +
          '<div style="display:flex;gap:6px">' +
            '<a class="btn btn-secondary" href="/org/?slug=' +
              encodeURIComponent(o.slug) + '">Open</a>' +
            (o.role === 'owner' || o.role === 'admin'
              ? '<button class="btn btn-secondary" data-org-edit="' + M.esc(o.slug) + '">Edit</button>' +
                '<button class="btn btn-secondary" data-invite="' + M.esc(o.slug) + '">Invite</button>' : '') +
          '</div></div>';
      }).join('') : '<p style="color:var(--ink-3)">You are not in any organisation.</p>') +

      '<div class="acc-form" style="margin-top:26px">' +
        '<h3 style="font-size:16px;margin-bottom:12px">Create one</h3>' +
        '<div class="pub-grid-2">' +
          '<div class="pub-field"><label for="o-name">Name</label>' +
            '<input type="text" id="o-name" placeholder="NSPM Lab, UAB" /></div>' +
          '<div class="pub-field"><label for="o-ror">ROR identifier</label>' +
            '<input type="text" id="o-ror" placeholder="https://ror.org/..." />' +
            '<div class="hint">The registry identifier of your institution, if it has one.</div></div>' +
        '</div>' +
        '<div class="pub-field"><label for="o-bio">Description</label>' +
          '<textarea id="o-bio" rows="3" placeholder="What the lab works on."></textarea></div>' +
        '<div class="pub-field"><label for="o-web">Website</label>' +
          '<input type="url" id="o-web" placeholder="https://..." /></div>' +
        M.imageField('o-logo', 'Logo', '', 'Square PNG, JPEG, WebP or SVG, 2 MB max. Shown next to everything the organisation publishes.') +
        '<button class="btn btn-primary" id="o-create">Create organisation</button>' +
        '<span id="o-msg" style="margin-left:12px;font-size:13px;color:var(--ink-3)"></span>' +
      '</div>';

    var orgLogo = M.bindImage('o-logo', 'org');

    body.querySelectorAll('[data-org-edit]').forEach(function (b) {
      b.addEventListener('click', function () {
        var o = items.filter(function (x) { return x.slug === b.dataset.orgEdit; })[0];
        if (o) editOrg(o);
      });
    });

    document.getElementById('o-create').addEventListener('click', async function () {
      var name = document.getElementById('o-name').value.trim();
      if (!name) { (window.Toast ? Toast.info('Give the organisation a name.') : alert('Give the organisation a name.')); return; }
      var msg = document.getElementById('o-msg');
      msg.textContent = 'Creating...';
      try {
        await M.api('/orgs', { method: 'POST', body: {
          name: name, ror: document.getElementById('o-ror').value,
          bio: document.getElementById('o-bio').value,
          website: document.getElementById('o-web').value,
          avatar: orgLogo() }});
        renderOrgs();
      } catch (e) { msg.textContent = e.message; }
    });

    body.querySelectorAll('[data-invite]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var email = prompt('Email address to invite:');
        if (!email) return;
        var role = confirm('Make them an admin? Cancel for a plain member.') ? 'admin' : 'member';
        try {
          await M.api('/orgs/' + encodeURIComponent(b.getAttribute('data-invite')) + '/members',
                      { method: 'POST', body: { email: email, role: role } });
          (window.Toast ? Toast.info('Invited. They join by signing in and accepting from their account.') : alert('Invited. They join by signing in and accepting from their account.'));
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
  }

  /* ================= notifications ================= */
  async function renderNotifs() {
    if (window.Skeleton) Skeleton.rows(body, 4);
    else body.innerHTML = '<div class="mk-loading">Loading...</div>';
    try {
      var rows = await M.api('/db/notifications?order=created_at.desc&limit=60');
      body.innerHTML = (rows && rows.length)
        ? rows.map(function (nf) {
            var link = nf.link && nf.link.charAt(0) === '/' ? nf.link : '';
            return '<' + (link ? 'a href="' + M.esc(link) + '"' : 'div') + ' class="acc-notif' + (nf.read ? '' : ' unread') + '">' +
              M.esc(nf.body || '') + '<div class="when">' + M.esc(nf.actor_name || '') +
              ' / ' + M.date(nf.created_at) + (link ? ' / open' : '') + '</div></' + (link ? 'a' : 'div') + '>';
          }).join('')
        : '<div class="cat-empty"><b>No notifications.</b>' +
          '<span>Review decisions and replies to your messages land here.</span></div>';
    } catch (e) {
      body.innerHTML = '<div class="cat-empty cat-err"><b>Notifications are not answering.</b></div>';
    }
  }

  /* ================= data and privacy ================= */
  async function renderPrivacy() {
    if (window.Skeleton) Skeleton.rows(body, 4);
    else body.innerHTML = '<div class="mk-loading">Loading...</div>';
    var events = [];
    try { events = (await M.api('/account/events')).items || []; } catch (e) {}

    body.innerHTML =
      '<h3 style="font-size:17px;margin:0 0 10px">What we hold</h3>' +
      '<p style="max-width:70ch;color:var(--ink-2);line-height:1.65;margin-bottom:14px">' +
      'Your publisher profile, what you published, your forum posts and replies, ' +
      'your votes and reviews, what you installed while signed in, your ' +
      'notifications, your organisations and your tokens. Recordings you analyse ' +
      'never leave your machine and are not in this list, because we never receive ' +
      'them.</p>' +
      '<a class="btn btn-primary" href="/api/account/export" download>' +
      'Download everything as JSON</a>' +

      '<h3 style="font-size:17px;margin:34px 0 10px">Recent account activity</h3>' +
      (events.length
        ? '<div style="border:1px solid var(--line);border-radius:var(--r-md);padding:14px 16px;background:var(--bg-card)">' +
          events.map(function (e) {
            return '<div class="acc-event"><span class="when">' + M.date(e.at) + '</span>' +
              '<span class="kind">' + M.esc(e.kind) + '</span>' +
              '<span>' + M.esc(e.detail || '') + '</span></div>';
          }).join('') + '</div>'
        : '<p style="color:var(--ink-3)">Nothing recorded yet.</p>') +

      '<h3 style="font-size:17px;margin:34px 0 10px">Email notifications</h3>' +
      '<div id="notifPrefs" class="acc-form"><div class="mk-loading">Loading...</div></div>' +

      '<h3 style="font-size:17px;margin:34px 0 10px">Signed-in sessions</h3>' +
      '<p style="max-width:70ch;color:var(--ink-2);line-height:1.65;margin-bottom:12px">' +
      'Sessions are held by Clerk, which handles sign-in. Open the account panel to ' +
      'see every device currently signed in and to sign them out.</p>' +
      '<button class="btn btn-secondary" id="sess-open">Manage sessions</button> ' +
      '<button class="btn btn-secondary" id="sess-all">Sign out everywhere</button>' +

      '<div class="danger-zone">' +
        '<h4>Delete this account</h4>' +
        '<p>This removes your profile, your tokens, your votes, reviews, install ' +
        'history and notifications. It cannot be undone.</p>' +
        '<p>Forum posts and replies are <b>kept but detached</b>: they show as ' +
        '[deleted] instead of disappearing, because removing them would gut ' +
        'conversations other people took part in.</p>' +
        '<p><label style="font-weight:400;font-size:13.5px">' +
          '<input type="checkbox" id="del-keep" /> Keep what I published in the ' +
          'marketplace, under [deleted]. Uncheck to remove it entirely.</label></p>' +
        '<button class="btn btn-danger" id="del-go">Delete my account</button>' +
      '</div>';

    /* ---- notification preferences ---- */
    (async function () {
      var host = document.getElementById('notifPrefs');
      var pr = {};
      try { pr = (await M.api('/notify/prefs')).prefs || {}; } catch (e) {}
      host.innerHTML =
        '<div class="pub-field"><label for="n-email">Email address</label>' +
          '<input type="text" id="n-email" value="' + M.esc(pr.email || '') + '" ' +
          'placeholder="' + M.esc((me.primaryEmailAddress && me.primaryEmailAddress.emailAddress) || '') + '" />' +
          '<div class="hint">Only used for what you tick below. Leave empty to use ' +
          'the address on your sign-in account.</div></div>' +
        '<div class="pub-field"><label for="n-digest">Digest</label>' +
          '<select id="n-digest">' +
            ['off:Never', 'daily:Once a day', 'weekly:Once a week'].map(function (o) {
              var v = o.split(':')[0];
              return '<option value="' + v + '"' + ((pr.digest || 'weekly') === v ? ' selected' : '') +
                     '>' + o.split(':')[1] + '</option>';
            }).join('') + '</select>' +
          '<div class="hint">A summary of what happened on threads you take part in.</div></div>' +
        '<div class="pub-field"><label>Send me an email when</label>' +
          '<div style="display:grid;gap:7px;font-size:14px">' +
            '<label style="font-weight:400"><input type="checkbox" id="n-reply"' +
              (pr.on_reply === 0 ? '' : ' checked') + ' /> someone replies to me</label>' +
            '<label style="font-weight:400"><input type="checkbox" id="n-mention"' +
              (pr.on_mention === 0 ? '' : ' checked') + ' /> someone mentions me</label>' +
            '<label style="font-weight:400"><input type="checkbox" id="n-review"' +
              (pr.on_review === 0 ? '' : ' checked') + ' /> one of my submissions is reviewed</label>' +
          '</div></div>' +
        '<button class="btn btn-primary" id="n-save">Save preferences</button>' +
        '<span id="n-msg" style="margin-left:12px;font-size:13px;color:var(--ink-3)"></span>';

      document.getElementById('n-save').addEventListener('click', async function () {
        var msg = document.getElementById('n-msg');
        msg.textContent = 'Saving...';
        try {
          await M.api('/notify/prefs', { method: 'POST', body: {
            email: document.getElementById('n-email').value,
            digest: document.getElementById('n-digest').value,
            on_reply: document.getElementById('n-reply').checked,
            on_mention: document.getElementById('n-mention').checked,
            on_review: document.getElementById('n-review').checked,
          }});
          msg.textContent = 'Saved.';
        } catch (e) { msg.textContent = e.message; }
      });
    })();

    document.getElementById('sess-open').addEventListener('click', function () {
      if (window.Clerk && window.Clerk.openUserProfile) window.Clerk.openUserProfile();
      else (window.Toast ? Toast.info('Sign-in is still loading. Try again in a moment.') : alert('Sign-in is still loading. Try again in a moment.'));
    });
    document.getElementById('sess-all').addEventListener('click', async function () {
      if (!confirm('Sign out on every device, including this one?')) return;
      try { await window.Clerk.signOut({ sessionId: undefined }); location.href = '/'; }
      catch (e) { (window.Toast ? Toast.error : alert)('Could not sign out everywhere: ' + e.message); }
    });

    document.getElementById('del-go').addEventListener('click', async function () {
      var typed = prompt('This cannot be undone.\n\nType DELETE to confirm:');
      if (typed !== 'DELETE') return;
      try {
        await M.api('/account', { method: 'DELETE', body: {
          confirm: 'DELETE',
          keep_published: document.getElementById('del-keep').checked }});
        (window.Toast ? Toast.info('Your account data has been removed. Signing you out.') : alert('Your account data has been removed. Signing you out.'));
        if (window.Clerk) await window.Clerk.signOut();
        location.href = '/';
      } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
    });
  }

  /* ================= stats and routing ================= */
  function stats() {
    var el = document.getElementById('accStats');
    var dl = mine.reduce(function (a, x) { return a + (x.downloads || 0); }, 0);
    var pending = mine.filter(function (x) { return x.approved === 0; }).length;
    var live = mine.filter(function (x) { return x.approved === 1; }).length;
    var rated = mine.filter(function (x) { return x.rating_count; });
    var avg = rated.length
      ? (rated.reduce(function (a, x) { return a + x.rating; }, 0) / rated.length).toFixed(1) : '-';
    el.innerHTML =
      '<div class="acc-stat"><div class="v">' + mine.length + '</div><div class="k">publications</div></div>' +
      '<div class="acc-stat"><div class="v">' + live + '</div><div class="k">live</div></div>' +
      '<div class="acc-stat' + (pending ? ' warn' : '') + '"><div class="v">' + pending + '</div><div class="k">pending</div></div>' +
      '<div class="acc-stat"><div class="v">' + M.n(dl) + '</div><div class="k">installs</div></div>' +
      '<div class="acc-stat"><div class="v">' + avg + '</div><div class="k">average rating</div></div>';
  }

  function paint() {
    // The hash can change before the session is resolved. Without this
    // guard, renderProfile read me.imageUrl on null.
    if (!me) { gate('Sign in to access your account.'); return; }
    if (tab === 'overview') return renderOverview();
    if (tab === 'profile')  return renderProfile();
    if (tab === 'orgs')     return renderOrgs();
    if (tab === 'tokens')   return renderTokens();
    if (tab === 'notifs')   return renderNotifs();
    if (tab === 'privacy')  return renderPrivacy();
    renderList(tab);
  }

  async function load() {
    try {
      var r = await M.api('/catalog?mine=1&limit=300&sort=recent');
      mine = r.items || [];
      stats();
      paint();
    } catch (e) {
      if (e.status === 401) { gate('Sign in to see your publications.'); return; }
      body.innerHTML = '<div class="cat-empty cat-err"><b>The catalogue is not answering.</b>' +
        '<button class="btn btn-secondary" onclick="location.reload()">Try again</button></div>';
    }
  }

  document.querySelectorAll('.acc-tab').forEach(function (t) {
    t.addEventListener('click', function () { selectTab(t.getAttribute('data-tab')); });
  });
  window.addEventListener('hashchange', function () { selectTab(tabFromHash()); });

  M.onClerk(async function () {
    me = M.user();
    if (!me) { gate('Sign in to access your account.'); return; }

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

    if (!body.dataset.loaded) {
      body.dataset.loaded = '1';
      tab = tabFromHash();
      document.querySelectorAll('.acc-tab').forEach(function (x) {
        x.classList.toggle('active', x.getAttribute('data-tab') === tab);
      });
      load();
    }
  });
})();
