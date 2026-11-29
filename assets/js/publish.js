/* ============================================================
   publish.js — la page de publication

   Validation champ par champ, televersement de l'icone et du
   paquet vers R2, puis creation de l'entree. Toute soumission
   part avec approved = 0 : c'est le serveur qui l'impose, pas
   cette page, donc on ne peut pas le contourner depuis ici.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var form = document.getElementById('pubForm');
  if (!form) return;

  var $ = function (id) { return document.getElementById(id); };
  var uploaded = { file: null, icon: null, shots: [] };

  /* ---- regles de validation, une par champ ---- */
  var RULES = {
    name:      function () { return $('f-name').value.trim().length >= 2; },
    kind:      function () { return !!$('f-kind').value; },
    slug:      function () { return /^[a-z0-9][a-z0-9-]{1,63}$/.test($('f-slug').value.trim()); },
    display:   function () { return $('f-display').value.trim().length >= 2; },
    icon:      function () { return !!uploaded.icon; },
    summary:   function () { return $('f-summary').value.trim().length >= 10; },
    file:      function () { return !!uploaded.file; },
    readme:    function () { return $('f-readme').value.trim().length >= 300; },
    minapp:    function () { return /^\d+\.\d+/.test($('f-minapp').value.trim()); },
    license:   function () { return !!$('f-license').value; },
    platforms: function () { return platforms().length > 0; },
  };

  var FIELD_OF = {
    name: 'f-name', kind: 'f-kind', slug: 'f-slug', display: 'f-display',
    summary: 'f-summary', readme: 'f-readme', minapp: 'f-minapp', license: 'f-license',
  };

  function platforms() {
    return Array.prototype.slice.call(document.querySelectorAll('#platBoxes input:checked'))
      .map(function (b) { return b.value; });
  }

  function refresh() {
    var done = 0, total = 0;
    Object.keys(RULES).forEach(function (k) {
      total++;
      var ok = RULES[k]();
      if (ok) done++;
      var li = document.querySelector('#pubCheck li[data-k="' + k + '"]');
      if (li) {
        li.classList.toggle('ok', ok);
        li.querySelector('.mark').textContent = ok ? '✓' : '○';
      }
    });
    $('pubGo').disabled = done < total;
    $('pubGo').textContent = done < total
      ? 'Submit (' + done + '/' + total + ')'
      : 'Submit for review';

    // les etapes se marquent au fur et a mesure
    var groups = {
      identity: ['name', 'kind', 'slug', 'display', 'icon', 'summary'],
      file: ['file'], content: ['readme'],
      compat: ['minapp', 'license', 'platforms'], links: [],
    };
    Object.keys(groups).forEach(function (g) {
      var el = document.querySelector('.pub-step[data-step="' + g + '"]');
      if (!el) return;
      el.classList.toggle('done', groups[g].every(function (k) { return RULES[k](); }));
    });

    var pub = M.slugify($('f-display').value) || 'publisher';
    $('uidPrev').textContent = pub + '.' + (M.slugify($('f-slug').value) || 'identifier');
    $('sumCount').textContent = $('f-summary').value.length;
  }

  function markInvalid() {
    var first = null;
    Object.keys(FIELD_OF).forEach(function (k) {
      var el = $(FIELD_OF[k]);
      var wrap = el.closest('.pub-field');
      var bad = !RULES[k]();
      wrap.classList.toggle('invalid', bad);
      if (bad && !first) first = el;
    });
    return first;
  }

  /* ---- le nom propose un identifier, une seule fois ---- */
  var slugTouched = false;
  $('f-slug').addEventListener('input', function () { slugTouched = true; });
  $('f-name').addEventListener('input', function () {
    if (!slugTouched) $('f-slug').value = M.slugify($('f-name').value);
  });

  /* L'avertissement n'apparait que pour une extension : c'est le seul
     type qui livre du code executable. */
  $('f-kind').addEventListener('change', function () {
    var w = $('pubExtWarn');
    if (w) w.style.display = $('f-kind').value === 'extension' ? 'flex' : 'none';
  });

  form.addEventListener('input', refresh);
  form.addEventListener('change', refresh);

  /* Arriving from the app (right-click a card > Publish on eeg.studio...): the app passes
     what card.json already says, so the person only adds the file, the icon and the readme. */
  (function prefillFromApp() {
    var q = new URLSearchParams(window.location.search);
    var set = function (id, key, max) {
      var v = (q.get(key) || '').slice(0, max);
      if (v && $(id) && !$(id).value) $(id).value = v;
    };
    var kind = q.get('kind');
    if (kind && $('f-kind').querySelector('option[value="' + kind.replace(/[^a-z]/g, '') + '"]')) {
      $('f-kind').value = kind;
      $('f-kind').dispatchEvent(new Event('change'));
    }
    set('f-name', 'name', 80);
    if (q.get('name') && !slugTouched) $('f-slug').value = M.slugify($('f-name').value);
    set('f-summary', 'summary', 300);
    set('f-minapp', 'min_app', 20);
  })();

  /* ---- icone ---- */
  $('f-icon').addEventListener('change', function (e) {
    var f = e.target.files[0];
    if (!f) return;
    if (f.size > 2 * 1024 * 1024) {
      $('pubStatus').innerHTML = '<b class="pub-bad">The icon must be under 2 MB.</b>';
      e.target.value = ''; return;
    }
    uploaded.icon = f;
    var url = URL.createObjectURL(f);
    $('iconPrev').innerHTML = '<img src="' + url + '" alt="" />';
    refresh();
  });

  /* ---- captures d'ecran : jusqu'a 8, dans l'ordre choisi ---- */
  function drawShots() {
    $('shotList').innerHTML = uploaded.shots.map(function (f, i) {
      return '<figure class="pub-shot"><img src="' + URL.createObjectURL(f) + '" alt="" />' +
        '<button type="button" class="btn btn-ghost btn-sm" data-shot-rm="' + i + '">Remove</button></figure>';
    }).join('');
    $('shotAdd').hidden = uploaded.shots.length >= 8;
  }
  $('shotAdd').addEventListener('click', function () { $('f-shots').click(); });
  $('f-shots').addEventListener('change', function (e) {
    var bad = [];
    Array.prototype.forEach.call(e.target.files, function (f) {
      if (uploaded.shots.length >= 8) return;
      if (!/^image\//.test(f.type) || f.size > 2 * 1024 * 1024) { bad.push(f.name); return; }
      uploaded.shots.push(f);
    });
    e.target.value = '';
    $('pubStatus').innerHTML = bad.length ? '<b class="pub-bad">Not added (not an image, or over 2 MB): ' + M.esc(bad.join(', ')) + '</b>' : '';
    drawShots();
  });
  $('shotList').addEventListener('click', function (e) {
    var b = e.target.closest('[data-shot-rm]'); if (!b) return;
    uploaded.shots.splice(+b.dataset.shotRm, 1); drawShots();
  });

  /* ---- paquet ---- */
  var drop = $('pubDrop');
  drop.addEventListener('click', function () { $('f-file').click(); });
  ['dragenter', 'dragover'].forEach(function (ev) {
    drop.addEventListener(ev, function (e) { e.preventDefault(); drop.classList.add('over'); });
  });
  ['dragleave', 'drop'].forEach(function (ev) {
    drop.addEventListener(ev, function (e) { e.preventDefault(); drop.classList.remove('over'); });
  });
  drop.addEventListener('drop', function (e) { take(e.dataTransfer.files[0]); });
  $('f-file').addEventListener('change', function (e) { take(e.target.files[0]); });

  function take(f) {
    if (!f) return;
    if (f.size > 200 * 1024 * 1024) { (window.Toast ? Toast.info('The file is over 200 MB.') : alert('The file is over 200 MB.')); return; }
    uploaded.file = f;
    $('fileRow').style.display = '';
    $('fileRow').innerHTML =
      '<div class="pub-file-row"><span class="grow">' + M.esc(f.name) + '</span>' +
      '<span>' + M.size(f.size) + '</span>' +
      '<button type="button" class="act-btn" id="rmFile">remove</button></div>';
    $('rmFile').addEventListener('click', function () {
      uploaded.file = null; $('fileRow').style.display = 'none'; refresh();
    });
    refresh();
  }

  /* ---- televersement vers R2 ---- */
  async function upload(file, key) {
    var h = await M.headers({ 'content-type': file.type || 'application/octet-stream' });
    var r = await fetch('/api/files/' + key, { method: 'PUT', headers: h, body: file });
    if (!r.ok) throw new Error('Upload failed (' + r.status + ').');
    return r.json();
  }

  function list(v) {
    return String(v || '').split(',').map(function (s) { return s.trim(); }).filter(Boolean);
  }

  /* ---- soumission ---- */
  $('pubGo').addEventListener('click', async function () {
    var u = M.user();
    if (!u) { M.requireSignIn(); return; }

    var first = markInvalid();
    if (first || !RULES.icon() || !RULES.file() || !RULES.platforms()) {
      if (first) { first.focus(); first.scrollIntoView({ block: 'center', behavior: 'smooth' }); }
      $('pubStatus').innerHTML = '<b class="pub-bad">Some required fields are missing.</b>';
      return;
    }

    var btn = $('pubGo');
    btn.disabled = true;
    var slug = M.slugify($('f-slug').value);
    var version = $('f-version').value.trim();
    var kind = $('f-kind').value;
    var base = 'u/' + u.id + '/' + kind + '/' + slug + '/' + version + '/';

    try {
      $('pubStatus').textContent = 'Uploading the icon…';
      var ic = await upload(uploaded.icon, base + 'icon-' + uploaded.icon.name.replace(/[^\w.-]/g, '_'));

      $('pubStatus').textContent = 'Uploading the package…';
      var fl = await upload(uploaded.file, base + uploaded.file.name.replace(/[^\w.-]/g, '_'));

      var shots = [];
      for (var si = 0; si < uploaded.shots.length; si++) {
        $('pubStatus').textContent = 'Uploading screenshot ' + (si + 1) + ' of ' + uploaded.shots.length + '…';
        var sf = uploaded.shots[si];
        var sk = await upload(sf, base + 'shot-' + (si + 1) + '-' + sf.name.replace(/[^\w.-]/g, '_'));
        shots.push('/api/files/' + sk.key);
      }

      $('pubStatus').textContent = 'Saving the entry…';
      var res = await M.api('/catalog', { method: 'POST', body: {
        kind: kind, slug: slug, version: version,
        name: $('f-name').value.trim(),
        summary: $('f-summary').value.trim(),
        description: $('f-summary').value.trim(),
        readme: $('f-readme').value,
        changelog: $('f-changelog').value,
        display_name: $('f-display').value.trim(),
        publisher: M.slugify($('f-display').value),
        icon_path: ic.key,
        screenshots: shots,
        storage_path: fl.key, file_name: uploaded.file.name,
        file_size: fl.size, sha256: fl.sha256,
        tags: list($('f-tags').value).slice(0, 12),
        categories: list($('f-cats').value).slice(0, 6),
        min_app: $('f-minapp').value.trim(),
        max_app: ($('f-maxapp') ? $('f-maxapp').value.trim() : ''),
        visibility: ($('f-visibility') ? $('f-visibility').value : 'public'),
        org_slug: ($('f-org') ? $('f-org').value : ''),
        license: $('f-license').value,
        platforms: platforms(),
        dependencies: list($('f-deps').value),
        repo_url: $('f-repo').value.trim(),
        homepage: $('f-home').value.trim(),
        issues_url: $('f-issues').value.trim(),
      }});

      $('pubStatus').innerHTML =
        '<b class="pub-good">Submitted.</b> Your entry is <b>pending</b> review. ' +
        'You can find it in <a class="link" href="/account/">your account</a>.';
      setTimeout(function () {
        location.href = '/extensions/item/?id=' + encodeURIComponent(res.item.id);
      }, 1600);
    } catch (e) {
      btn.disabled = false;
      $('pubStatus').innerHTML = '<b class="pub-bad">' + M.esc(e.message) + '</b>';
    }
  });

  /* ---- brouillon local ---- */
  var DRAFT = 'ss-publish-draft';
  $('pubDraft').addEventListener('click', function () {
    var d = {};
    form.querySelectorAll('input[type=text],input[type=url],select,textarea').forEach(function (el) {
      d[el.id] = el.value;
    });
    try { sessionStorage.setItem(DRAFT, JSON.stringify(d)); } catch (e) {}
    $('pubStatus').innerHTML = '<b>Draft saved</b> in this tab. Files are not kept.';
  });
  try {
    var d = JSON.parse(sessionStorage.getItem(DRAFT) || '{}');
    Object.keys(d).forEach(function (k) { var el = $(k); if (el) el.value = d[k]; });
    if (Object.keys(d).length) slugTouched = true;
  } catch (e) {}

  /* Les organisations dont on est membre alimentent le selecteur. */
  M.onClerk(async function () {
    var sel = $('f-org');
    if (sel && !sel.dataset.filled) {
      sel.dataset.filled = '1';
      try {
        var r = await M.api('/orgs');
        (r.items || []).forEach(function (o) {
          var opt = document.createElement('option');
          opt.value = o.slug; opt.textContent = o.name;
          sel.appendChild(opt);
        });
      } catch (e) {}
    }
  });

  M.onClerk(function () {
    var u = M.user();
    if (u && !$('f-display').value) {
      $('f-display').value = u.fullName || u.username || '';
      refresh();
    }
  });

  refresh();
})();
