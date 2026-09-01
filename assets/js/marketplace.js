/* ============================================================
   marketplace.js — la fiche detaillee d'une extension

   Une page par extension. Le contenu vient de la base, donc la
   page ne peut pas etre generee a l'avance : l'URL porte
   l'identifiant et la fiche se construit au chargement.

       /extensions/item/?id=<uuid>
       /extensions/item/?slug=<slug>

   La disposition suit celle du marketplace Visual Studio Code :
   bandeau d'identite, onglets, colonne de contenu, colonne de
   metadonnees. Le fil de discussion est monte en bas, sur le
   meme composant que la doc et le forum.
   ============================================================ */
(function () {
  'use strict';

  var root = document.getElementById('mkRoot');
  if (!root) return;

  var q = new URLSearchParams(location.search);
  var id = q.get('id'), slug = q.get('slug');

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function n(x) { return (x || 0).toLocaleString(); }
  function size(b) {
    if (!b) return '—';
    if (b < 1048576) return Math.round(b / 1024) + ' KB';
    return (b / 1048576).toFixed(1) + ' MB';
  }
  function date(s) {
    if (!s) return '—';
    var d = new Date(String(s).replace(' ', 'T'));
    return isNaN(d) ? '—' : d.toLocaleDateString();
  }

  /* La description peut contenir du markdown leger. On rend les
     titres, les listes, le gras et le code, et rien d'autre : le
     texte vient d'un utilisateur, donc il est echappe d'abord. */
  function light(md) {
    var out = esc(md || '').split(/\n{2,}/).map(function (block) {
      var b = block.trim();
      if (!b) return '';
      if (/^### /.test(b)) return '<h2>' + b.slice(4) + '</h2>';
      if (/^## /.test(b))  return '<h2>' + b.slice(3) + '</h2>';
      if (/^# /.test(b))   return '<h2>' + b.slice(2) + '</h2>';
      if (/^[-*] /m.test(b)) {
        var items = b.split('\n').filter(function (l) { return /^[-*] /.test(l.trim()); })
                     .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('');
        return '<ul>' + items + '</ul>';
      }
      return '<p>' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('');
    return out
      .replace(/`([^`]+)`/g, '<code>$1</code>')
      .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>');
  }

  function render(item) {
    document.title = item.name + ' — Signal Studio Extensions';
    var tags = (item.tags || []).map(function (t) { return '<span>' + esc(t) + '</span>'; }).join('');

    root.innerHTML =
    '<nav class="doc-crumbs"><a href="/extensions/">Extensions</a> &middot; ' + esc(item.kind || 'extension') + '</nav>' +
    '<header class="mk-hero">' +
      '<div class="mk-icon"><span class="ph">' + esc((item.name || '?').slice(0, 1).toUpperCase()) + '</span></div>' +
      '<div>' +
        '<h1 class="mk-name">' + esc(item.name) + '</h1>' +
        '<div class="mk-pub">' +
          '<span>par <a href="/community/">' + esc(item.author_name || 'Anonymous') + '</a></span>' +
          '<span>&middot;</span><span>v' + esc(item.version || '1.0.0') + '</span>' +
          (item.sha256 ? '<span class="mk-verified">checksum publie</span>' : '') +
        '</div>' +
        '<p class="mk-summary">' + esc(item.summary || '') + '</p>' +
        '<div class="mk-stats">' +
          '<div class="mk-stat"><div class="v">' + n(item.downloads) + '</div><div class="k">installations</div></div>' +
          '<div class="mk-stat"><div class="v">' + size(item.file_size) + '</div><div class="k">taille</div></div>' +
          '<div class="mk-stat"><div class="v">' + date(item.updated_at) + '</div><div class="k">mis a jour</div></div>' +
        '</div>' +
        '<div class="mk-actions">' +
          '<a class="btn btn-primary" href="' + esc(item.url || '#') + '" download>Telecharger</a>' +
          '<a class="btn btn-secondary" href="/docs/card-authoring/">Comment l\'installer</a>' +
        '</div>' +
      '</div>' +
    '</header>' +

    '<div class="mk-tabs">' +
      '<button class="mk-tab active" data-panel="details">Details</button>' +
      '<button class="mk-tab" data-panel="install">Installation</button>' +
      '<button class="mk-tab" data-panel="versions">Versions</button>' +
      '<button class="mk-tab" data-panel="talk">Discussion</button>' +
    '</div>' +

    '<div class="mk-panel active" data-panel="details"><div class="mk-body">' +
      '<div class="mk-content">' +
        (item.description ? light(item.description)
                          : '<p>Cette extension n\'a pas encore de description detaillee.</p>') +
      '</div>' +
      '<aside class="mk-side">' +
        '<section><h5>Informations</h5><dl>' +
          '<dt>type</dt><dd>' + esc(item.kind || '—') + '</dd>' +
          '<dt>slug</dt><dd><code>' + esc(item.slug || '—') + '</code></dd>' +
          '<dt>version</dt><dd>' + esc(item.version || '—') + '</dd>' +
          '<dt>taille</dt><dd>' + size(item.file_size) + '</dd>' +
          '<dt>publie</dt><dd>' + date(item.created_at) + '</dd>' +
        '</dl></section>' +
        (tags ? '<section><h5>Categories</h5><div class="mk-tags">' + tags + '</div></section>' : '') +
        '<section><h5>Ressources</h5>' +
          '<a href="' + esc(item.url || '#') + '" download>Telecharger le fichier</a>' +
          '<a href="/docs/card-authoring/">Ecrire une card</a>' +
          '<a href="/community/">Signaler un probleme</a>' +
        '</section>' +
        (item.sha256 ? '<section><h5>Empreinte</h5><dl><dt>sha256</dt><dd><code style="font-size:10.5px">' + esc(item.sha256) + '</code></dd></dl></section>' : '') +
      '</aside>' +
    '</div></div>' +

    '<div class="mk-panel" data-panel="install"><div class="mk-content">' +
      '<h2>Installer</h2>' +
      '<p>Telecharge le fichier, puis, dans Signal Studio, ouvre <b>Builder &rarr; Market</b> et fais glisser le fichier dans la fenetre. La card apparait dans la palette immediatement.</p>' +
      '<h2>Ou le fichier atterrit</h2>' +
      '<p>Dans <code>~/Library/Application Support/Signal Studio/cards/user/' + esc(item.slug || '') + '/</code> sur macOS, et sous <code>%APPDATA%</code> sur Windows. Tu peux ouvrir le dossier et lire le code : une card est un dossier avec un manifeste et une implementation, rien de compile.</p>' +
      '<h2>Verifier ce que tu as telecharge</h2>' +
      (item.sha256
        ? '<p>Compare l\'empreinte avec <code>shasum -a 256 &lt;fichier&gt;</code> sur macOS, ou <code>certutil -hashfile &lt;fichier&gt; SHA256</code> sur Windows.</p>'
        : '<p>Cette version n\'a pas d\'empreinte publiee.</p>') +
    '</div></div>' +

    '<div class="mk-panel" data-panel="versions"><div class="mk-content">' +
      '<table class="mk-versions"><thead><tr><th>Version</th><th>Date</th><th>Taille</th><th></th></tr></thead>' +
      '<tbody id="mkVersions"><tr><td>' + esc(item.version) + '</td><td>' + date(item.updated_at) +
      '</td><td>' + size(item.file_size) + '</td><td><a class="link" href="' + esc(item.url || '#') + '" download>telecharger</a></td></tr></tbody></table>' +
    '</div></div>' +

    '<div class="mk-panel" data-panel="talk">' +
      '<div data-thread="extension/' + esc(item.slug || item.id) + '"></div>' +
    '</div>';

    root.querySelectorAll('.mk-tab').forEach(function (t) {
      t.addEventListener('click', function () {
        root.querySelectorAll('.mk-tab').forEach(function (x) { x.classList.remove('active'); });
        root.querySelectorAll('.mk-panel').forEach(function (x) { x.classList.remove('active'); });
        t.classList.add('active');
        var pane = root.querySelector('.mk-panel[data-panel="' + t.getAttribute('data-panel') + '"]');
        if (pane) pane.classList.add('active');
      });
    });

    // le fil de discussion, une fois la fiche montee
    var s = document.createElement('script');
    s.src = '/assets/js/discussion.js';
    document.body.appendChild(s);

    // les autres versions du meme slug
    fetch('/api/db/catalog?slug=eq.' + encodeURIComponent(item.slug) + '&order=version.desc&limit=20')
      .then(function (r) { return r.ok ? r.json() : []; })
      .then(function (rows) {
        if (!Array.isArray(rows) || rows.length < 2) return;
        var tb = document.getElementById('mkVersions');
        if (!tb) return;
        tb.innerHTML = rows.map(function (v) {
          var u = /^https?:/i.test(v.storage_path || '') ? v.storage_path : '/api/files/' + v.storage_path;
          return '<tr><td>' + esc(v.version) + '</td><td>' + date(v.updated_at) + '</td><td>' +
                 size(v.file_size) + '</td><td><a class="link" href="' + esc(u) + '" download>telecharger</a></td></tr>';
        }).join('');
      })
      .catch(function () {});
  }

  function fail(msg) {
    root.innerHTML = '<div class="mk-error"><b>' + esc(msg) + '</b>' +
      '<a class="link" href="/extensions/">Retour au catalogue</a></div>';
  }

  if (!id && !slug) { fail('Aucune extension demandee.'); return; }

  var url = id ? '/api/catalog/' + encodeURIComponent(id)
               : '/api/db/catalog?slug=eq.' + encodeURIComponent(slug) + '&limit=1';

  fetch(url, { headers: { accept: 'application/json' } })
    .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
    .then(function (j) {
      var item = j.item || (Array.isArray(j) ? j[0] : j);
      if (!item) throw new Error('vide');
      if (!item.url && item.storage_path) {
        item.url = /^https?:/i.test(item.storage_path) ? item.storage_path : '/api/files/' + item.storage_path;
      }
      if (typeof item.tags === 'string') { try { item.tags = JSON.parse(item.tags); } catch (e) { item.tags = []; } }
      render(item);
    })
    .catch(function () { fail("Cette extension est introuvable, ou le catalogue ne repond pas."); });
})();
