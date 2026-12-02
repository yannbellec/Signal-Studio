/* ============================================================
   publish-edit.js: one submission, step by step (/publish/edit/)

   Eight steps: type, package, listing, description, media,
   compatibility, links, review. Each change is saved to the
   server a moment after it is made, and Next saves at once.
   The server is the only judge of what is valid: this page
   shows the errors it returns and never decides on its own.

   The same page shows the state of the submission (in review,
   changes requested, rejected, withdrawn, live), the reviewer's
   note, and the timeline with the messages between the author
   and the moderators.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var app = document.getElementById('pubApp');
  if (!app) return;
  var $ = function (id) { return document.getElementById(id); };
  var id = new URLSearchParams(location.search).get('id') || '';

  var STEPS = [
    ['type', 'Type'], ['package', 'Package'], ['listing', 'Listing'], ['description', 'Description'],
    ['media', 'Media'], ['compat', 'Compatibility'], ['links', 'Links'], ['review', 'Review'],
  ];
  var STEP_FIELDS = {
    type: ['kind'], package: ['file', 'code_ack'],
    listing: ['name', 'slug', 'version', 'display_name', 'summary', 'icon'],
    description: ['readme'], media: [],
    compat: ['min_app', 'max_app', 'license', 'platforms', 'visibility'],
    links: ['repo_url', 'homepage', 'issues_url'], review: ['agree'],
  };
  var KINDS = {
    card:       { label: 'Card', text: 'One processing step on the canvas, with typed ports and a generated interface.', ext: '.zip', hint: 'A zipped card folder containing card.json, and run.py for a Python card.' },
    extension:  { label: 'Extension', text: 'Adds a panel or a tool to the interface. Runs Python code with the user\'s permissions.', ext: '.zip', hint: 'A zipped folder containing card.json and the code it runs.' },
    workflow:   { label: 'Workflow', text: 'A complete pipeline: cards and their connections, ready to run on new data.', ext: '.sbuilder,.json,.ssflow,.sigs', hint: 'The pipeline exported from the canvas (.sbuilder).' },
    model:      { label: 'Model', text: 'Trained weights, or a model manifest, used by a card.', ext: '.onnx,.safetensors,.pt,.json', hint: 'ONNX, safetensors, PyTorch weights, or a JSON manifest.' },
    skin:       { label: 'Skin', text: 'A visual faceplate for a card.', ext: '.sscard,.json', hint: 'A card faceplate (.sscard).' },
    paper:      { label: 'Paper', text: 'A published EEG paper reproduced step by step: citation, dataset and pipeline.', ext: '.sspaper', hint: 'A .sspaper file. Its citation (DOI or URL) and its steps are read from it.' },
    instrument: { label: 'Instrument', text: 'A signed instrument package that drives a card.', ext: '.ssinstrument', hint: 'A signed .ssinstrument package.' },
  };
  var LICENSES = ['MIT', 'BSD-3-Clause', 'Apache-2.0', 'GPL-3.0', 'AGPL-3.0', 'LGPL-3.0', 'MPL-2.0', 'CC-BY-4.0', 'CC0-1.0', 'Proprietary'];
  var EDITABLE = { draft: 1, changes_requested: 1, rejected: 1, withdrawn: 1 };
  var EVENT = {
    created: 'Draft created', submitted: 'Submitted for review', resubmitted: 'Sent again for review',
    checks: 'Automated checks', approved: 'Approved and published', rejected: 'Rejected',
    changes_requested: 'Changes requested', withdrawn: 'Withdrawn from review', requeued: 'Back in the review queue',
    message: 'Message',
  };

  var S = { sub: null, v: null, events: [], base: null, item: null, owner: true, step: 'type', orgs: null };
  var saveTimer = null, saving = null, pending = {}, pendingKind;

  function d() { return S.sub.data; }
  function editable() { return S.owner && !!EDITABLE[S.sub.state]; }
  function status(t, bad) { $('pubStatus').innerHTML = t ? (bad ? '<b class="pub-bad">' + M.esc(t) + '</b>' : M.esc(t)) : ''; }
  function saved(t, bad) { var el = $('pubSaved'); if (el) { el.textContent = t; el.classList.toggle('bad', !!bad); } }
  function iconSrc(p) { return !p ? '' : (/^https?:/i.test(p) ? p : '/api/files/' + p); }
  function err(f) { return (S.v && S.v.errors && S.v.errors[f]) || ''; }

  /* ---- saving: debounced on typing, immediate on Next ---- */
  function queue(fields, kind) {
    Object.assign(pending, fields);
    Object.assign(S.sub.data, fields);
    if (kind !== undefined) { pendingKind = kind; S.sub.kind = kind; }
    saved('Unsaved changes');
    clearTimeout(saveTimer);
    saveTimer = setTimeout(flush, 1200);
  }
  async function flush(step) {
    clearTimeout(saveTimer);
    if (saving) await saving;
    if (!editable()) return true;
    var body = { data: pending };
    if (pendingKind !== undefined) body.kind = pendingKind;
    if (step) body.step = step;
    if (!Object.keys(pending).length && pendingKind === undefined && !step) return true;
    pending = {}; pendingKind = undefined;
    saved('Saving...');
    saving = (async function () {
      try {
        var r = await M.api('/submissions/' + encodeURIComponent(id), { method: 'PATCH', body: body });
        // Keep what was typed while the request was out.
        S.sub = Object.assign(r.submission, { data: Object.assign(r.submission.data, pending) });
        S.v = r.validation;
        saved('Saved ' + new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }));
        drawSide(); drawSteps();
        return true;
      } catch (e) {
        Object.assign(pending, body.data);
        if (body.kind !== undefined && pendingKind === undefined) pendingKind = body.kind;
        saved('Not saved: ' + e.message, true);
        return false;
      }
    })();
    var ok = await saving; saving = null;
    return ok;
  }
  window.addEventListener('beforeunload', function (e) {
    if (Object.keys(pending).length || pendingKind !== undefined) { flush(); e.preventDefault(); e.returnValue = ''; }
  });

  /* ---- fields ---- */
  function field(f, label, input, hint, req) {
    var e = err(f);
    return '<div class="pub-field' + (e && S.showErr ? ' invalid' : '') + '" data-field="' + f + '">' +
      '<label' + (/^<(input|select|textarea)/.test(input) ? ' for="f-' + f + '"' : '') + '>' + M.esc(label) + (req ? '<span class="req">*</span>' : '') + '</label>' +
      input + (hint ? '<div class="hint">' + hint + '</div>' : '') +
      '<div class="err">' + M.esc(e) + '</div></div>';
  }
  function text(f, opts) {
    opts = opts || {};
    var v = d()[f]; if (Array.isArray(v)) v = v.join(', ');
    return '<input type="' + (opts.url ? 'url' : 'text') + '" id="f-' + f + '" data-f="' + f + '"' +
      (opts.list ? ' data-list="1"' : '') + ' value="' + M.esc(v || '') + '"' +
      (opts.max ? ' maxlength="' + opts.max + '"' : '') + (opts.ph ? ' placeholder="' + M.esc(opts.ph) + '"' : '') +
      (opts.lock ? ' disabled' : '') + ' />';
  }
  function area(f, rows, ph) {
    return '<textarea id="f-' + f + '" data-f="' + f + '" rows="' + rows + '"' + (ph ? ' placeholder="' + M.esc(ph) + '"' : '') + '>' +
      M.esc(d()[f] || '') + '</textarea>';
  }
  function select(f, options, empty) {
    var v = d()[f] || '';
    return '<select id="f-' + f + '" data-f="' + f + '">' + (empty ? '<option value="">' + M.esc(empty) + '</option>' : '') +
      options.map(function (o) {
        var val = Array.isArray(o) ? o[0] : o, lab = Array.isArray(o) ? o[1] : o;
        return '<option value="' + M.esc(val) + '"' + (val === v ? ' selected' : '') + '>' + M.esc(lab) + '</option>';
      }).join('') + '</select>';
  }
  function box(f, label) {
    return '<label style="font-weight:400;display:flex;gap:8px;align-items:flex-start"><input type="checkbox" id="f-' + f + '" data-f="' + f + '" data-bool="1"' +
      (d()[f] ? ' checked' : '') + ' style="margin-top:3px" /> <span>' + label + '</span></label>';
  }

  function fieldset(n, title, body) {
    // The navigation stays outside the fieldset: a read-only
    // submission disables its fields, never its Back and Next.
    return '<fieldset class="pub-fieldset has-nav"' + (editable() ? '' : ' disabled') + '><legend>' + n + ' - ' + M.esc(title) + '</legend>' +
      '<div class="pub-fields">' + body + '</div></fieldset>' + nav();
  }
  function nav() {
    var i = STEPS.findIndex(function (s) { return s[0] === S.step; });
    var last = i === STEPS.length - 1;
    var resend = S.sub.submitted_at ? 'Send again for review' : 'Submit for review';
    return '<div class="pub-nav">' +
      (i > 0 ? '<button class="btn btn-secondary" type="button" data-go="' + STEPS[i - 1][0] + '">Back</button>' : '') +
      '<span class="grow"></span><span class="pub-saved" id="pubSaved">' + (editable() ? 'Saved' : 'Read only') + '</span>' +
      (last
        ? (editable() ? '<button class="btn btn-primary" type="button" id="pubSubmit">' + resend + '</button>' : '')
        : '<button class="btn btn-primary" type="button" data-next="' + STEPS[i + 1][0] + '">Next</button>') +
      '</div>';
  }

  /* ---- the steps ---- */
  var DRAW = {
    type: function () {
      var locked = S.sub.mode === 'version' || !!S.sub.item_id;
      return fieldset('01', 'Type',
        (locked ? '<p class="pub-note" style="margin:0">The type of an entry is fixed once it exists. This is a ' +
          M.esc((KINDS[S.sub.kind] || {}).label || S.sub.kind) + '.</p>' : '<p class="pub-note" style="margin:0">What are you publishing? The next steps adapt to it.</p>') +
        '<div class="pub-kinds" role="radiogroup" aria-label="Type">' +
        Object.keys(KINDS).map(function (k) {
          var on = S.sub.kind === k;
          return '<label class="pub-kind' + (on ? ' on' : '') + '"><span class="k"><input type="radio" name="kind" value="' + k + '"' +
            (on ? ' checked' : '') + (locked ? ' disabled' : '') + ' />' + M.esc(KINDS[k].label) + '</span>' +
            '<div class="x">' + M.esc(KINDS[k].text) + '</div><div class="f">' + M.esc(KINDS[k].ext) + '</div></label>';
        }).join('') + '</div>' +
        (err('kind') && S.showErr ? '<div class="pub-field invalid"><div class="err">' + M.esc(err('kind')) + '</div></div>' : ''));
    },

    package: function () {
      var k = KINDS[S.sub.kind] || { ext: '', hint: 'Choose a type first.' };
      var f = d().file;
      var body = field('file', 'Package',
        '<div class="pub-drop" id="pubDrop" tabindex="0" role="button" aria-label="Choose the package file">' +
          '<div class="big">Drop the file here, or click to choose</div>' +
          '<div class="small">' + M.esc(k.hint) + ' 200 MB maximum.</div>' +
          '<input type="file" id="f-file" hidden accept="' + M.esc(k.ext) + '" /></div>' +
        (f && f.key ? '<div class="pub-file-row" style="margin-top:10px"><span class="grow">' + M.esc(f.name) + '</span>' +
          '<span>' + M.size(f.size) + '</span><span title="SHA-256">' + M.esc((f.sha256 || '').slice(0, 12)) + '</span></div>' : ''),
        S.sub.mode === 'version' ? 'The file of this new version. The previous versions stay available.' : '', true);
      if (S.sub.kind === 'extension') {
        body += '<div class="mk-security" style="display:flex">' +
          '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 3 3 7v6c0 4.5 3.8 8.7 9 10 5.2-1.3 9-5.5 9-10V7l-9-4Z"/><path d="M12 9v4M12 16h.01"/></svg>' +
          '<div><b>You are publishing runnable code.</b> Extensions run Python with the user\'s permissions. ' +
          'Say plainly in the description what it does and which services it contacts. A submission that reaches a service it did not declare is rejected. ' +
          '<a class="link" href="/extensions/authoring/">Authoring guide</a></div></div>' +
          field('code_ack', 'Declaration', box('code_ack', 'The description says what this code does and every service it contacts.'), '', true);
      }
      return fieldset('02', 'Package', body);
    },

    listing: function () {
      var lockSlug = S.sub.mode === 'version' || !!S.sub.item_id;
      var org = '<select id="f-org_slug" data-f="org_slug"><option value="">Myself</option>' +
        (S.orgs || []).map(function (o) {
          return '<option value="' + M.esc(o.slug) + '"' + (d().org_slug === o.slug ? ' selected' : '') + '>' + M.esc(o.name) + '</option>';
        }).join('') + '</select>';
      var ic = iconSrc(d().icon_path);
      return fieldset('03', 'Listing',
        field('name', 'Name', text('name', { max: 120, ph: 'Spectral Entropy' }), 'Shown at the top of the entry and in search results.', true) +
        '<div class="pub-grid-2">' +
          field('slug', 'Identifier', text('slug', { max: 64, ph: 'spectral-entropy', lock: lockSlug }),
            lockSlug ? 'The identifier of an existing entry never changes.' : 'Lowercase letters, digits and hyphens. It is in the address of the entry and never changes.', true) +
          field('version', 'Version', text('version', { max: 32, ph: '1.0.0' }), 'Three numbers. A published version is never replaced.', true) +
        '</div>' +
        '<div class="pub-grid-2">' +
          field('org_slug', 'Publish as', org, 'An organisation you belong to, or yourself.') +
          field('display_name', 'Developer name', text('display_name', { max: 120 }), 'Shown under the name, linked to your publisher page.', true) +
        '</div>' +
        field('summary', 'Summary', text('summary', { max: 200, ph: 'Spectral entropy per channel over an adjustable band.' }),
          'One sentence, 200 characters at most. <span id="sumCount">' + (d().summary || '').length + '</span>/200', true) +
        field('icon', 'Icon',
          '<div class="pub-icon-pick"><div class="pub-icon-prev">' + (ic ? '<img src="' + M.esc(ic) + '" alt="" />' : '<span style="font-family:var(--mono);color:var(--ink-4)">128</span>') + '</div>' +
          '<div style="flex:1"><input type="file" id="f-icon" accept="image/png,image/jpeg,image/webp,image/svg+xml" aria-label="Icon" />' +
          '<div class="hint">Square PNG, JPEG, WebP or SVG, 128 x 128 or larger, 2 MB at most.</div></div></div>', '', true));
    },

    description: function () {
      return fieldset('04', 'Description',
        field('readme', 'Full description', area('readme', 16,
          '## What it does\n\nExplain the method, the parameters, and what the output represents.\n\n## Parameters\n\n- `fmin` - lower bound in Hz\n\n## Reference\n\nCite the paper or the implementation it is based on.'),
          'Headings, lists, <code>code</code>, <b>bold</b> and links. 300 characters at least. <span id="mdCount">' + (d().readme || '').length + '</span> characters. ' +
          '<button class="act-btn" type="button" id="mdToggle">Preview</button>', true) +
        '<div class="pub-md" id="mdPrev" hidden></div>' +
        field('changelog', S.sub.mode === 'version' ? 'What changed in this version' : 'Release notes', area('changelog', 5, '1.0.0 - first release.'),
          'Shown in the version history of the entry.') +
        '<div class="pub-grid-2">' +
          field('tags', 'Tags', text('tags', { list: 1, ph: 'entropy, spectral, features' }), 'Comma separated, twelve at most.') +
          field('categories', 'Categories', text('categories', { list: 1, ph: 'Preprocessing, Analysis' }), 'Marketplace sections, six at most.') +
        '</div>');
    },

    media: function () {
      var shots = d().screenshots || [];
      return fieldset('05', 'Media',
        field('screenshots', 'Screenshots',
          '<div class="pub-shots">' + shots.map(function (u, i) {
            return '<figure class="pub-shot"><img src="' + M.esc(u) + '" alt="Screenshot ' + (i + 1) + '" />' +
              '<span style="display:flex;gap:4px">' +
              (i > 0 ? '<button type="button" class="act-btn" data-shot-up="' + i + '">Earlier</button>' : '') +
              '<button type="button" class="act-btn" data-shot-rm="' + i + '">Remove</button></span></figure>';
          }).join('') + '</div>' +
          (shots.length < 8 ? '<div style="margin-top:8px"><button type="button" class="btn btn-secondary btn-sm" id="shotAdd">Add screenshots</button></div>' : '') +
          '<input type="file" id="f-shots" accept="image/png,image/jpeg,image/webp,image/gif" multiple hidden />',
          'Up to 8 images, 2 MB each, shown on the entry in this order. Optional, but an entry with a picture of the result is easier to trust.'));
    },

    compat: function () {
      var pl = d().platforms || [];
      return fieldset('06', 'Compatibility',
        '<div class="pub-grid-2">' +
          field('min_app', 'Minimum Signal Studio version', text('min_app', { max: 20, ph: '0.9.0' }), 'The oldest version it was tested with.', true) +
          field('max_app', 'Maximum version', text('max_app', { max: 20, ph: 'Leave empty for no upper limit' }), 'Only if you know it breaks above a version.') +
        '</div>' +
        '<div class="pub-grid-2">' +
          field('license', 'Licence', select('license', LICENSES, 'Choose...'), 'The terms people can use it under.', true) +
          field('visibility', 'Visibility', select('visibility', [['public', 'Public - listed in the marketplace'], ['unlisted', 'Unlisted - reachable by link only']]),
            'Changeable later from your account.') +
        '</div>' +
        field('platforms', 'Platforms',
          '<div style="display:flex;gap:16px;flex-wrap:wrap;font-size:14px">' +
          [['windows', 'Windows'], ['macos', 'macOS'], ['linux', 'Linux']].map(function (p) {
            return '<label style="font-weight:400"><input type="checkbox" data-plat="' + p[0] + '"' + (pl.indexOf(p[0]) > -1 ? ' checked' : '') + ' /> ' + p[1] + '</label>';
          }).join('') + '</div>', '', true) +
        field('dependencies', 'Dependencies', text('dependencies', { list: 1, ph: 'signalstudio.band_pass>=1.0, numpy>=1.24' }),
          'Cards or Python packages it needs, comma separated.'));
    },

    links: function () {
      return fieldset('07', 'Links',
        '<p class="pub-note" style="margin:0">All optional. A source repository lets reviewers and users read the code.</p>' +
        '<div class="pub-grid-2">' +
          field('repo_url', 'Source repository', text('repo_url', { url: 1, ph: 'https://github.com/...' })) +
          field('homepage', 'Homepage', text('homepage', { url: 1, ph: 'https://...' })) +
        '</div>' +
        field('issues_url', 'Bug reports', text('issues_url', { url: 1, ph: 'https://github.com/.../issues' }), 'Shown in the Resources column of the entry.'));
    },

    review: function () {
      var x = d(), k = KINDS[S.sub.kind] || {};
      var ic = iconSrc(x.icon_path);
      var row = function (label, v, step) {
        var miss = !v && step;
        return '<dt>' + M.esc(label) + '</dt><dd' + (miss ? ' class="miss"' : '') + '>' +
          (miss ? 'Missing. <button type="button" class="act-btn" data-go="' + step + '">Fill in</button>' : M.esc(v)) + '</dd>';
      };
      var bad = STEPS.filter(function (s) { return s[0] !== 'review' && S.v && !S.v.steps[s[0]]; });
      return fieldset('08', 'Review',
        '<div class="pub-sum"><div class="pub-icon-prev">' + (ic ? '<img src="' + M.esc(ic) + '" alt="" />' : '') + '</div>' +
          '<div><div class="nm">' + M.esc(x.name || 'Untitled') + '</div>' +
          '<div class="by">' + M.esc((k.label || '-') + ' / v' + (x.version || '-') + ' / ' + (x.display_name || '-')) + '</div>' +
          '<div class="sm">' + M.esc(x.summary || '') + '</div></div></div>' +
        '<dl class="pub-dl">' +
          row('Identifier', x.slug, 'listing') +
          row('Package', x.file && x.file.name ? x.file.name + ' (' + M.size(x.file.size) + ')' : '', 'package') +
          row('Description', x.readme && x.readme.length >= 300 ? x.readme.length + ' characters' : '', 'description') +
          row('Screenshots', String((x.screenshots || []).length)) +
          row('Tags', (x.tags || []).join(', ') || '-') +
          row('Licence', x.license, 'compat') +
          row('Platforms', (x.platforms || []).join(', '), 'compat') +
          row('Works with', x.min_app ? x.min_app + (x.max_app ? ' to ' + x.max_app : ' and later') : '', 'compat') +
          row('Visibility', x.visibility === 'unlisted' ? 'Unlisted' : 'Public') +
        '</dl>' +
        (bad.length ? '<div class="pub-banner warn" style="margin:0"><b>Not ready yet.</b> Complete: ' +
          bad.map(function (s) { return '<button type="button" class="act-btn" data-go="' + s[0] + '">' + M.esc(s[1]) + '</button>'; }).join(' ') + '</div>' : '') +
        field('checks', 'Automated checks',
          '<div id="checkList">' + checksHtml(S.sub.checks) + '</div>' +
          '<div style="margin-top:8px"><button type="button" class="btn btn-secondary btn-sm" id="runChecks">Run the checks now</button></div>',
          'They run again when you submit. A failed check blocks the submission; a point marked "look" goes to the moderator.') +
        field('agree', 'Agreement', box('agree', 'I have the right to publish this, it does what the description says, and I accept the <a class="link" href="/terms/">terms</a> and the <a class="link" href="/conduct/">code of conduct</a>.'), '', true) +
        '<p class="pub-note" style="margin:0">' + (S.v && S.v.ready ? 'Everything is in place.' : '') +
        ' After you submit, a moderator reviews it. You are notified of the decision, and you can follow it on this page.</p>');
    },
  };

  function checksHtml(list) {
    if (!list || !list.length) return '<p class="pub-note" style="margin:0">Not run yet.</p>';
    var W = { pass: 'ok', warn: 'look', fail: 'failed' };
    return '<ul class="pub-checks">' + list.map(function (c) {
      return '<li><span class="st ' + M.esc(c.status) + '">' + M.esc(W[c.status] || c.status) + '</span>' +
        '<span>' + M.esc(c.label) + (c.detail ? '<span class="dt">' + M.esc(c.detail) + '</span>' : '') + '</span></li>';
    }).join('') + '</ul>';
  }

  /* ---- page parts ---- */
  function drawSteps() {
    var cur = STEPS.findIndex(function (s) { return s[0] === S.step; });
    $('pubSteps').innerHTML = STEPS.map(function (s, i) {
      // A step reads as done once it is valid and behind you.
      var done = S.v && S.v.steps[s[0]] && s[0] !== 'review' && (i < cur || !!S.sub.submitted_at);
      return '<button type="button" class="pub-step' + (s[0] === S.step ? ' current' : '') + (done ? ' done' : '') + '" data-go="' + s[0] + '"' +
        (s[0] === S.step ? ' aria-current="step"' : '') + '><div class="n">' + (i < 9 ? '0' : '') + (i + 1) + '</div><div class="t">' + M.esc(s[1]) + '</div></button>';
    }).join('');
  }

  function drawSide() {
    $('pubCheck').innerHTML = STEPS.map(function (s) {
      var ok = S.v && S.v.steps[s[0]];
      return '<li class="' + (ok ? 'ok' : '') + '"><span class="mark">' + (ok ? 'ok' : '-') + '</span> ' + M.esc(s[1]) + '</li>';
    }).join('');
    var name = d().name || 'Untitled draft';
    $('crumbName').textContent = name;
    $('subTitle').textContent = name;
    document.title = name + ' - Publish - Signal Studio';
  }

  function drawBanner() {
    var s = S.sub, note = s.review_note ? '<blockquote>' + M.esc(s.review_note) + '</blockquote>' : '';
    var html = '';
    if (s.state === 'in_review') {
      html = '<div class="pub-banner wait"><b>In review</b> since ' + M.esc(M.date(s.submitted_at)) +
        '. A moderator reads every submission before it goes live. To change something, withdraw it, edit, and send it again.' +
        (S.owner ? '<div class="acts"><button class="btn btn-secondary btn-sm" type="button" id="withdraw">Withdraw from review</button></div>' : '') + '</div>';
    } else if (s.state === 'changes_requested') {
      html = '<div class="pub-banner warn"><b>Changes requested.</b> The moderator\'s note is below. Edit the steps, then send it again from the Review step.' + note + '</div>';
    } else if (s.state === 'rejected') {
      html = '<div class="pub-banner bad"><b>Rejected.</b> You can revise it and send it again.' + note + '</div>';
    } else if (s.state === 'withdrawn') {
      html = '<div class="pub-banner wait"><b>Withdrawn.</b> It is not in the review queue. Edit it and send it again when it is ready.</div>';
    } else if (s.state === 'approved') {
      html = '<div class="pub-banner ok"><b>Live in the marketplace.</b> This submission is closed. Later changes go out as a new version, reviewed the same way.' + note +
        '<div class="acts">' + (s.item_id ? '<a class="btn btn-secondary btn-sm" href="/extensions/item/?id=' + encodeURIComponent(s.item_id) + '">View the entry</a>' : '') +
        (S.owner && s.item_id ? '<button class="btn btn-secondary btn-sm" type="button" id="newVersion">Publish a new version</button>' : '') + '</div></div>';
    } else if (s.mode === 'version' && S.base) {
      html = '<div class="pub-banner"><b>New version of ' + M.esc(S.base.name) + '.</b> The current version is ' + M.esc(S.base.version) +
        '. Everything was carried over except the file: upload the new one and describe what changed.</div>';
    }
    if (!S.owner) html += '<div class="pub-banner wait"><b>Moderator view.</b> Read only. Decisions are taken in the <a class="link" href="/admin/">review queue</a>.</div>';
    $('subBanner').innerHTML = html;
    $('subLede').textContent = EDITABLE[s.state] && S.owner
      ? 'Fill in each step, then submit for review. Every change is saved to your account.'
      : 'The state of this submission, its checks and its history.';
  }

  function drawActivity() {
    var show = !!S.sub.submitted_at || !S.owner;
    $('subActivity').hidden = !show;
    if (!show) return;
    $('subTimeline').innerHTML = S.events.slice().reverse().map(function (e) {
      return '<li><span class="at">' + M.esc(String(e.at || '').slice(0, 16)) + '</span><div>' +
        '<span class="who">' + M.esc(EVENT[e.kind] || e.kind) + '</span>' +
        '<span class="role">' + M.esc(e.actor_role === 'system' ? 'automatic' : (e.actor_name || e.actor_role)) + '</span>' +
        (e.note ? '<div class="nt">' + M.esc(e.note) + '</div>' : '') + '</div></li>';
    }).join('');
    $('msgLabel').textContent = S.owner ? 'Message to the moderators' : 'Message to the author';
  }

  function drawStep() {
    $('pubStep').innerHTML = (DRAW[S.step] || DRAW.type)();
    bindStep();
  }

  function render() {
    drawBanner(); drawSteps(); drawSide(); drawStep(); drawActivity();
  }

  async function go(step, check) {
    var from = S.step;
    var ok = await flush();
    if (check && editable() && S.v && !S.v.steps[from]) {
      S.showErr = true; drawStep();
      var bad = $('pubStep').querySelector('.pub-field.invalid, .err:not(:empty)');
      status('Some fields of this step need attention.', true);
      if (bad) bad.scrollIntoView({ block: 'center' });
      return;
    }
    if (!ok && editable()) return;
    if (editable()) flush(step);   // remembers where the author stopped
    status('');
    S.step = step;
    S.showErr = step === 'review' || !!S.sub.submitted_at;
    render();
    window.scrollTo(0, 0);
    history.replaceState(null, '', '?id=' + encodeURIComponent(id) + '#' + step);
  }

  /* ---- events of the current step ---- */
  function bindStep() {
    var root = $('pubStep');
    root.querySelectorAll('[data-f]').forEach(function (el) {
      var ev = el.tagName === 'SELECT' || el.type === 'checkbox' ? 'change' : 'input';
      el.addEventListener(ev, function () {
        var f = el.dataset.f, v = el.dataset.bool ? el.checked : el.value;
        if (el.dataset.list) v = v.split(',').map(function (s) { return s.trim(); }).filter(Boolean);
        var o = {}; o[f] = v;
        if (f === 'name' && !S.sub.item_id && S.sub.mode !== 'version' && !S.slugTouched) {
          o.slug = M.slugify(v);
          var sl = $('f-slug'); if (sl) sl.value = o.slug;
        }
        if (f === 'slug') S.slugTouched = true;
        queue(o);
        if (f === 'summary' && $('sumCount')) $('sumCount').textContent = v.length;
        if (f === 'readme' && $('mdCount')) $('mdCount').textContent = v.length;
      });
    });
    root.querySelectorAll('input[name=kind]').forEach(function (r) {
      r.addEventListener('change', function () {
        queue({}, r.value);
        root.querySelectorAll('.pub-kind').forEach(function (l) { l.classList.toggle('on', l.contains(r) && r.checked); });
      });
    });
    root.querySelectorAll('[data-plat]').forEach(function (c) {
      c.addEventListener('change', function () {
        queue({ platforms: Array.prototype.slice.call(root.querySelectorAll('[data-plat]:checked')).map(function (x) { return x.dataset.plat; }) });
      });
    });

    var drop = $('pubDrop');
    if (drop) {
      var input = $('f-file');
      drop.addEventListener('click', function () { if (editable()) input.click(); });
      drop.addEventListener('keydown', function (e) { if ((e.key === 'Enter' || e.key === ' ') && editable()) { e.preventDefault(); input.click(); } });
      ['dragenter', 'dragover'].forEach(function (n) { drop.addEventListener(n, function (e) { e.preventDefault(); drop.classList.add('over'); }); });
      ['dragleave', 'drop'].forEach(function (n) { drop.addEventListener(n, function (e) { e.preventDefault(); drop.classList.remove('over'); }); });
      drop.addEventListener('drop', function (e) { if (editable()) takePackage(e.dataTransfer.files[0]); });
      input.addEventListener('change', function () { takePackage(input.files[0]); });
    }
    var icon = $('f-icon');
    if (icon) icon.addEventListener('change', async function () {
      var f = icon.files[0]; if (!f) return;
      status('Uploading the icon...');
      try {
        var up = await M.upload(f, 'sub/' + id, { image: true });
        queue({ icon_path: up.key }); await flush(); drawStep(); status('');
      } catch (e) { status(e.message, true); icon.value = ''; }
    });

    var add = $('shotAdd'), shots = $('f-shots');
    if (add) add.addEventListener('click', function () { shots.click(); });
    if (shots) shots.addEventListener('change', async function () {
      var list = (d().screenshots || []).slice(), files = Array.prototype.slice.call(shots.files), bad = [];
      for (var i = 0; i < files.length && list.length < 8; i++) {
        status('Uploading screenshot ' + (i + 1) + ' of ' + files.length + '...');
        try { list.push((await M.upload(files[i], 'sub/' + id, { image: true })).url); }
        catch (e) { bad.push(files[i].name + ' (' + e.message + ')'); }
      }
      queue({ screenshots: list }); await flush(); drawStep();
      status(bad.length ? 'Not added: ' + bad.join(', ') : '', !!bad.length);
    });
    root.querySelectorAll('[data-shot-rm]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var l = (d().screenshots || []).slice(); l.splice(+b.dataset.shotRm, 1);
        queue({ screenshots: l }); await flush(); drawStep();
      });
    });
    root.querySelectorAll('[data-shot-up]').forEach(function (b) {
      b.addEventListener('click', async function () {
        var l = (d().screenshots || []).slice(), i = +b.dataset.shotUp, t = l[i - 1];
        l[i - 1] = l[i]; l[i] = t; queue({ screenshots: l }); await flush(); drawStep();
      });
    });

    var mt = $('mdToggle');
    if (mt) mt.addEventListener('click', function () {
      var p = $('mdPrev'), show = p.hidden;
      p.hidden = !show; mt.textContent = show ? 'Hide preview' : 'Preview';
      if (show) p.innerHTML = '<div class="mk-content">' + M.md(d().readme || '') + '</div>';
    });

    var rc = $('runChecks');
    if (rc) rc.addEventListener('click', async function () {
      rc.disabled = true; await flush();
      $('checkList').innerHTML = '<p class="pub-note" style="margin:0">Reading the package...</p>';
      try {
        var r = await M.api('/submissions/' + encodeURIComponent(id) + '/checks', { method: 'POST', body: {} });
        S.sub.checks = r.checks; $('checkList').innerHTML = checksHtml(r.checks);
      } catch (e) { $('checkList').innerHTML = '<p class="pub-note pub-bad" style="margin:0">' + M.esc(e.message) + '</p>'; }
      rc.disabled = false;
    });

    var sb = $('pubSubmit');
    if (sb) sb.addEventListener('click', submit);
  }

  async function takePackage(f) {
    if (!f) return;
    status('Uploading ' + f.name + '...');
    try {
      var up = await M.upload(f, 'sub/' + id, { max: 200 * 1048576 });
      queue({ file: { key: up.key, name: f.name, size: up.size, sha256: up.sha256 } });
      await flush(); drawStep(); status('Uploaded. The contents are checked when you submit.');
    } catch (e) { status(e.message, true); }
  }

  async function submit() {
    var b = $('pubSubmit'); b.disabled = true;
    if (!(await flush('review'))) { b.disabled = false; return; }
    status('Running the automated checks...');
    try {
      var h = await M.headers();
      var r = await fetch('/api/submissions/' + encodeURIComponent(id) + '/submit', { method: 'POST', headers: h, body: '{}' });
      var j = null; try { j = await r.json(); } catch (e) {}
      if (!r.ok) {
        if (j && j.validation) S.v = j.validation;
        if (j && j.checks) S.sub.checks = j.checks;
        S.showErr = true; render();
        status((j && j.error) || ('Not submitted (' + r.status + ').'), true);
        return;
      }
      S.sub = j.submission;
      await load();
      status(S.sub.state === 'approved' ? 'Published.' : 'Submitted. A moderator will review it, and you will be notified.');
    } catch (e) { status(e.message, true); }
    finally { if ($('pubSubmit')) $('pubSubmit').disabled = false; }
  }

  /* ---- clicks anywhere on the page ---- */
  app.addEventListener('click', async function (e) {
    var g = e.target.closest('[data-go]');
    if (g) { e.preventDefault(); go(g.dataset.go, false); return; }
    var n = e.target.closest('[data-next]');
    if (n) { e.preventDefault(); go(n.dataset.next, true); return; }
    if (e.target.id === 'withdraw') {
      e.target.disabled = true;
      try { await M.api('/submissions/' + encodeURIComponent(id) + '/withdraw', { method: 'POST', body: {} }); await load(); status('Withdrawn. You can edit it now.'); }
      catch (err2) { e.target.disabled = false; status(err2.message, true); }
    }
    if (e.target.id === 'newVersion') {
      e.target.disabled = true;
      try {
        var r = await M.api('/submissions', { method: 'POST', body: { item_id: S.sub.item_id } });
        location.href = '/publish/edit/?id=' + encodeURIComponent(r.submission.id);
      } catch (err3) { e.target.disabled = false; status(err3.message, true); }
    }
  });
  $('pubForm').addEventListener('submit', function (e) { e.preventDefault(); });
  $('msgSend').addEventListener('click', async function () {
    var t = $('f-msg').value.trim(); if (!t) return;
    this.disabled = true;
    try {
      await M.api('/submissions/' + encodeURIComponent(id) + '/messages', { method: 'POST', body: { body: t } });
      $('f-msg').value = ''; await load();
    } catch (err) { status(err.message, true); }
    this.disabled = false;
  });

  /* ---- loading ---- */
  async function load() {
    var r = await M.api('/submissions/' + encodeURIComponent(id));
    S.sub = r.submission; S.v = r.validation; S.events = r.events || [];
    S.base = r.base; S.item = r.item; S.owner = r.owner !== false;
    var hash = location.hash.replace('#', '');
    if (!S.loaded) {
      S.loaded = true;
      S.step = STEPS.some(function (s) { return s[0] === hash; }) ? hash
        : (EDITABLE[S.sub.state] ? (S.sub.step || 'type') : 'review');
      S.showErr = !!S.sub.submitted_at || S.step === 'review';
    }
    render();
  }

  var started = false;
  M.onClerk(async function () {
    if (started) return;
    if (!M.user()) {
      $('pubStep').innerHTML = '<div class="pub-empty"><b style="color:var(--ink)">Sign in to continue.</b> Submissions are kept in your account.' +
        '<div style="margin-top:12px"><button class="btn btn-primary" type="button" id="signIn">Sign in</button></div></div>';
      $('signIn').addEventListener('click', function () { M.requireSignIn(); });
      return;
    }
    started = true;
    if (!id) { location.replace('/publish/'); return; }
    try {
      await load();
      try { S.orgs = (await M.api('/orgs')).items || []; if (S.step === 'listing') drawStep(); } catch (e) { S.orgs = []; }
    } catch (e) {
      $('pubStep').innerHTML = '<div class="pub-empty">' + (e.status === 404 ? 'This submission does not exist, or it was deleted.'
        : e.status === 403 ? 'This submission belongs to another account.' : 'It could not be read: ' + M.esc(e.message)) +
        ' <a class="link" href="/publish/">Your submissions</a></div>';
    }
  });
})();
