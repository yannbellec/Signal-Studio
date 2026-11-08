/* ============================================================
   marketplace.js - la fiche desizee

   /extensions/item/?id=<uuid>  ou  ?slug=<slug>

   Bandeau d'identite, cinq onglets, colonne de metadonnees.
   Une fiche pending ou rejectede reste accessible a son auteur
   et aux administrateurs, avec un bandeau qui dit pourquoi ; le
   filtrage reel se fait cote serveur.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var root = document.getElementById('mkRoot');
  if (!root) return;

  var q = new URLSearchParams(location.search);
  var id = q.get('id'), slug = q.get('slug');
  var current = null;

  /* Une extension execute du Python avec les droits de l'utilisateur.
     L'avertissement se lit avant le bouton de telechargement, jamais apres. */
  function security(it) {
    if (it.kind !== 'extension') return '';
    return '<div class="mk-security">' +
      '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">' +
        '<path d="M12 3 3 7v6c0 4.5 3.8 8.7 9 10 5.2-1.3 9-5.5 9-10V7l-9-4Z"/>' +
        '<path d="M12 9v4M12 16h.01"/></svg>' +
      '<div><b>Extensions run with your permissions.</b> This one can read and ' +
      'write your files and access the network. Install it only if you trust ' +
      'its author. <a href="/extensions/authoring/">How extensions work</a></div>' +
    '</div>';
  }

  function stateBanners(it) {
    var out = '';
    if (it.deprecated) {
      out += '<div class="mk-banner rejected"><b>Deprecated.</b> ' +
        (it.deprecated_note ? M.esc(it.deprecated_note) + ' ' : '') +
        (it.superseded_by
          ? 'Use <a class="link" href="/extensions/item/?id=' + encodeURIComponent(it.superseded_by) + '">the replacement</a> instead.'
          : 'The author no longer maintains it.') + '</div>';
    }
    if (it.visibility === 'draft') {
      out += '<div class="mk-banner pending"><b>Draft.</b> Only you can see this. ' +
        'Set it to public in your account when it is ready.</div>';
    } else if (it.visibility === 'unlisted') {
      out += '<div class="mk-banner pending"><b>Unlisted.</b> Reachable by direct link, ' +
        'but it never appears in the catalogue or in search.</div>';
    }
    return out;
  }

  function banner(it) {
    if (it.approved === 1) return '';
    if (it.approved === -1) {
      return '<div class="mk-banner rejected"><b>Rejected.</b> ' +
             (it.review_note ? M.esc(it.review_note) : 'No reason recorded.') +
             ' This entry is not visible to the public.</div>';
    }
    return '<div class="mk-banner pending"><b>Awaiting review.</b> ' +
           'This entry is not in the public marketplace yet. ' +
           'You can see it because you are its author or a moderator.</div>';
  }

  /* Matrice de compatibilite : ce qui marche, ce qui ne marche pas,
     compare a la version courante de l'application. */
  var APP_VERSION = '0.9.0';
  function cmpVer(a, b) {
    var A = String(a || '0').split('.').map(Number), B = String(b || '0').split('.').map(Number);
    for (var i = 0; i < 3; i++) { if ((A[i] || 0) !== (B[i] || 0)) return (A[i] || 0) - (B[i] || 0); }
    return 0;
  }
  function compat(it) {
    var minOk = !it.min_app || cmpVer(APP_VERSION, it.min_app) >= 0;
    var maxOk = !it.max_app || cmpVer(APP_VERSION, it.max_app) <= 0;
    var rows = [
      ['Signal Studio', (it.min_app ? '&ge; ' + M.esc(it.min_app) : 'any') +
        (it.max_app ? ' and &le; ' + M.esc(it.max_app) : ''),
        minOk && maxOk],
      ['Windows', (it.platforms || []).indexOf('windows') !== -1 ? 'supported' : 'not declared',
        (it.platforms || []).indexOf('windows') !== -1],
      ['macOS', (it.platforms || []).indexOf('macos') !== -1 ? 'supported' : 'not declared',
        (it.platforms || []).indexOf('macos') !== -1],
      ['Linux', (it.platforms || []).indexOf('linux') !== -1 ? 'supported' : 'not declared',
        (it.platforms || []).indexOf('linux') !== -1],
    ];
    return '<table class="mk-compat">' + rows.map(function (r) {
      return '<tr><td>' + r[0] + '</td><td class="' + (r[2] ? 'mk-ok' : 'mk-no') + '">' +
        (r[2] ? '&check; ' : '&mdash; ') + r[1] + '</td></tr>';
    }).join('') + '</table>' +
    (minOk && maxOk ? '' :
      '<div style="font-size:12px;color:#a3341f;margin-top:8px;line-height:1.5">' +
      'Your current release (' + APP_VERSION + ') does not satisfy this requirement.</div>');
  }

  function links(it) {
    var rows = [
      ['Report a problem', it.issues_url],
      ['Source repository', it.repo_url],
      ['Homepage', it.homepage],
    ].filter(function (r) { return r[1]; })
     .map(function (r) { return '<a href="' + M.esc(r[1]) + '" rel="noopener">' + r[0] + '</a>'; });
    rows.push('<a href="' + M.esc(it.url || '#') + '" download>Download the file</a>');
    rows.push('<a href="/docs/card-authoring/">Authoring a card</a>');
    return rows.join('');
  }

  function render(it) {
    current = it;
    document.title = it.name + ' - Signal Studio Marketplace';
    var cats = (it.categories || []).map(function (c) { return '<span>' + M.esc(c) + '</span>'; }).join('');
    var tags = (it.tags || []).map(function (t) { return '<span>' + M.esc(t) + '</span>'; }).join('');

    root.innerHTML =
    banner(it) + stateBanners(it) + security(it) +
    '<nav class="doc-crumbs"><a href="/extensions/">Marketplace</a> &middot; ' +
      M.esc(it.kind) + ' &middot; ' + M.esc(it.name) + '</nav>' +

    '<header class="mk-hero">' +
      M.icon(it, 'mk-icon') +
      '<div>' +
        '<h1 class="mk-name">' + M.esc(it.name) + '</h1>' +
        '<div class="mk-pub">' +
          '<a href="/publisher/?slug=' + encodeURIComponent(it.publisher || '') + '"><b>' +
            M.esc(it.display_name || it.author_name || 'Anonymous') + '</b></a>' +
          '<span>|</span><span>' + M.n(it.downloads) + ' installs</span>' +
          '<span>|</span><span>' + M.stars(it.rating) +
            (it.rating_count ? ' (' + it.rating_count + ')' : ' (no reviews)') + '</span>' +
          '<span>|</span><span class="mk-free">Free</span>' +
          (it.license ? '<span>|</span><span>' + M.esc(it.license) + '</span>' : '') +
        '</div>' +
        '<p class="mk-summary">' + M.esc(it.summary || '') + '</p>' +
        '<div class="mk-actions">' +
          '<a class="btn btn-primary" href="' + M.esc(it.url || '#') + '" download id="mkDl">Download</a>' +
          '<a class="btn btn-secondary" href="#install-help">Trouble installing?</a>' +
        '</div>' +
      '</div>' +
    '</header>' +

    '<div class="mk-tabs">' +
      '<button class="mk-tab active" data-panel="details">Details</button>' +
      '<button class="mk-tab" data-panel="versions">Version history</button>' +
      '<button class="mk-tab" data-panel="reviews">Ratings and reviews</button>' +
      '<button class="mk-tab" data-panel="install">Installation</button>' +
      '<button class="mk-tab" data-panel="talk">Questions</button>' +
    '</div>' +

    /* --- Details --- */
    '<div class="mk-panel active" data-panel="details"><div class="mk-body">' +
      '<div class="mk-content">' +
        ((it.screenshots || []).length
          ? '<div class="mk-gallery">' + it.screenshots.map(function (u) {
              var src = /^(https?:)?\//.test(u) ? u : '/api/files/' + u;
              return '<a href="' + M.esc(src) + '" target="_blank" rel="noopener"><img src="' + M.esc(src) + '" alt="Screenshot of ' + M.esc(it.name) + '" loading="lazy" /></a>';
            }).join('') + '</div>' : '') +
        (it.readme ? M.md(it.readme)
                   : (it.description ? M.md(it.description)
                                     : '<p>No description yet.</p>')) +
      '</div>' +
      '<aside class="mk-side">' +
        (cats ? '<section><h5>Categories</h5><div class="mk-tags">' + cats + '</div></section>' : '') +
        (tags ? '<section><h5>Tags</h5><div class="mk-tags">' + tags + '</div></section>' : '') +
        '<section><h5>Works with</h5>' + compat(it) + '</section>' +
        (it.kind === 'workflow' && (it.dependencies || []).length
          ? '<section><h5>Reproducibility</h5>' +
            '<div style="font-size:12.5px;color:var(--ink-2);line-height:1.55;margin-bottom:10px">' +
            'This workflow ran with these exact card versions. Installing them ' +
            'reproduces the analysis, not an approximation of it.</div>' +
            '<div class="mk-deps" data-reproducibility>' +
            it.dependencies.map(function (d) {
              var m = String(d).match(/^(.+?)\s*(>=|==|>)\s*(.+)$/);
              var name = m ? m[1].trim() : String(d).trim();
              var ver = m ? m[3].trim() : '';
              return '<div class="mk-dep">' +
                '<a class="link" href="/extensions/?q=' + encodeURIComponent(name) + '">' +
                M.esc(name) + '</a>' +
                (ver ? '<span class="v">' + M.esc(ver) + '</span>' : '<span class="v">any</span>') +
              '</div>';
            }).join('') + '</div></section>'
          : '') +
        ((it.dependencies || []).length && it.kind !== 'workflow'
          ? '<section><h5>Requires</h5><div class="mk-deps">' +
            it.dependencies.map(function (d) {
              var parts = String(d).split(/(>=|==|>)/);
              return '<div class="mk-dep"><span>' + M.esc(parts[0].trim()) + '</span>' +
                (parts.length > 2 ? '<span class="v">' + M.esc(parts[1] + parts[2]) + '</span>' : '') +
              '</div>';
            }).join('') + '</div>' +
            '<div style="font-size:12px;color:var(--ink-4);margin-top:8px;line-height:1.5">' +
            'These must be installed for this entry to run.</div></section>' : '') +
        '<section><h5>Resources</h5>' + links(it) + '</section>' +
        '<section><h5>Details</h5><dl>' +
          '<dt>version</dt><dd>' + M.esc(it.version) + '</dd>' +
          '<dt>published</dt><dd>' + M.date(it.created_at) + '</dd>' +
          '<dt>updated</dt><dd>' + M.date(it.updated_at) + '</dd>' +
          '<dt>publisher</dt><dd>' + M.esc(it.display_name || it.author_name) + '</dd>' +
          '<dt>identifier</dt><dd><code style="font-size:11px">' +
            M.esc(it.unique_id || (it.publisher + '.' + it.slug)) + '</code></dd>' +
          '<dt>size</dt><dd>' + M.size(it.file_size) + '</dd>' +
          '<dt>licence</dt><dd>' + M.esc(it.license || '-') + '</dd>' +
          '<dt>report</dt><dd><a class="link" href="#" id="mkReport">Report a problem</a></dd>' +
        '</dl></section>' +
        (it.sha256 ? '<section><h5>Checksum</h5><dl><dt>sha256</dt><dd><code style="font-size:10px">' +
          M.esc(it.sha256) + '</code></dd></dl></section>' : '') +
      '</aside>' +
    '</div></div>' +

    /* --- Versions --- */
    '<div class="mk-panel" data-panel="versions"><div class="mk-content">' +
      (it.changelog ? '<h2>Release notes</h2>' + M.md(it.changelog) : '') +
      '<h2>All versions</h2>' +
      '<table class="mk-versions"><thead><tr><th>Version</th><th>Date</th><th>Size</th><th>Status</th><th></th></tr></thead>' +
      '<tbody id="mkVersions"><tr><td colspan="5" style="color:var(--ink-3)">Loading…</td></tr></tbody></table>' +
    '</div></div>' +

    /* --- Avis --- */
    '<div class="mk-panel" data-panel="reviews"><div class="mk-body">' +
      '<div class="mk-content">' +
        '<div class="mk-rating-big">' +
          '<div class="num">' + (it.rating ? it.rating.toFixed(1) : '-') + '</div>' +
          '<div>' + M.stars(it.rating) +
            '<div style="font-size:13px;color:var(--ink-3);margin-top:4px">' +
            (it.rating_count || 0) + ' reviews</div></div>' +
        '</div>' +
        '<div id="mkReviewForm"></div>' +
        '<div id="mkReviews"><p style="color:var(--ink-3)">Loading reviews…</p></div>' +
      '</div>' +
      '<aside class="mk-side"><section><h5>What matters</h5>' +
        '<p style="font-size:13px;color:var(--ink-3);line-height:1.6">Say what you ran it on, ' +
        'which data, and what worked or did not. A rating without context helps nobody.</p>' +
      '</section></aside>' +
    '</div></div>' +

    /* --- Installation --- */
    '<div class="mk-panel" data-panel="install"><div class="mk-content" id="install-help">' +
      '<h2>Install</h2>' +
      '<p>Download the file, then in Signal Studio open <b>Builder &rarr; Market</b> and drag the file into the window. The entry appears in the palette at once.</p>' +
      '<h2>Where the file goes</h2>' +
      '<p>On macOS in <code>~/Library/Application Support/Signal Studio/' + M.esc(it.kind) + 's/user/' + M.esc(it.slug) + '/</code>, on Windows under <code>%APPDATA%\\Signal Studio\\</code>. You can open the folder and read the code: nothing is compiled.</p>' +
      '<h2>Check what you downloaded</h2>' +
      (it.sha256
        ? '<p>Compare the checksum shown on the right with <code>shasum -a 256 &lt;file&gt;</code> on macOS, or <code>certutil -hashfile &lt;file&gt; SHA256</code> on Windows.</p>'
        : '<p>This version has no published checksum.</p>') +
      '<h2>It does not work</h2>' +
      '<p>Check the minimum version required (' + M.esc(it.min_app || '0.9.0') + ') in <b>Help &rarr; About</b>. If the problem stays, ask in the Questions tab.</p>' +
    '</div></div>' +

    /* --- Questions --- */
    '<div class="mk-panel" data-panel="talk">' +
      '<div data-thread="item/' + M.esc(it.unique_id || it.id) + '"></div>' +
    '</div>' +

    '<section id="mkRelated" style="margin-top:56px;padding-top:34px;border-top:1px solid var(--line)"></section>';

    root.querySelectorAll('.mk-tab').forEach(function (t) {
      t.addEventListener('click', function () {
        root.querySelectorAll('.mk-tab').forEach(function (x) { x.classList.remove('active'); });
        root.querySelectorAll('.mk-panel').forEach(function (x) { x.classList.remove('active'); });
        t.classList.add('active');
        var pane = root.querySelector('.mk-panel[data-panel="' + t.getAttribute('data-panel') + '"]');
        if (pane) pane.classList.add('active');
      });
    });

    document.getElementById('mkDl').addEventListener('click', function () {
      M.api('/catalog/' + encodeURIComponent(it.id) + '/download', { method: 'POST' }).catch(function () {});
    });

    /* Le bouton d'edition n'apparait que pour l'auteur ou un
       moderateur. Le controle qui compte est cote serveur ; ceci
       evite seulement d'afficher un bouton qui echouerait. */
    M.api('/me').then(function (who) {
      var me = who.user;
      if (!me) return;
      if (me.id === it.author_id || me.admin) {
        var eb = document.getElementById('mkEdit');
        if (eb) {
          eb.style.display = '';
          eb.addEventListener('click', function () {
            if (window.ItemEditor) ItemEditor.open(it, function () { location.reload(); });
          });
        }
      }
    }).catch(function () {});

    var s = document.createElement('script');
    s.src = '/assets/js/discussion.js';
    document.body.appendChild(s);

    loadVersions(it);
    loadReviews(it);
    loadRelated(it);
    bindReport(it);
  }

  async function loadVersions(it) {
    var tb = document.getElementById('mkVersions');
    try {
      var r = await M.api('/catalog/' + encodeURIComponent(it.id) + '/versions');
      var rows = r.items && r.items.length ? r.items : [it];
      tb.innerHTML = rows.map(function (v, i) {
        var current = v.id === it.id;
        return '<tr' + (current ? ' class="mk-ver-current"' : '') + '>' +
          '<td><b>' + M.esc(v.version) + '</b>' +
            (current ? ' <span style="font-family:var(--mono);font-size:10px;color:var(--blue)">viewing</span>' : '') +
            (i === 0 && !v.deprecated ? ' <span style="font-family:var(--mono);font-size:10px;color:#2e7d32">latest</span>' : '') +
            (v.deprecated ? ' <span class="mk-deprecated">deprecated</span>' : '') + '</td>' +
          '<td>' + M.date(v.updated_at) + '</td>' +
          '<td>' + M.size(v.file_size) + '</td>' +
          '<td>' + M.esc(v.min_app ? '&ge; ' + v.min_app : '-') + '</td>' +
          '<td>' + (current ? '<span style="color:var(--ink-4)">current</span>'
                            : '<a class="link" href="/extensions/item/?id=' + encodeURIComponent(v.id) + '">open</a>') +
          '</td></tr>';
      }).join('');
    } catch (e) {
      tb.innerHTML = '<tr><td colspan="5" style="color:var(--ink-3)">History unavailable.</td></tr>';
    }
  }

  /* ---------- entrees liees ---------- */
  async function loadRelated(it) {
    var box = document.getElementById('mkRelated');
    if (!box) return;
    try {
      var r = await M.api('/catalog/' + encodeURIComponent(it.id) + '/related');
      var items = (r.items || []).filter(function (x) { return x.id !== it.id; });
      if (!items.length) { box.style.display = 'none'; return; }
      box.innerHTML = '<h2 style="font-size:21px;font-weight:400;margin:0 0 14px;letter-spacing:-0.02em">Related</h2>' +
        '<div class="mk-grid">' + items.map(function (x) {
          return '<a class="mk-tile" href="/extensions/item/?id=' + encodeURIComponent(x.id) + '">' +
            M.icon(x, 'mk-tile-icon') +
            '<div class="mk-tile-name">' + M.esc(x.name) + '</div>' +
            '<div class="mk-tile-pub">' + M.esc(x.display_name || x.author_name || '') + '</div>' +
            '<div class="mk-tile-meta"><span>' + M.esc(x.kind) + '</span>' +
            '<span class="mk-dl">' + M.n(x.downloads) + '</span></div></a>';
        }).join('') + '</div>';
    } catch (e) { box.style.display = 'none'; }
  }

  /* ---------- signalement ---------- */
  function bindReport(it) {
    var link = document.getElementById('mkReport');
    if (!link) return;
    link.addEventListener('click', function (e) {
      e.preventDefault();
      if (!M.user()) { M.requireSignIn(); return; }
      var reason = prompt('What is the problem?\n\nmalware / broken / misleading / licence / other');
      if (!reason) return;
      var detail = prompt('Anything more we should know? (optional)') || '';
      M.api('/catalog/' + encodeURIComponent(it.id) + '/report',
            { method: 'POST', body: { reason: reason, detail: detail } })
        .then(function () { (window.Toast ? Toast.info('Reported. A moderator will look at it.') : alert('Reported. A moderator will look at it.')); })
        .catch(function (err) { (window.Toast ? Toast.error('That did not work', { detail: err.message }) : alert(err.message)); });
    });
  }

  async function loadReviews(it) {
    var box = document.getElementById('mkReviews');
    var formBox = document.getElementById('mkReviewForm');
    try {
      var r = await M.api('/reviews/' + encodeURIComponent(it.id));
      var items = r.items || [];
      box.innerHTML = items.length ? items.map(function (v) {
        return '<div class="mk-review"><div class="mk-review-head">' +
          '<b>' + M.esc(v.author_name) + '</b>' + M.stars(v.rating) +
          (v.verified ? '<span class="mk-verified-review">installed it</span>' : '') +
          '<span>' + M.date(v.created_at) + '</span></div>' +
          '<div style="color:var(--ink-2);line-height:1.6">' + M.esc(v.body).replace(/\n/g, '<br />') + '</div></div>';
      }).join('') : '<p style="color:var(--ink-3)">No reviews yet.</p>';
    } catch (e) {
      box.innerHTML = '<p style="color:var(--ink-3)">Reviews are not answering right now.</p>';
    }

    M.onClerk(function () {
      if (!M.user()) {
        formBox.innerHTML = '<div class="mk-rating-form"><p style="margin:0;color:var(--ink-3)">' +
          '<a class="link" href="#" onclick="Clerk.openSignIn();return false">Sign in</a> to leave a review.</p></div>';
        return;
      }
      if (formBox.dataset.built) return;
      formBox.dataset.built = '1';
      formBox.innerHTML = '<div class="mk-rating-form">' +
        '<div class="mk-star-pick">' + [1,2,3,4,5].map(function (i) {
          return '<button type="button" data-v="' + i + '">★</button>'; }).join('') + '</div>' +
        '<textarea rows="3" style="width:100%;padding:9px 11px;border:1px solid var(--line-2);border-radius:3px;font-family:var(--sans);font-size:14px" placeholder="What you ran it on, and what came out…"></textarea>' +
        '<button class="btn btn-primary" style="margin-top:10px;border-radius:3px" type="button">Publish my review</button></div>';

      var pick = 0;
      formBox.querySelectorAll('.mk-star-pick button').forEach(function (b) {
        b.addEventListener('click', function () {
          pick = +b.getAttribute('data-v');
          formBox.querySelectorAll('.mk-star-pick button').forEach(function (x, i) {
            x.classList.toggle('on', i < pick);
          });
        });
      });
      formBox.querySelector('.btn').addEventListener('click', async function () {
        if (!pick) { (window.Toast ? Toast.info('Pick a rating from 1 to 5.') : alert('Pick a rating from 1 to 5.')); return; }
        try {
          await M.api('/reviews/' + encodeURIComponent(it.id), { method: 'POST',
            body: { rating: pick, body: formBox.querySelector('textarea').value } });
          location.reload();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });
  }

  function fail(msg) {
    root.innerHTML = '<div class="mk-error"><b>' + M.esc(msg) + '</b>' +
      '<a class="link" href="/extensions/">Back to the marketplace</a></div>';
  }

  if (!id && !slug) { fail('No entry requested.'); return; }

  M.onClerk(function () {
    if (root.dataset.loaded) return;
    root.dataset.loaded = '1';
    var url = id ? '/catalog/' + encodeURIComponent(id)
                 : '/db/catalog?slug=eq.' + encodeURIComponent(slug) + '&limit=1';
    M.api(url)
      .then(function (j) {
        var it = j.item || (Array.isArray(j) ? j[0] : j);
        if (!it) throw new Error('vide');
        if (!it.url && it.storage_path) {
          it.url = /^https?:/i.test(it.storage_path) ? it.storage_path : '/api/files/' + it.storage_path;
        }
        ['tags', 'categories', 'platforms', 'dependencies', 'screenshots'].forEach(function (k) {
          if (typeof it[k] === 'string') { try { it[k] = JSON.parse(it[k]); } catch (e) { it[k] = []; } }
        });
        if (it.rating == null && it.rating_count) it.rating = it.rating_sum / it.rating_count;
        render(it);
      })
      .catch(function () { fail('That entry could not be found, or the catalogue is not answering.'); });
  });
})();
