/* ============================================================
   editor.js - the full entry editor

   Opens over any catalogue entry and edits everything on it:
   icon, name, version, description, tags, compatibility, links,
   visibility, deprecation. Used from the admin queue and from
   your own account.

   The API already allowed an administrator to edit any entry.
   What was missing was a way to do it, which meant the capability
   existed only for whoever was willing to write curl by hand.
   ============================================================ */
window.ItemEditor = (function () {
  'use strict';
  var M = window.MK;

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function field(id, label, value, opts) {
    opts = opts || {};
    return '<div class="pub-field"><label for="ed-' + id + '">' + label +
      (opts.admin ? ' <span class="ed-admin">admin</span>' : '') + '</label>' +
      (opts.textarea
        ? '<textarea id="ed-' + id + '" rows="' + (opts.rows || 4) + '">' + esc(value || '') + '</textarea>'
        : opts.select
          ? '<select id="ed-' + id + '">' + opts.select.map(function (o) {
              var v = typeof o === 'string' ? o : o[0];
              var t = typeof o === 'string' ? o : o[1];
              return '<option value="' + esc(v) + '"' + (value === v ? ' selected' : '') +
                     '>' + esc(t) + '</option>';
            }).join('') + '</select>'
          : '<input type="text" id="ed-' + id + '" value="' + esc(value || '') + '" />') +
      (opts.hint ? '<div class="hint">' + opts.hint + '</div>' : '') +
    '</div>';
  }

  function open(itemOrId, onSaved) {
    var isAdmin = false;

    function shell(item) {
      var back = document.createElement('div');
      back.className = 'ed-backdrop';
      back.setAttribute('role', 'dialog');
      back.setAttribute('aria-modal', 'true');
      back.setAttribute('aria-label', 'Edit ' + (item.name || 'entry'));

      var tags = (item.tags || []).join(', ');
      var cats = (item.categories || []).join(', ');
      var deps = (item.dependencies || []).join(', ');
      var plats = item.platforms || [];

      back.innerHTML =
        '<div class="ed-panel">' +
          '<div class="ed-head">' +
            '<div class="ed-icon" id="edIconPrev">' + (item.icon_url
              ? '<img src="' + esc(item.icon_url) + '" alt="" />'
              : esc((item.name || '?').slice(0, 1).toUpperCase())) + '</div>' +
            '<div style="flex:1;min-width:0">' +
              '<div class="ed-title">' + esc(item.name) + '</div>' +
              '<div class="ed-sub"><code>' + esc(item.unique_id || item.slug) + '</code> / ' +
                esc(item.kind) + ' / v' + esc(item.version) + '</div>' +
            '</div>' +
            '<button class="drawer-close" id="edClose" aria-label="Close">' +
              '<svg viewBox="0 0 24 24" width="17" height="17" fill="none" stroke="currentColor" ' +
              'stroke-width="2"><path d="M18 6 6 18M6 6l12 12"/></svg></button>' +
          '</div>' +

          '<div class="ed-body">' +

            '<fieldset class="pub-fieldset"><legend>Identity</legend><div class="pub-fields">' +
              field('name', 'Name', item.name) +
              '<div class="pub-grid-2">' +
                field('version', 'Version', item.version,
                      { admin: true, hint: 'Changing a published version breaks reproducibility for anyone who installed it. Administrators only.' }) +
                field('slug', 'Identifier', item.slug,
                      { admin: true, hint: 'Appears in the entry URL. Changing it breaks existing links.' }) +
              '</div>' +
              field('display_name', 'Developer name', item.display_name || item.author_name) +
              '<div class="pub-field"><label>Icon</label>' +
                '<div class="pub-icon-pick">' +
                  '<div class="pub-icon-prev" id="edIconBig">' + (item.icon_url
                    ? '<img src="' + esc(item.icon_url) + '" alt="" />' : '128') + '</div>' +
                  '<div style="flex:1">' +
                    '<input type="file" id="ed-iconfile" accept="image/png,image/jpeg,image/webp,image/svg+xml" />' +
                    '<div class="hint">Replaces the marketplace icon. Square PNG, JPEG, WebP or SVG, 2 MB max.</div>' +
                  '</div>' +
                '</div></div>' +
              field('summary', 'Summary', item.summary, { hint: 'One sentence, shown in search results.' }) +
              '<div class="pub-field"><label>Screenshots</label>' +
                '<div class="pub-shots" id="edShots"></div>' +
                '<div class="cm-img-btns" style="margin-top:8px"><button type="button" class="btn btn-secondary btn-sm" id="edShotAdd">Add screenshots</button></div>' +
                '<input type="file" id="ed-shots" accept="image/png,image/jpeg,image/webp,image/gif" multiple hidden />' +
                '<div class="hint">Up to 8 images, 2 MB each, shown on the Details tab. <span id="edShotMsg" role="status"></span></div>' +
              '</div>' +
            '</div></fieldset>' +

            '<fieldset class="pub-fieldset"><legend>Description</legend><div class="pub-fields">' +
              field('readme', 'Full description', item.readme || item.description,
                    { textarea: true, rows: 12, hint: 'Markdown. This is the Details tab.' }) +
              field('changelog', 'Release notes', item.changelog, { textarea: true, rows: 4 }) +
              '<div class="pub-grid-2">' +
                field('tags', 'Tags', tags, { hint: 'Comma separated.' }) +
                field('categories', 'Categories', cats, { hint: 'Comma separated.' }) +
              '</div>' +
            '</div></fieldset>' +

            '<fieldset class="pub-fieldset"><legend>Compatibility</legend><div class="pub-fields">' +
              '<div class="pub-grid-2">' +
                field('min_app', 'Minimum version', item.min_app) +
                field('max_app', 'Maximum version', item.max_app,
                      { hint: 'Leave empty for no upper limit.' }) +
              '</div>' +
              '<div class="pub-field"><label>Platforms</label>' +
                '<div style="display:flex;gap:16px;flex-wrap:wrap;font-size:14px" id="edPlat">' +
                  ['windows', 'macos', 'linux'].map(function (pf) {
                    return '<label style="font-weight:400"><input type="checkbox" value="' + pf + '"' +
                      (plats.indexOf(pf) !== -1 ? ' checked' : '') + ' /> ' + pf + '</label>';
                  }).join('') + '</div></div>' +
              field('dependencies', 'Dependencies', deps,
                    { hint: 'Comma separated, e.g. signalstudio.notch>=1.0' }) +
              field('license', 'Licence', item.license,
                    { select: ['', 'MIT', 'BSD-3-Clause', 'Apache-2.0', 'GPL-3.0', 'CC-BY-4.0', 'Proprietary'] }) +
            '</div></fieldset>' +

            '<fieldset class="pub-fieldset"><legend>Links</legend><div class="pub-fields">' +
              '<div class="pub-grid-2">' +
                field('repo_url', 'Source repository', item.repo_url) +
                field('homepage', 'Homepage', item.homepage) +
              '</div>' +
              field('issues_url', 'Bug reports', item.issues_url) +
            '</div></fieldset>' +

            '<fieldset class="pub-fieldset"><legend>State</legend><div class="pub-fields">' +
              '<div class="pub-grid-2">' +
                field('visibility', 'Visibility', item.visibility || 'public',
                      { select: [['public', 'Public'], ['unlisted', 'Unlisted, link only'],
                                 ['draft', 'Draft, author only']] }) +
                field('published', 'Listed', String(item.published ? 1 : 0),
                      { select: [['1', 'Yes'], ['0', 'No']] }) +
              '</div>' +
              '<div class="pub-field"><label style="font-weight:400">' +
                '<input type="checkbox" id="ed-deprecated"' + (item.deprecated ? ' checked' : '') +
                ' /> Deprecated</label>' +
                '<div class="hint">Shown as a warning on the entry, and marked in search.</div></div>' +
              field('deprecated_note', 'Why deprecated', item.deprecated_note,
                    { textarea: true, rows: 2 }) +
              field('superseded_by', 'Replaced by (entry id)', item.superseded_by) +
            '</div></fieldset>' +

            '<div id="edAdminBox"></div>' +

          '</div>' +

          '<div class="ed-foot">' +
            '<a class="btn btn-secondary" href="/extensions/item/?id=' +
              encodeURIComponent(item.id) + '">View entry</a>' +
            '<span id="edMsg" class="ed-msg"></span>' +
            '<button class="btn btn-secondary" id="edCancel">Cancel</button>' +
            '<button class="btn btn-primary" id="edSave">Save changes</button>' +
          '</div>' +
        '</div>';

      document.body.appendChild(back);
      document.body.style.overflow = 'hidden';

      function close() {
        document.body.style.overflow = '';
        back.remove();
      }
      back.addEventListener('mousedown', function (e) { if (e.target === back) close(); });
      document.getElementById('edClose').addEventListener('click', close);
      document.getElementById('edCancel').addEventListener('click', close);
      document.addEventListener('keydown', function esc2(e) {
        if (e.key === 'Escape' && document.body.contains(back)) { close(); }
        if (!document.body.contains(back)) document.removeEventListener('keydown', esc2);
      });

      /* ---- l'icone se remplace ici ---- */
      var newIcon = null;
      document.getElementById('ed-iconfile').addEventListener('change', function (e) {
        var f = e.target.files[0];
        if (!f) return;
        if (f.size > 2 * 1024 * 1024) {
          Toast.error('Icons must be under 2 MB'); return;
        }
        newIcon = f;
        var url = URL.createObjectURL(f);
        document.getElementById('edIconBig').innerHTML = '<img src="' + url + '" alt="" />';
        document.getElementById('edIconPrev').innerHTML = '<img src="' + url + '" alt="" />';
      });

      /* ---- captures : ajout et retrait, envoyees tout de suite ---- */
      var shots = (item.screenshots || []).slice();
      function shotSrc(u) { return /^(https?:)?\//.test(u) ? u : '/api/files/' + u; }
      function drawShots() {
        document.getElementById('edShots').innerHTML = shots.map(function (u, i) {
          return '<figure class="pub-shot"><img src="' + esc(shotSrc(u)) + '" alt="" />' +
            '<button type="button" class="btn btn-ghost btn-sm" data-shot-rm="' + i + '">Remove</button></figure>';
        }).join('');
        document.getElementById('edShotAdd').hidden = shots.length >= 8;
      }
      drawShots();
      document.getElementById('edShotAdd').addEventListener('click', function () { document.getElementById('ed-shots').click(); });
      document.getElementById('edShots').addEventListener('click', function (e) {
        var b = e.target.closest('[data-shot-rm]'); if (!b) return;
        shots.splice(+b.dataset.shotRm, 1); drawShots();
      });
      document.getElementById('ed-shots').addEventListener('change', async function (e) {
        var files = Array.prototype.slice.call(e.target.files), sm = document.getElementById('edShotMsg');
        e.target.value = '';
        for (var i = 0; i < files.length && shots.length < 8; i++) {
          sm.textContent = 'Uploading ' + (i + 1) + ' of ' + files.length + '…';
          try { shots.push((await M.upload(files[i], item.kind + '/' + item.slug + '/shots', { image: true })).url); drawShots(); }
          catch (err) { sm.textContent = err.message; return; }
        }
        sm.textContent = '';
      });

      /* ---- bloc reserve aux administrateurs ---- */
      M.api('/me').then(function (who) {
        isAdmin = !!(who.user && who.user.admin);
        if (!isAdmin) {
          // Les champs reserves disparaissent plutot que de rester
          // grises : un champ desactive invite a chercher pourquoi.
          document.querySelectorAll('.ed-admin').forEach(function (b) {
            b.closest('.pub-field').style.display = 'none';
          });
          return;
        }
        document.getElementById('edAdminBox').innerHTML =
          '<fieldset class="pub-fieldset"><legend>Moderation</legend><div class="pub-fields">' +
            '<div class="pub-field"><label for="ed-approved">Review state</label>' +
              '<select id="ed-approved">' +
                [['1', 'Approved, public'], ['0', 'Pending review'], ['-1', 'Rejected']]
                  .map(function (o) {
                    return '<option value="' + o[0] + '"' +
                      (String(item.approved) === o[0] ? ' selected' : '') + '>' + o[1] + '</option>';
                  }).join('') + '</select>' +
              '<div class="hint">Editing as an administrator does not send the entry back to review.</div>' +
            '</div>' +
            '<div class="pub-field"><label for="ed-review_note">Note to the author</label>' +
              '<input type="text" id="ed-review_note" value="' + esc(item.review_note || '') + '" />' +
            '</div>' +
            '<div class="pub-field"><label>Author</label>' +
              '<input type="text" id="ed-author_name" value="' +
                esc(item.author_name || '') + '" />' +
              '<div class="hint">Account id <code>' + esc(item.author_id || '') +
                '</code> cannot be changed.</div></div>' +
          '</div></fieldset>';
      }).catch(function () {});

      /* ---- enregistrement ---- */
      document.getElementById('edSave').addEventListener('click', async function () {
        var msg = document.getElementById('edMsg');
        var btn = this;
        btn.disabled = true;
        msg.textContent = 'Saving…';

        function val(id) {
          var el = document.getElementById('ed-' + id);
          return el ? el.value : undefined;
        }
        function list(id) {
          return String(val(id) || '').split(',')
            .map(function (x) { return x.trim(); }).filter(Boolean);
        }

        try {
          if (newIcon) {
            msg.textContent = 'Uploading the icon…';
            var key = 'u/' + (item.author_id || 'admin') + '/' + item.kind + '/' +
                      item.slug + '/' + item.version + '/icon-' +
                      newIcon.name.replace(/[^\w.-]/g, '_');
            var h = await M.headers({ 'content-type': newIcon.type });
            var r = await fetch('/api/files/' + key, { method: 'PUT', headers: h, body: newIcon });
            if (!r.ok) throw new Error('the icon could not be uploaded');
            var j = await r.json();
            item.icon_path = j.key;
          }

          var body = {
            name: val('name'),
            summary: val('summary'),
            readme: val('readme'),
            changelog: val('changelog'),
            display_name: val('display_name'),
            tags: list('tags'),
            categories: list('categories'),
            dependencies: list('dependencies'),
            min_app: val('min_app'),
            max_app: val('max_app'),
            license: val('license'),
            repo_url: val('repo_url'),
            homepage: val('homepage'),
            issues_url: val('issues_url'),
            visibility: val('visibility'),
            published: val('published') === '1',
            deprecated: document.getElementById('ed-deprecated').checked,
            deprecated_note: val('deprecated_note'),
            superseded_by: val('superseded_by'),
            platforms: Array.prototype.slice.call(
              document.querySelectorAll('#edPlat input:checked')).map(function (x) { return x.value; }),
          };
          if (newIcon) body.icon_path = item.icon_path;
          body.screenshots = shots;
          if (isAdmin) {
            body.version = val('version');
            body.slug = val('slug');
            body.author_name = val('author_name');
          }

          await M.api('/catalog/' + encodeURIComponent(item.id), { method: 'PATCH', body: body });

          // L'etat de relecture passe par sa propre route, qui journalise
          // et previent l'auteur.
          var approved = val('approved');
          if (isAdmin && approved !== undefined && String(item.approved) !== approved) {
            await M.api('/admin/review/' + encodeURIComponent(item.id), {
              method: 'POST',
              body: { decision: approved === '1' ? 'approve'
                             : approved === '-1' ? 'reject' : 'requeue',
                      note: val('review_note') || '' },
            });
          }

          Toast.ok('Saved', { detail: item.name });
          close();
          if (onSaved) onSaved();
        } catch (e) {
          btn.disabled = false;
          msg.innerHTML = '<b style="color:#c0392b">' + esc(e.message) + '</b>';
        }
      });
    }

    if (typeof itemOrId === 'string') {
      M.api('/catalog/' + encodeURIComponent(itemOrId))
        .then(function (j) { shell(j.item); })
        .catch(function (e) { Toast.error('Could not open that entry', { detail: e.message }); });
    } else {
      shell(itemOrId);
    }
  }

  return { open: open };
})();
