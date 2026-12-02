/* ============================================================
   discussion.js - la section commentaires

   The same thread as the community page, mounted under a
   docs page or a marketplace entry. Same API, same database: a
   comment posted here appears in the forum, and
   the other way round. The subject is identified by data-thread.

       <div class="discussion-section" data-thread="docs/card-anatomy"></div>
   ============================================================ */
(function () {
  'use strict';

  var mounts = document.querySelectorAll('[data-thread]');
  if (!mounts.length) return;

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }

  function when(iso) {
    if (!iso) return '';
    var d = new Date(iso.replace(' ', 'T'));
    if (isNaN(d)) return '';
    var s = Math.floor((Date.now() - d) / 1000);
    if (s < 60) return "just now";
    if (s < 3600) return Math.floor(s / 60) + ' min';
    if (s < 86400) return Math.floor(s / 3600) + ' h';
    if (s < 604800) return Math.floor(s / 86400) + ' j';
    return d.toLocaleDateString();
  }

  async function headers() {
    var h = { 'content-type': 'application/json' };
    try {
      if (window.Clerk && window.Clerk.session) {
        var t = await window.Clerk.session.getToken();
        if (t) h.Authorization = 'Bearer ' + t;
      }
    } catch (e) {}
    return h;
  }

  function render(mount, thread, items) {
    var list = items.map(function (p) {
      return '<article class="post">' +
        '<div class="post-byline">' +
          '<span class="avatar"></span>' +
          '<span class="author-link">' + esc(p.author_name || 'Anonymous') + '</span>' +
          '<span>' + when(p.created_at) + '</span>' +
        '</div>' +
        (p.title ? '<div class="post-title">' + esc(p.title) + '</div>' : '') +
        '<div class="post-body">' + esc(p.body || '').replace(/\n/g, '<br />') + '</div>' +
      '</article>';
    }).join('');

    mount.innerHTML =
      '<div class="discussion-head">' +
        '<h2>Discussion</h2>' +
        '<span class="count">' + items.length + (items.length === 1 ? ' message' : ' messages') + '</span>' +
      '</div>' +
      '<div class="forum-wrap">' +
        '<div class="composer">' +
          '<textarea rows="3" placeholder="A question or a note about this page..."></textarea>' +
          '<div class="composer-row">' +
            '<button class="btn btn-primary" type="button">Publish</button>' +
            '<span class="count" data-composer-msg>Visible to everyone, under your account name.</span>' +
          '</div>' +
        '</div>' +
        '<div class="forum-list">' +
          (list || '<div class="forum-empty">Nobody has written here yet. Start the thread.</div>') +
        '</div>' +
      '</div>';

    var ta = mount.querySelector('textarea');
    var btn = mount.querySelector('.composer button');
    btn.addEventListener('click', async function () {
      var msg = mount.querySelector('[data-composer-msg]');
      function say(t) { if (msg) msg.textContent = t; }
      var body = ta.value.trim();
      if (!body) { say('Write a message first.'); ta.focus(); return; }
      if (!(window.Clerk && window.Clerk.user)) {
        say('Sign in to publish. Your text stays here.');
        if (window.Clerk && window.Clerk.openSignIn) window.Clerk.openSignIn();
        return;
      }
      btn.disabled = true;
      try {
        var r = await fetch('/api/forum/posts', {
          method: 'POST',
          headers: await headers(),
          body: JSON.stringify({ title: thread, body: body, kind: 'message' }),
        });
        if (r.ok) { ta.value = ''; load(mount, thread); }
        else say('Not published (error ' + r.status + '). Your text is still here, try again.');
      } catch (e) {
        say('Not published: the server is not answering. Your text is still here.');
      } finally { btn.disabled = false; }
    });
  }

  async function load(mount, thread) {
    try {
      var r = await fetch('/api/db/posts?title=eq.' + encodeURIComponent(thread) +
                          '&order=created_at.asc&limit=100');
      if (!r.ok) throw new Error(String(r.status));
      var items = await r.json();
      render(mount, thread, Array.isArray(items) ? items : []);
    } catch (e) {
      mount.innerHTML =
        '<div class="discussion-head"><h2>Discussion</h2></div>' +
        '<div class="forum-error"><b>The thread is not answering.</b>' +
        'Your connection or ours. Nothing has been lost.</div>';
    }
  }

  mounts.forEach(function (m) {
    m.classList.add('discussion-section');
    load(m, m.getAttribute('data-thread'));
  });
})();
