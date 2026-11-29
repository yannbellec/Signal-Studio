/* ============================================================
   mk-common.js - le socle partage par le marketplace.
   Charge avant marketplace-browse, publish, admin et account.
   ============================================================ */
window.MK = (function () {
  'use strict';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  async function headers(extra) {
    var h = Object.assign({ 'content-type': 'application/json' }, extra || {});
    try {
      if (window.Clerk && window.Clerk.session) {
        var t = await window.Clerk.session.getToken();
        if (t) h.Authorization = 'Bearer ' + t;
      }
    } catch (e) {}
    return h;
  }

  async function api(path, opts) {
    opts = opts || {};
    var init = { method: opts.method || 'GET', headers: await headers(opts.headers) };
    if (opts.body !== undefined) init.body = JSON.stringify(opts.body);
    var r = await fetch('/api' + path, init);
    var data = null;
    try { data = await r.json(); } catch (e) {}
    if (!r.ok) {
      var e2 = new Error((data && data.error) || ('request failed (' + r.status + ')'));
      e2.status = r.status;
      throw e2;
    }
    return data;
  }

  function n(x) { return (x || 0).toLocaleString('en'); }

  function size(b) {
    if (!b) return '-';
    if (b < 1024) return b + ' B';
    if (b < 1048576) return Math.round(b / 1024) + ' KB';
    return (b / 1048576).toFixed(1) + ' MB';
  }

  function date(s) {
    if (!s) return '-';
    var d = new Date(String(s).replace(' ', 'T'));
    return isNaN(d) ? '-' : d.toLocaleDateString('en', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  function stars(rating) {
    if (!rating) return '<span style="color:var(--ink-4)">☆☆☆☆☆</span>';
    var full = Math.round(rating);
    return '<span class="mk-stars">' + '★'.repeat(full) + '☆'.repeat(5 - full) + '</span>';
  }

  /* Picture of an entry, always its own: its icon, else the figure of its paper, else the view
     of its own instrument window. Nothing is shared between entries: without one, its initial. */
  function iconSrc(it){
    if(it.icon_url) return it.icon_url;
    var k=String(it.kind||'').toLowerCase(), s=it.slug?encodeURIComponent(it.slug):'';
    if(s&&k==='paper') return '/assets/img/papers/'+s+'.png';
    if(s&&k==='instrument') return '/assets/img/instruments/icon-'+s+'.png';
    return '';
  }
  window.ssIconFail = window.ssIconFail || function (img) {
    var s = document.createElement('span'); s.className = 'ph'; s.textContent = img.getAttribute('data-ab') || '';
    img.replaceWith(s);
  };
  function icon(item, cls) {
    var first = esc((item.name || '?').slice(0, 1).toUpperCase());
    var src = iconSrc(item);
    if (src) {
      return '<div class="' + cls + '"><img src="' + esc(src) + '" alt="" loading="lazy" data-ab="' + first +
             '" onerror="ssIconFail(this)" /></div>';
    }
    return '<div class="' + cls + '"><span class="ph">' + first + '</span></div>';
  }

  /* Markdown leger. Le texte vient d'un utilisateur, donc il est
     echappe d'abord et on ne rend que ce qu'on a decide de rendre. */
  function md(src) {
    var out = esc(src || '').split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^#{1,3} /.test(b)) return '<h2>' + b.replace(/^#{1,3} /, '') + '</h2>';
      if (/^[-*] /m.test(b)) {
        return '<ul>' + b.split('\n').filter(function (l) { return /^[-*] /.test(l.trim()); })
                .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('') + '</ul>';
      }
      if (/^\d+\. /m.test(b)) {
        return '<ol>' + b.split('\n').filter(function (l) { return /^\d+\. /.test(l.trim()); })
                .map(function (l) { return '<li>' + l.trim().replace(/^\d+\. /, '') + '</li>'; }).join('') + '</ol>';
      }
      return '<p>' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('');
    return out.replace(/`([^`]+)`/g, '<code>$1</code>')
              .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
              .replace(/\[([^\]]+)\]\((https?:\/\/[^)]+)\)/g, '<a class="link" href="$2" rel="noopener">$1</a>');
  }

  function user() {
    return (window.Clerk && window.Clerk.user) ? window.Clerk.user : null;
  }

  // Lance fn des que Clerk est pret. Si Clerk ne charge pas (bloqueur,
  // reseau, apercu *.pages.dev ou la cle de production est refusee),
  // fn part quand meme apres 3 s en visiteur deconnecte : la page
  // s'affiche au lieu de rester sur "Loading" pour toujours.
  function onClerk(fn) {
    var waited = 0, ranSignedOut = false;
    function ready() {
      if (window.Clerk && window.Clerk.loaded) { fn(); try { window.Clerk.addListener(fn); } catch (e) {} return; }
      waited += 120;
      if (waited >= 3000 && !ranSignedOut) { ranSignedOut = true; try { fn(); } catch (e) {} }
      if (waited < 30000) setTimeout(ready, 120);
    }
    ready();
  }

  function requireSignIn() {
    if (window.Clerk && window.Clerk.openSignIn) window.Clerk.openSignIn();
  }

  function slugify(s) {
    return String(s || '').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '')
      .replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 64);
  }

  /* Etiquette d'etat, la meme partout : marketplace, compte, admin. */
  function badge(approved) {
    if (approved === 1)  return '<span class="tag tag-ok">approved</span>';
    if (approved === -1) return '<span class="tag tag-red">rejected</span>';
    return '<span class="tag tag-wait">pending</span>';
  }

  /* Televersement d'un fichier vers R2, sous u/<compte>/<dossier>/.
     Le serveur refuse tout autre prefixe. Utilise par toutes les pages
     qui envoient une image : icone, captures, avatar, logo. */
  var IMAGE_TYPES = /^image\/(png|jpeg|webp|svg\+xml|gif)$/;
  async function upload(file, folder, opts) {
    opts = opts || {};
    var u = user();
    if (!u) throw new Error('Sign in first.');
    if (opts.image && !IMAGE_TYPES.test(file.type || '')) throw new Error('That file is not a PNG, JPEG, WebP, GIF or SVG image.');
    var max = opts.max || (opts.image ? 2 * 1048576 : 200 * 1048576);
    if (file.size > max) throw new Error('That file is larger than ' + size(max) + '.');
    var name = String(file.name || 'file').replace(/[^\w.-]/g, '_');
    var key = 'u/' + u.id + '/' + folder.replace(/^\/+|\/+$/g, '') + '/' + Date.now().toString(36) + '-' + name;
    var r = await fetch('/api/files/' + key, { method: 'PUT',
      headers: await headers({ 'content-type': file.type || 'application/octet-stream' }), body: file });
    var j = null; try { j = await r.json(); } catch (e) {}
    if (!r.ok) throw new Error((j && j.error) || ('Upload failed (' + r.status + ').'));
    return { key: j.key, url: '/api/files/' + j.key, size: j.size, sha256: j.sha256 };
  }

  /* Un champ image complet : apercu, bouton Choisir, bouton Retirer,
     et un champ URL pour qui prefere coller une adresse. bind() rend
     une fonction qui donne l'URL finale (televersee ou collee). */
  function imageField(id, label, current, hint) {
    return '<div class="pub-field cm-imgfield" id="' + id + '-wrap"><label for="' + id + '">' + esc(label) + '</label>' +
      '<div class="cm-img">' +
        '<div class="cm-img-prev" id="' + id + '-prev">' + (current ? '<img src="' + esc(current) + '" alt="" />' : 'No image') + '</div>' +
        '<div class="cm-img-txt">' +
          '<span>' + esc(hint || 'PNG, JPEG, WebP or SVG, square, 2 MB max.') + '</span>' +
          '<div class="cm-img-btns">' +
            '<button type="button" class="btn btn-secondary btn-sm" id="' + id + '-pick">' + (current ? 'Replace image' : 'Upload image') + '</button>' +
            '<button type="button" class="btn btn-ghost btn-sm" id="' + id + '-rm"' + (current ? '' : ' hidden') + '>Remove</button>' +
          '</div>' +
          '<input type="url" id="' + id + '" value="' + esc(current || '') + '" placeholder="or paste an image URL" />' +
          '<input type="file" id="' + id + '-file" accept="image/png,image/jpeg,image/webp,image/svg+xml,image/gif" hidden />' +
          '<span class="cm-img-msg" id="' + id + '-msg" role="status"></span>' +
        '</div></div></div>';
  }
  function bindImage(id, folder) {
    var url = document.getElementById(id), file = document.getElementById(id + '-file'),
        prev = document.getElementById(id + '-prev'), pick = document.getElementById(id + '-pick'),
        rm = document.getElementById(id + '-rm'), msg = document.getElementById(id + '-msg');
    function show(v) {
      prev.innerHTML = v ? '<img src="' + esc(v) + '" alt="" />' : 'No image';
      pick.textContent = v ? 'Replace image' : 'Upload image';
      rm.hidden = !v;
    }
    pick.addEventListener('click', function () { file.click(); });
    rm.addEventListener('click', function () { url.value = ''; show(''); });
    url.addEventListener('change', function () { show(url.value.trim()); });
    file.addEventListener('change', async function () {
      var f = file.files[0]; if (!f) return;
      msg.textContent = 'Uploading…';
      try { var up = await upload(f, folder, { image: true }); url.value = up.url; show(up.url); msg.textContent = ''; }
      catch (e) { msg.textContent = e.message; }
      file.value = '';
    });
    return function () { return url.value.trim(); };
  }

  return { esc: esc, api: api, headers: headers, n: n, size: size, date: date,
           stars: stars, icon: icon, md: md, user: user, onClerk: onClerk,
           requireSignIn: requireSignIn, slugify: slugify, badge: badge,
           upload: upload, imageField: imageField, bindImage: bindImage };
})();
