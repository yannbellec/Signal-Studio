/* ============================================================
   forum.js - the thread list

   Search, categories, states and sorts. Threads open on their own
   page rather than expanding in place, so a link to a discussion
   is a link someone else can follow.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  if (!M) return;

  var host = document.querySelector('.forum-list, .posts, #forumList');
  if (!host) {
    // La page community garde son propre rendu ; on n'ajoute que la
    // barre de recherche si le conteneur d'origine est absent.
    host = document.querySelector('.forum-wrap');
    if (!host) return;
    var list = document.createElement('div');
    list.className = 'forum-list';
    host.appendChild(list);
    host = list;
  }

  var state = { q: '', category: '', st: '', sort: 'recent' };

  function when(iso) {
    if (!iso) return '';
    var d = new Date(String(iso).replace(' ', 'T'));
    if (isNaN(d)) return '';
    var s = Math.floor((Date.now() - d) / 1000);
    if (s < 3600) return Math.max(1, Math.floor(s / 60)) + ' min ago';
    if (s < 86400) return Math.floor(s / 3600) + ' h ago';
    if (s < 604800) return Math.floor(s / 86400) + ' d ago';
    return d.toLocaleDateString();
  }

  function row(p) {
    return '<a class="post" style="display:block;text-decoration:none" ' +
        'href="/community/thread/?id=' + encodeURIComponent(p.id) + '">' +
      '<div class="th-badges" style="margin-bottom:6px">' +
        (p.pinned ? '<span class="th-badge pinned">pinned</span>' : '') +
        (p.locked ? '<span class="th-badge locked">locked</span>' : '') +
        (p.resolved ? '<span class="th-badge resolved">resolved</span>' : '') +
        '<span class="th-badge cat">' + M.esc(p.category || 'general') + '</span>' +
      '</div>' +
      '<div class="post-title">' + M.esc(p.title) + '</div>' +
      '<div class="post-byline" style="margin-top:6px">' +
        '<span class="author-link">' + M.esc(p.author_name || 'Anonymous') + '</span>' +
        '<span>' + when(p.last_activity || p.created_at) + '</span>' +
        '<span>' + (p.reply_count || 0) + (p.reply_count === 1 ? ' reply' : ' replies') + '</span>' +
        (p.vote_count ? '<span>' + p.vote_count + ' votes</span>' : '') +
      '</div>' +
    '</a>';
  }

  async function load() {
    if (window.Skeleton) Skeleton.rows(host, 6);
    else host.innerHTML = '<div class="forum-loading">Loading…</div>';
    var qs = new URLSearchParams();
    if (state.q) qs.set('q', state.q);
    if (state.category) qs.set('category', state.category);
    if (state.st) qs.set('state', state.st);
    qs.set('sort', state.sort);
    qs.set('limit', '60');
    try {
      var r = await M.api('/forum/posts?' + qs.toString());
      var items = r.items || [];
      host.innerHTML = items.length
        ? items.map(row).join('')
        : '<div class="forum-empty"><b>' +
          (state.q ? 'Nothing matches "' + M.esc(state.q) + '".' : 'No threads yet.') +
          '</b></div>';
    } catch (e) {
      host.innerHTML = '<div class="forum-error"><b>The forum is not answering.</b>' +
        'Your connection or ours. Nothing has been lost.</div>';
    }
  }

  var timer = null;
  var q = document.getElementById('fSearch');
  if (q) q.addEventListener('input', function () {
    clearTimeout(timer);
    timer = setTimeout(function () { state.q = q.value.trim(); load(); }, 260);
  });
  [['fCat', 'category'], ['fState', 'st'], ['fSort', 'sort']].forEach(function (pair) {
    var el = document.getElementById(pair[0]);
    if (el) el.addEventListener('change', function () { state[pair[1]] = el.value; load(); });
  });

  // La page community rafraichit la liste apres un nouveau fil.
  window.ForumList = { reload: load };
  load();
})();
