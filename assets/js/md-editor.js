/* ============================================================
   md-editor.js - the markdown composer

   A toolbar, a preview, code blocks, image paste and @ mention
   completion. Deliberately small: light markdown is enough for a
   support forum, and a full WYSIWYG would be a maintenance cost
   nobody asked for.

       MDEditor.mount(element, { placeholder, onSubmit })
   ============================================================ */
window.MDEditor = (function () {
  'use strict';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }

  /* Le rendu est volontairement restreint : on echappe d'abord, puis
     on n'autorise que ce qu'on a decide d'autoriser. */
  function render(src) {
    var out = esc(src || '');

    // blocs de code en premier, pour que rien d'autre ne les touche
    var blocks = [];
    out = out.replace(/```(\w*)\n([\s\S]*?)```/g, function (_, lang, code) {
      blocks.push('<div class="code-block"><div class="code-head">' +
        '<div class="code-head-left"><span>' + (lang || 'text') + '</span></div></div>' +
        '<pre class="code-body" style="margin:0">' + code.replace(/\n$/, '') + '</pre></div>');
      return '\u0000BLOCK' + (blocks.length - 1) + '\u0000';
    });

    out = out.split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^\u0000BLOCK\d+\u0000$/.test(b)) return b;
      if (/^&gt; /.test(b)) {
        return '<blockquote>' + b.split('\n').map(function (l) {
          return l.replace(/^&gt; ?/, ''); }).join('<br />') + '</blockquote>';
      }
      if (/^#{1,4} /.test(b)) {
        var lvl = b.match(/^#+/)[0].length;
        return '<h' + Math.min(lvl + 2, 6) + '>' + b.replace(/^#+ /, '') +
               '</h' + Math.min(lvl + 2, 6) + '>';
      }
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

    out = out
      .replace(/`([^`\n]+)`/g, '<code>$1</code>')
      .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
      .replace(/(^|\W)\*([^*\n]+)\*/g, '$1<i>$2</i>')
      .replace(/!\[([^\]]*)\]\((https?:\/\/[^)\s]+|\/api\/files\/[^)\s]+)\)/g,
               '<img src="$2" alt="$1" loading="lazy" class="md-img" />')
      .replace(/\[([^\]]+)\]\((https?:\/\/[^)\s]+|\/[^)\s]*)\)/g,
               '<a class="link" href="$2" rel="noopener">$1</a>')
      .replace(/(^|\s)@([a-z0-9][a-z0-9-]{1,39})/gi,
               '$1<a class="md-mention" href="/publisher/?slug=$2">@$2</a>');

    return out.replace(/\u0000BLOCK(\d+)\u0000/g, function (_, i) { return blocks[+i]; });
  }

  function mount(host, opts) {
    opts = opts || {};
    host.classList.add('md-editor');
    host.innerHTML =
      '<div class="md-tabs">' +
        '<button type="button" class="md-tab active" data-t="write">Write</button>' +
        '<button type="button" class="md-tab" data-t="preview">Preview</button>' +
        '<div class="md-tools">' +
          '<button type="button" class="md-tool" data-w="**" title="Bold">B</button>' +
          '<button type="button" class="md-tool" data-w="*" title="Italic"><i>I</i></button>' +
          '<button type="button" class="md-tool" data-w="`" title="Inline code">&lt;/&gt;</button>' +
          '<button type="button" class="md-tool" data-b="```" title="Code block">{ }</button>' +
          '<button type="button" class="md-tool" data-p="&gt; " title="Quote">&rdquo;</button>' +
          '<button type="button" class="md-tool" data-p="- " title="List">&bull;</button>' +
          '<button type="button" class="md-tool" data-link title="Link">&#128279;</button>' +
          '<label class="md-tool" title="Attach an image">&#128247;' +
            '<input type="file" accept="image/*" hidden class="md-file" /></label>' +
        '</div>' +
      '</div>' +
      '<div class="md-body">' +
        '<textarea class="md-text" rows="6" placeholder="' +
          esc(opts.placeholder || 'Write your message. Markdown works.') + '"></textarea>' +
        '<div class="md-preview" hidden></div>' +
        '<div class="md-mentions" hidden></div>' +
      '</div>' +
      '<div class="md-foot">' +
        '<span class="md-hint">Markdown supported. Paste or drop an image to attach it. ' +
          'Type @ to mention someone.</span>' +
        '<button type="button" class="btn btn-primary md-send">' + esc(opts.submitLabel || 'Post') + '</button>' +
      '</div>';

    var ta = host.querySelector('.md-text');
    var prev = host.querySelector('.md-preview');
    var menu = host.querySelector('.md-mentions');

    /* ---- onglets ---- */
    host.querySelectorAll('.md-tab').forEach(function (t) {
      t.addEventListener('click', function () {
        host.querySelectorAll('.md-tab').forEach(function (x) { x.classList.remove('active'); });
        t.classList.add('active');
        var isPrev = t.getAttribute('data-t') === 'preview';
        prev.hidden = !isPrev;
        ta.hidden = isPrev;
        if (isPrev) {
          prev.innerHTML = ta.value.trim()
            ? render(ta.value)
            : '<p style="color:var(--ink-4)">Nothing to preview yet.</p>';
        }
      });
    });

    /* ---- barre d'outils ---- */
    function wrap(before, after) {
      var s = ta.selectionStart, e = ta.selectionEnd;
      var sel = ta.value.slice(s, e);
      ta.value = ta.value.slice(0, s) + before + sel + (after || before) + ta.value.slice(e);
      ta.focus();
      ta.selectionStart = s + before.length;
      ta.selectionEnd = e + before.length;
    }
    function prefixLines(pfx) {
      var s = ta.selectionStart, e = ta.selectionEnd;
      var startLine = ta.value.lastIndexOf('\n', s - 1) + 1;
      var chunk = ta.value.slice(startLine, e);
      var replaced = chunk.split('\n').map(function (l) { return pfx + l; }).join('\n');
      ta.value = ta.value.slice(0, startLine) + replaced + ta.value.slice(e);
      ta.focus();
    }
    host.querySelectorAll('.md-tool').forEach(function (b) {
      if (b.dataset.w) b.addEventListener('click', function () { wrap(b.dataset.w); });
      if (b.dataset.b) b.addEventListener('click', function () { wrap('```\n', '\n```'); });
      if (b.dataset.p) b.addEventListener('click', function () {
        prefixLines(b.dataset.p.replace('&gt; ', '> ')); });
      if (b.hasAttribute('data-link')) b.addEventListener('click', function () {
        var url = prompt('Address:'); if (url) wrap('[', '](' + url + ')');
      });
    });

    /* ---- images : collage, glisser-deposer, bouton ---- */
    async function attach(file) {
      if (!file || !/^image\//.test(file.type)) return;
      if (file.size > 8 * 1024 * 1024) { (window.Toast ? Toast.error : alert)('Images must be under 8 MB.'); return; }
      var user = window.Clerk && window.Clerk.user;
      if (!user) { (window.Toast ? Toast.error : alert)('Sign in to attach an image.'); return; }

      var mark = '![uploading…]()';
      var at = ta.selectionStart;
      ta.value = ta.value.slice(0, at) + mark + ta.value.slice(at);

      try {
        var key = 'u/' + user.id + '/forum/' + Date.now() + '-' +
                  file.name.replace(/[^\w.-]/g, '_');
        var headers = { 'content-type': file.type };
        if (window.Clerk.session) {
          var tok = await window.Clerk.session.getToken();
          if (tok) headers.Authorization = 'Bearer ' + tok;
        }
        var r = await fetch('/api/files/' + key, { method: 'PUT', headers: headers, body: file });
        if (!r.ok) throw new Error('upload failed');
        var j = await r.json();
        ta.value = ta.value.replace(mark, '![' + file.name + '](/api/files/' + j.key + ')');
      } catch (e) {
        ta.value = ta.value.replace(mark, '');
        (window.Toast ? Toast.error : alert)('That image could not be attached.');
      }
    }

    ta.addEventListener('paste', function (e) {
      var items = (e.clipboardData || {}).items || [];
      for (var i = 0; i < items.length; i++) {
        if (items[i].type.indexOf('image') === 0) {
          e.preventDefault();
          attach(items[i].getAsFile());
          return;
        }
      }
    });
    ta.addEventListener('dragover', function (e) { e.preventDefault(); host.classList.add('over'); });
    ta.addEventListener('dragleave', function () { host.classList.remove('over'); });
    ta.addEventListener('drop', function (e) {
      e.preventDefault(); host.classList.remove('over');
      attach(e.dataTransfer.files[0]);
    });
    host.querySelector('.md-file').addEventListener('change', function (e) {
      attach(e.target.files[0]); e.target.value = '';
    });

    /* ---- completion des mentions ---- */
    var people = null, mentionAt = -1;
    async function loadPeople() {
      if (people) return people;
      try {
        var r = await fetch('/api/db/catalog?limit=200');
        var rows = await r.json();
        var seen = {};
        people = [];
        (Array.isArray(rows) ? rows : []).forEach(function (x) {
          if (x.publisher && !seen[x.publisher]) {
            seen[x.publisher] = 1;
            people.push({ slug: x.publisher, name: x.display_name || x.author_name });
          }
        });
      } catch (e) { people = []; }
      return people;
    }

    ta.addEventListener('input', async function () {
      var upto = ta.value.slice(0, ta.selectionStart);
      var m = upto.match(/@([a-z0-9-]*)$/i);
      if (!m) { menu.hidden = true; mentionAt = -1; return; }
      mentionAt = ta.selectionStart - m[0].length;
      var q = m[1].toLowerCase();
      var list = (await loadPeople())
        .filter(function (p) { return !q || p.slug.indexOf(q) === 0; }).slice(0, 6);
      if (!list.length) { menu.hidden = true; return; }
      menu.hidden = false;
      menu.innerHTML = list.map(function (p) {
        return '<button type="button" class="md-mention-item" data-slug="' + esc(p.slug) + '">' +
          '<b>@' + esc(p.slug) + '</b> <span>' + esc(p.name) + '</span></button>';
      }).join('');
      menu.querySelectorAll('.md-mention-item').forEach(function (b) {
        b.addEventListener('click', function () {
          var slug = b.getAttribute('data-slug');
          ta.value = ta.value.slice(0, mentionAt) + '@' + slug + ' ' + ta.value.slice(ta.selectionStart);
          menu.hidden = true;
          ta.focus();
        });
      });
    });

    /* ---- envoi ---- */
    host.querySelector('.md-send').addEventListener('click', function () {
      var v = ta.value.trim();
      if (!v) return;
      if (opts.onSubmit) opts.onSubmit(v, function () { ta.value = ''; prev.innerHTML = ''; });
    });

    // Ctrl/Cmd + Enter envoie, comme partout ailleurs
    ta.addEventListener('keydown', function (e) {
      if ((e.metaKey || e.ctrlKey) && e.key === 'Enter') {
        host.querySelector('.md-send').click();
      }
    });

    return { textarea: ta, value: function () { return ta.value; },
             clear: function () { ta.value = ''; }, render: render };
  }

  return { mount: mount, render: render };
})();
