/* ============================================================
   thread.js - one discussion thread

   Nested replies, accepted answers, votes, and the moderation
   bar for anyone in ADMIN_IDS. The nesting is rebuilt client
   side from parent_id, because the API returns a flat list and
   a tree is a presentation concern.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var root = document.getElementById('thRoot');
  if (!root || !M) return;

  var id = new URLSearchParams(location.search).get('id');
  if (!id) {
    root.innerHTML = '<div class="mk-error"><b>No thread requested.</b>' +
      '<a class="link" href="/community/">Back to the forum</a></div>';
    return;
  }

  var post = null, replies = [], isMod = false, me = null;

  function when(iso) {
    if (!iso) return '';
    var d = new Date(String(iso).replace(' ', 'T'));
    if (isNaN(d)) return '';
    var s = Math.floor((Date.now() - d) / 1000);
    if (s < 60) return 'just now';
    if (s < 3600) return Math.floor(s / 60) + ' min ago';
    if (s < 86400) return Math.floor(s / 3600) + ' h ago';
    if (s < 604800) return Math.floor(s / 86400) + ' d ago';
    return d.toLocaleDateString();
  }

  /* ---------- l'arbre, reconstruit depuis parent_id ---------- */
  function tree(list) {
    var byId = {}, roots = [];
    list.forEach(function (r) { r._kids = []; byId[r.id] = r; });
    list.forEach(function (r) {
      if (r.parent_id && byId[r.parent_id]) byId[r.parent_id]._kids.push(r);
      else roots.push(r);
    });
    // La reponse acceptee remonte en tete, quel que soit son age.
    roots.sort(function (a, b) {
      if (a.accepted !== b.accepted) return b.accepted - a.accepted;
      return String(a.created_at).localeCompare(String(b.created_at));
    });
    return roots;
  }

  function replyHtml(r) {
    var mine = me && r.author_id === me.id;
    var canAccept = post && me && (post.author_id === me.id || isMod);
    return '<div class="reply' + (r.accepted ? ' accepted' : '') + '" data-depth="' +
        Math.min(r.depth || 0, 5) + '" data-reply="' + M.esc(r.id) + '">' +
      '<div class="post-byline">' +
        '<span class="avatar"></span>' +
        '<span class="author-link">' + M.esc(r.author_name || 'Anonymous') + '</span>' +
        '<span>' + when(r.created_at) + '</span>' +
        (r.accepted ? '<span class="reply-accepted-tag">accepted answer</span>' : '') +
      '</div>' +
      '<div class="post-body">' + window.MDEditor.render(r.body) + '</div>' +
      '<div class="reply-actions">' +
        '<button class="reply-vote" data-vote="' + M.esc(r.id) + '">' +
          '&#9650; <span>' + (r.vote_count || 0) + '</span></button>' +
        (post && !post.locked ? '<button class="act-btn" data-reply-to="' + M.esc(r.id) + '">Reply</button>' : '') +
        (canAccept
          ? '<button class="act-btn" data-accept="' + M.esc(r.id) + '">' +
            (r.accepted ? 'Unaccept' : 'Accept as answer') + '</button>' : '') +
        (isMod && !mine ? '<button class="act-btn danger" data-hide-reply="' + M.esc(r.id) + '">Hide</button>' +
          '<button class="act-btn danger" data-ban="' + M.esc(r.author_id) + '">Ban author</button>' : '') +
      '</div>' +
      '<div class="reply-form" data-form-for="' + M.esc(r.id) + '"></div>' +
      r._kids.map(replyHtml).join('') +
    '</div>';
  }

  function modBar() {
    if (!isMod) return '';
    return '<div class="mod-bar">' +
      '<span class="lbl">Moderate</span>' +
      '<button data-mod="' + (post.pinned ? 'unpin' : 'pin') + '">' +
        (post.pinned ? 'Unpin' : 'Pin') + '</button>' +
      '<button data-mod="' + (post.locked ? 'unlock' : 'lock') + '">' +
        (post.locked ? 'Unlock' : 'Lock') + '</button>' +
      '<button data-mod="category">Change category</button>' +
      '<button data-mod="merge">Merge into…</button>' +
      '<button class="danger" data-mod="hide">Hide thread</button>' +
      '<button class="danger" data-mod="ban">Ban author</button>' +
      '</div>';
  }

  function render() {
    var badges = '<div class="th-badges">' +
      (post.pinned ? '<span class="th-badge pinned">pinned</span>' : '') +
      (post.locked ? '<span class="th-badge locked">locked</span>' : '') +
      (post.resolved ? '<span class="th-badge resolved">resolved</span>' : '') +
      '<span class="th-badge cat">' + M.esc(post.category || 'general') + '</span>' +
      '</div>';

    root.innerHTML =
      '<nav class="doc-crumbs"><a href="/community/">Forum</a> / ' +
        M.esc(post.category || 'general') + '</nav>' +
      modBar() +
      '<article class="th-post">' +
        badges +
        '<h1 class="th-title">' + M.esc(post.title) + '</h1>' +
        '<div class="post-byline">' +
          '<span class="avatar"></span>' +
          '<span class="author-link">' + M.esc(post.author_name || 'Anonymous') + '</span>' +
          '<span>' + when(post.created_at) + '</span>' +
        '</div>' +
        '<div class="post-body">' + window.MDEditor.render(post.body) + '</div>' +
      '</article>' +

      (post.locked
        ? '<div class="beta-notice"><h4>This thread is locked</h4>' +
          '<p>A moderator closed it to new replies. The discussion stays readable.</p></div>'
        : '') +

      '<h2 style="font-size:19px;font-weight:400;margin:26px 0 4px">' +
        replies.length + (replies.length === 1 ? ' reply' : ' replies') + '</h2>' +
      '<div class="reply-tree">' + tree(replies).map(replyHtml).join('') + '</div>' +

      (post.locked ? '' :
        '<h2 style="font-size:19px;font-weight:400;margin:34px 0 12px">Add a reply</h2>' +
        '<div id="rootReply"></div>');

    bind();
    if (!post.locked) mountEditor(document.getElementById('rootReply'), '');
  }

  function mountEditor(host, parentId) {
    if (!host) return;
    if (!M.user()) {
      host.innerHTML = '<div class="composer-gate">' +
        '<a class="link" href="#" onclick="Clerk.openSignIn();return false">Sign in</a> to reply.</div>';
      return;
    }
    window.MDEditor.mount(host, {
      placeholder: parentId ? 'Reply to this…' : 'Write your reply. Markdown works.',
      submitLabel: 'Post reply',
      onSubmit: async function (text, clear) {
        try {
          await M.api('/forum/posts/' + encodeURIComponent(id) + '/replies',
                      { method: 'POST', body: { body: text, parent_id: parentId } });
          clear();
          await load();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      },
    });
  }

  function bind() {
    /* repondre a une reponse : l'editeur s'ouvre sous elle */
    root.querySelectorAll('[data-reply-to]').forEach(function (b) {
      b.addEventListener('click', function () {
        var rid = b.getAttribute('data-reply-to');
        var host = root.querySelector('[data-form-for="' + rid + '"]');
        if (host.dataset.open) { host.innerHTML = ''; delete host.dataset.open; return; }
        host.dataset.open = '1';
        mountEditor(host, rid);
      });
    });

    root.querySelectorAll('[data-vote]').forEach(function (b) {
      b.addEventListener('click', async function () {
        if (!M.user()) { M.requireSignIn(); return; }
        try {
          var r = await M.api('/forum/replies/' + encodeURIComponent(b.getAttribute('data-vote')) + '/vote',
                              { method: 'POST', body: {} });
          b.classList.toggle('on', r.voted);
          var n = b.querySelector('span');
          n.textContent = Math.max(0, (+n.textContent || 0) + (r.voted ? 1 : -1));
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });

    root.querySelectorAll('[data-accept]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var rid = b.getAttribute('data-accept');
        var already = b.textContent.trim() === 'Unaccept';
        try {
          await M.api('/forum/posts/' + encodeURIComponent(id) + '/accept',
                      { method: 'POST', body: { reply_id: already ? '' : rid } });
          await load();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });

    root.querySelectorAll('[data-hide-reply]').forEach(function (b) {
      b.addEventListener('click', async function () {
        if (!confirm('Hide this reply?')) return;
        try {
          await M.api('/forum/moderate/hide-reply/' + encodeURIComponent(b.getAttribute('data-hide-reply')),
                      { method: 'POST', body: { reason: prompt('Reason (logged):') || '' } });
          await load();
        } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
      });
    });

    root.querySelectorAll('[data-ban]').forEach(function (b) {
      b.addEventListener('click', function () { ban(b.getAttribute('data-ban')); });
    });

    root.querySelectorAll('[data-mod]').forEach(function (b) {
      b.addEventListener('click', function () { moderate(b.getAttribute('data-mod')); });
    });
  }

  async function ban(userId) {
    var reason = prompt('Reason for the suspension (sent to them):');
    if (reason === null) return;
    var days = prompt('For how many days? Leave empty for permanent.', '7');
    if (days === null) return;
    try {
      await M.api('/forum/moderate/ban/' + encodeURIComponent(userId),
                  { method: 'POST', body: { reason: reason, days: parseInt(days, 10) || 0 } });
      (window.Toast ? Toast.info('Done.') : alert('Done.'));
    } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
  }

  async function moderate(action) {
    var body = {};
    if (action === 'ban') return ban(post.author_id);
    if (action === 'merge') {
      var into = prompt('Thread id to merge this one into:');
      if (!into) return;
      body.into = into;
      action = 'merge';
    }
    if (action === 'category') {
      var c = prompt('Category: general, help, cards, workflows, bugs, showcase, meta', post.category);
      if (!c) return;
      body.category = c;
    }
    if (action === 'hide' && !confirm('Hide this thread from the forum?')) return;
    try {
      await M.api('/forum/moderate/' + action + '/' + encodeURIComponent(id),
                  { method: 'POST', body: body });
      if (action === 'merge' || action === 'hide') { location.href = '/community/'; return; }
      await load();
    } catch (e) { (window.Toast ? Toast.error('That did not work', { detail: e.message }) : alert(e.message)); }
  }

  async function load() {
    try {
      var p = await M.api('/forum/posts/' + encodeURIComponent(id));
      post = p.item;
      if (!post) throw new Error('missing');
      if (post.merged_into) { location.href = '/community/thread/?id=' + post.merged_into; return; }
      document.title = post.title + ' - Signal Studio forum';
      var r = await M.api('/forum/posts/' + encodeURIComponent(id) + '/replies');
      replies = r.items || [];
      render();
    } catch (e) {
      root.innerHTML = '<div class="mk-error"><b>That thread could not be loaded.</b>' +
        '<a class="link" href="/community/">Back to the forum</a></div>';
    }
  }

  M.onClerk(async function () {
    me = M.user();
    if (root.dataset.loaded) return;
    root.dataset.loaded = '1';
    try { var who = await M.api('/me'); isMod = !!(who.user && who.user.admin); } catch (e) {}
    load();
  });
})();
