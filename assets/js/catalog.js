/* ============================================================
   Signal Studio - Catalog client + UI controller

   ONE file drives every catalog page (extensions, cards, workflows,
   models, skins) via <div class="cat-root" data-kind="...">.

   Auth: Clerk session token is passed straight to Supabase (native
   third-party auth). Rows you own get inline owner controls - edit,
   new version, delete - right on the card. No separate dashboard.

   Requires: auth.js (Clerk) loaded before this file.
   ============================================================ */
(function () {
  'use strict';

  /* -- Backend ---------------------------------------------
     Everything now goes through our own origin. Previously this
     pointed at a Supabase project subdomain; on the free plan
     that project is paused after a week without enough database
     activity, and a paused project stops resolving in DNS. That
     is what produced "NetworkError when attempting to fetch
     resource" here and "getaddrinfo failed" in the desktop app,
     every few days, indefinitely.

     /api/* is served by Cloudflare Pages Functions on this same
     domain: same-origin, no third-party DNS in the path, and
     nothing that sleeps. */
  var API = '/api';

  /* Auth headers.
     Signed out -> nothing, and the API answers read-only.
     Signed in  -> the Clerk session token. The server verifies it
     against Clerk's JWKS and takes author_id from the verified
     `sub`, so it can no longer be set from here at all. */
  async function headers(extra) {
    var token = null;
    try {
      if (window.Clerk && window.Clerk.session) {
        token = await window.Clerk.session.getToken();
      }
    } catch (e) { token = null; }
    var h = Object.assign({}, extra || {});
    if (token) h.Authorization = 'Bearer ' + token;
    return h;
  }

  /* -- Per-kind presentation --------------------------------- */
  var KINDS = {
    extension: { label:'extension', plural:'extensions', accept:'.zip',
                 badge:'EXTENSION', hint:'A zipped card folder (card.json + run.py).' },
    card:      { label:'card',      plural:'cards',      accept:'.zip',
                 badge:'CARD',      hint:'A zipped card folder (card.json + run.py).' },
    workflow:  { label:'workflow',  plural:'workflows',  accept:'.json,.ssflow,.sbuilder',
                 badge:'WORKFLOW',  hint:'An exported node graph.' },
    model:     { label:'model',     plural:'models',     accept:'.json,.pt,.onnx',
                 badge:'MODEL',     hint:'Trained weights or a model manifest.' },
    skin:      { label:'skin',      plural:'skins',      accept:'.sscard,.json',
                 badge:'SKIN',      hint:'A card faceplate (.sscard).' },
    instrument:{ label:'instrument',plural:'instruments',accept:'.ssinstrument',
                 badge:'INSTRUMENT',hint:'A signed instrument package (.ssinstrument).' }
  };

  /* -- Utils ------------------------------------------------- */
  function esc(s){return String(s==null?'':s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');}
  function fmtSize(b){if(!b)return '';if(b<1024)return b+' B';if(b<1048576)return Math.round(b/1024)+' KB';return (b/1048576).toFixed(1)+' MB';}
  function initials(n){return String(n||'A').replace('@','').trim().slice(0,2).toUpperCase();}
  function fmtDate(iso){
    if(!iso) return '';
    var d=new Date(iso), diff=(new Date()-d)/1000;
    if(diff<3600) return Math.max(1,Math.floor(diff/60))+'m ago';
    if(diff<86400) return Math.floor(diff/3600)+'h ago';
    if(diff<2592000) return Math.floor(diff/86400)+'d ago';
    return d.toLocaleDateString(undefined,{year:'numeric',month:'short',day:'numeric'});
  }
  function cmpVer(a,b){
    var pa=String(a).split('.').map(Number), pb=String(b).split('.').map(Number);
    for(var i=0;i<Math.max(pa.length,pb.length);i++){
      var x=pa[i]||0,y=pb[i]||0; if(x!==y) return y-x;
    }
    return 0;
  }
  function bumpPatch(v){
    var p=String(v||'1.0.0').split('.').map(Number);
    while(p.length<3)p.push(0);
    p[2]=(p[2]||0)+1; return p.join('.');
  }
  async function sha256Hex(buf){
    var d=await crypto.subtle.digest('SHA-256',buf);
    return Array.from(new Uint8Array(d)).map(function(b){return b.toString(16).padStart(2,'0');}).join('');
  }
  function me(){
    var u=window.Clerk&&window.Clerk.user;
    if(!u) return null;
    var mail=u.primaryEmailAddress&&u.primaryEmailAddress.emailAddress;
    // The name shown on what you publish. Never "Anonymous" unless you
    // choose it: the publish form lets you change it or hide it.
    return {id:u.id, name:u.fullName||u.username||(mail?mail.split('@')[0]:'')||''};
  }

  /* -- API -------------------------------------------------
     One helper for every call, so timeouts, retries and error
     shaping are decided once. A slow network used to surface as
     a raw browser error string rendered into the grid. */

  function apiFetch(path, opts, attempt) {
    opts = opts || {};
    attempt = attempt || 0;

    var ctrl = new AbortController();
    var timer = setTimeout(function () { ctrl.abort(); }, opts.timeout || 12000);

    return fetch(API + path, Object.assign({}, opts, { signal: ctrl.signal }))
      .then(function (r) {
        clearTimeout(timer);
        return r;
      })
      .catch(function (err) {
        clearTimeout(timer);
        // One retry, after a short pause. A cold edge worker or a
        // dropped mobile connection recovers on the second try;
        // a real outage does not, and falls through to the caller.
        if (attempt < 1 && (!opts.method || opts.method === 'GET')) {
          return new Promise(function (res) { setTimeout(res, 700); })
            .then(function () { return apiFetch(path, opts, attempt + 1); });
        }
        var e = new Error('offline');
        e.offline = true;
        e.cause = err;
        throw e;
      });
  }

  async function apiJson(path, opts) {
    var r = await apiFetch(path, Object.assign({ headers: await headers() }, opts || {}));
    var body = null;
    try { body = await r.json(); } catch (e) { body = null; }
    if (!r.ok) {
      var msg = (body && body.error) || ('request failed (' + r.status + ')');
      var e2 = new Error(msg);
      e2.status = r.status;
      throw e2;
    }
    return body;
  }

  async function list(kind) {
    var j = await apiJson('/catalog?kind=' + encodeURIComponent(kind));
    return (j && j.items) || [];
  }

  function fileUrl(c) {
    if (!c.storage_path) return '';
    if (/^https?:\/\//i.test(c.storage_path)) return c.storage_path;
    return API + '/files/' + c.storage_path;
  }

  async function uploadFile(file, kind, slug, version, asName) {
    var buf = await file.arrayBuffer();
    var hash = await sha256Hex(buf);
    var user = me();
    if (!user) throw new Error('Sign in first.');

    // Keys are namespaced by user id; the server refuses any other
    // prefix, so one author cannot overwrite another's file.
    var path = 'u/' + user.id + '/' + kind + '/' + slug + '/' + version + '/' +
      (asName || String(file.name).replace(/[^\w.-]/g, '_'));

    var r = await apiFetch('/files/' + path, {
      method: 'PUT',
      headers: await headers({ 'Content-Type': file.type || 'application/octet-stream' }),
      body: buf,
      timeout: 180000
    });
    if (!r.ok) throw new Error(await authError(r, 'Upload failed'));
    var j = await r.json();
    return { path: j.key, size: j.size, sha256: j.sha256 || hash };
  }

  async function insertRow(row) {
    var r = await apiFetch('/catalog', {
      method: 'POST',
      headers: await headers({ 'Content-Type': 'application/json' }),
      body: JSON.stringify(row)
    });
    if (!r.ok) throw new Error(await authError(r, 'Publish failed'));
    return (await r.json()).item;
  }

  async function patchRow(id, patch) {
    var r = await apiFetch('/catalog/' + encodeURIComponent(id), {
      method: 'PATCH',
      headers: await headers({ 'Content-Type': 'application/json' }),
      body: JSON.stringify(patch)
    });
    if (!r.ok) throw new Error(await authError(r, 'Update failed'));
    return (await r.json()).item;
  }

  async function deleteRow(id) {
    var r = await apiFetch('/catalog/' + encodeURIComponent(id), {
      method: 'DELETE',
      headers: await headers()
    });
    if (!r.ok) throw new Error(await authError(r, 'Delete failed'));
  }

  async function deleteFile(path) {
    // The row delete removes the object too, server-side, so there
    // is nothing left to do here. Kept so callers do not change.
    return;
  }

  async function authError(r, prefix) {
    if (r && r.offline) return prefix + ': no connection to the catalog.';
    if (r.status === 401) return prefix + ': sign in first.';
    if (r.status === 403) return prefix + ': you can only change your own publications.';
    if (r.status === 409) return prefix + ': that version already exists.';
    if (r.status === 413) return prefix + ': that file is too large.';
    var t = '';
    try { var j = await r.json(); t = j && j.error ? j.error : ''; } catch (e) {}
    return prefix + ' (' + r.status + ')' + (t ? ': ' + t : '');
  }

  function download(c) {
    apiFetch('/catalog/' + encodeURIComponent(c.id) + '/download', {
      method: 'POST', headers: {}
    }).catch(function () { /* a missed count is not worth a message */ });

    var url = fileUrl(c);
    if (!url) { toast('That file is missing.', 'err'); return; }
    var a = document.createElement('a');
    a.href = url;
    a.download = (c.file_name || c.storage_path || '').split('/').pop();
    a.rel = 'noopener';
    document.body.appendChild(a); a.click(); a.remove();
  }

  /* -- Toast ------------------------------------------------- */
  var toastEl;
  function toast(msg,kind){
    if(!toastEl){toastEl=document.createElement('div');toastEl.className='cat-toast';document.body.appendChild(toastEl);}
    toastEl.textContent=msg;
    toastEl.className='cat-toast show'+(kind?' '+kind:'');
    clearTimeout(toastEl._t);
    toastEl._t=setTimeout(function(){toastEl.className='cat-toast';},3200);
  }

  /* -- Confirm ----------------------------------------------- */
  function confirmDialog(title,body,danger){
    return new Promise(function(resolve){
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.innerHTML='<div class="cat-modal-box cat-confirm"><p class="cat-modal-label">'+(danger?'Danger':'Confirm')+'</p><h3>'+esc(title)+'</h3><p>'+body+'</p>'+
        '<div class="cat-modal-foot"><span></span><div class="cat-modal-btns">'+
        '<button class="btn btn-secondary c-no">Cancel</button>'+
        '<button class="btn '+(danger?'cat-btn-danger':'btn-primary')+' c-yes">'+(danger?'Delete':'Confirm')+'</button>'+
        '</div></div></div>';
      document.body.appendChild(el);
      function done(v){el.remove();resolve(v);}
      el.querySelector('.c-no').addEventListener('click',function(){done(false);});
      el.querySelector('.c-yes').addEventListener('click',function(){done(true);});
      el.addEventListener('click',function(e){if(e.target===el)done(false);});
    });
  }

  /* -- Card markup -----------------------------------------
     The mockup's marketplace row: a 40 px glyph (or the image the
     author uploaded), name, publisher, description, then downloads,
     version and category. */
  var IC = {
    down: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M7.3 1h1.4v8.6l3-3 1 1L8 12.3 3.3 7.6l1-1 3 3zM2 13.6h12V15H2z" fill="currentColor"/></svg>',
    tag:  '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M2 2h5.6L14 8.4 8.4 14 2 7.6zm1.3 1.3v3.8l5.1 5.1 3.8-3.8-5.1-5.1zM5.2 4.2a1 1 0 1 1 0 2 1 1 0 0 1 0-2z" fill="currentColor"/></svg>'
  };
  function tagsOf(c){
    var t=c.tags; if(typeof t==='string'){try{t=JSON.parse(t);}catch(e){t=[];}}
    if(t&&t.length) return t;
    return ((c.metadata||{}).tags)||[];
  }
  function catOf(c){
    var k=c.categories; if(typeof k==='string'){try{k=JSON.parse(k);}catch(e){k=[];}}
    return (k&&k[0]) || ((c.metadata||{}).category) || '';
  }
  function authorOf(c){ return c.display_name || c.author_name || 'Anonymous'; }
  /* Picture of an entry, always its own: its icon, else the figure of its paper, else the view
     of its own instrument window. Nothing is shared between entries: without one, its initials. */
  function iconSrc(it){
    if(it.icon_url) return it.icon_url;
    var k=String(it.kind||'').toLowerCase(), s=it.slug?encodeURIComponent(it.slug):'';
    if(s&&k==='paper') return '/assets/img/papers/'+s+'.png';
    if(s&&k==='instrument') return '/assets/img/instruments/icon-'+s+'.png';
    return '';
  }
  window.ssIconFail=window.ssIconFail||function(img){
    var s=document.createElement('span'); s.textContent=img.getAttribute('data-ab')||''; img.replaceWith(s);
  };
  function glyph(c){
    var src=iconSrc(c);
    var ab0=String(c.name||'?').split(/\s+/).map(function(w){return w.charAt(0);}).join('').slice(0,2).toUpperCase();
    if(src) return '<span class="glyph glyph-img" aria-hidden="true"><img src="'+esc(src)+'" alt="" loading="lazy" data-ab="'+esc(ab0)+'" onerror="ssIconFail(this)" /></span>';
    var n=String(c.name||'?'), h=0;
    for(var i=0;i<n.length;i++) h=(h*31+n.charCodeAt(i))%997;
    var ab=n.split(/\s+/).map(function(w){return w.charAt(0);}).join('').slice(0,2).toUpperCase();
    return '<span class="glyph g'+(h%5)+'" aria-hidden="true">'+esc(ab)+'</span>';
  }

  function render(group,cfg,owned){
    var c=group.latest;
    var cat=catOf(c);
    var tags=tagsOf(c).slice(0,4).map(function(t){
      return '<span class="tag '+(/^style:/.test(t)?'tag-new':'tag-cat')+'">'+esc(t.replace(/^style:/,''))+'</span>';}).join('');
    var multi=group.versions.length>1;

    var ownerBar = owned ? (
      '<div class="cat-owner">'+
        '<span class="cat-owner-tag">Yours</span>'+
        '<button class="cat-obtn" data-edit="'+esc(group.key)+'">Edit</button>'+
        '<button class="cat-obtn" data-newver="'+esc(group.key)+'">New version</button>'+
        (multi?'<button class="cat-obtn" data-vers="'+esc(group.key)+'">'+group.versions.length+' versions</button>':'')+
        '<button class="cat-obtn cat-obtn-danger" data-delall="'+esc(group.key)+'">Delete</button>'+
      '</div>') : '';

    var vTable = owned && multi ? (
      '<div class="cat-vers" hidden><table class="cat-vtable"><tbody>'+
        group.versions.map(function(v,i){
          return '<tr><td><code>'+esc(v.version)+'</code>'+(i===0?' <span class="tag tag-new">latest</span>':'')+'</td>'+
            '<td>'+fmtSize(v.file_size)+'</td><td>'+IC.down+' '+(v.downloads||0)+'</td>'+
            '<td>'+esc(fmtDate(v.updated_at))+'</td>'+
            '<td class="cat-vact"><button class="cat-mini cat-mini-danger" data-delver="'+v.id+'">Delete</button></td></tr>';
        }).join('')+
      '</tbody></table></div>') : '';

    return '<article class="ext cat-card'+(owned?' cat-card-own':'')+'">'+
      glyph(c)+
      '<div class="ext-body">'+
        '<h3 class="ext-name">'+esc(c.name)+
          (c.approved===0?' <span class="tag tag-wait" title="Only you and the moderators see it until it is approved.">Pending review</span>':'')+
          (c.approved===-1?' <span class="tag tag-red" title="'+esc(c.review_note||'')+'">Rejected</span>':'')+
          (c.visibility&&c.visibility!=='public'?' <span class="tag tag-cat">'+esc(c.visibility)+'</span>':'')+
        '</h3>'+
        '<div class="ext-pub">'+esc(authorOf(c))+'</div>'+
        (c.description?'<p class="ext-desc">'+esc(c.description)+'</p>':'')+
        '<div class="ext-meta">'+
          '<span title="downloads">'+IC.down+group.downloads+'</span>'+
          '<span class="mono">v'+esc(c.version)+'</span>'+
          (cat?'<span class="tag tag-cat">'+esc(cat)+'</span>':'')+
          tags+
        '</div>'+
        '<div class="ext-actions">'+
          '<button class="btn btn-primary btn-sm cat-dl" data-id="'+c.id+'">'+IC.down+
            '<span>Download'+(c.file_size?' &middot; '+fmtSize(c.file_size):'')+'</span></button>'+
        '</div>'+
        ownerBar + vTable +
      '</div>'+
    '</article>';
  }

  function skeleton(n){var s='';for(var i=0;i<n;i++)s+='<div class="cat-skel"></div>';return s;}

  /* -- Controller -------------------------------------------- */
  function mount(root){
    var kind=root.dataset.kind;
    var cfg=KINDS[kind]||KINDS.extension;
    var rows=[], user=null, mineOnly=false;

    var grid=root.querySelector('.cat-grid');
    grid.classList.add('ext-grid');
    var count=root.querySelector('.cat-count');
    var search=root.querySelector('.cat-search');
    var pubBtn=root.querySelector('.cat-publish');
    var mineBtn=root.querySelector('.cat-mine');

    /* group by slug so versions collapse into one card */
    function groups(){
      var map={};
      rows.forEach(function(r){ (map[r.slug]=map[r.slug]||[]).push(r); });
      return Object.keys(map).map(function(k){
        var vs=map[k].slice().sort(function(a,b){return cmpVer(a.version,b.version);});
        return { key:k, slug:k, latest:vs[0], versions:vs,
                 downloads:vs.reduce(function(s,v){return s+(v.downloads||0);},0) };
      }).sort(function(a,b){return b.downloads-a.downloads;});
    }

    function owns(g){ return !!user && g.latest.author_id===user.id; }

    function paint(){
      var q=((search&&search.value)||'').toLowerCase().trim();
      var g=groups().filter(function(x){
        if(mineOnly && !owns(x)) return false;
        if(q){
          var hay=(x.latest.name+' '+x.latest.description+' '+x.slug+' '+
                   ((x.latest.metadata&&(x.latest.metadata.tags||[]).join(' '))||'')).toLowerCase();
          if(hay.indexOf(q)===-1) return false;
        }
        return true;
      });

      if(!g.length){
        grid.innerHTML='<div class="cat-empty">'+
          (mineOnly ? 'You haven\'t published any '+cfg.plural+' yet.'
           : q ? 'No '+cfg.plural+' match &ldquo;'+esc(q)+'&rdquo;.'
               : 'No '+cfg.plural+' published yet. Be the first.')+'</div>';
      }else{
        grid.innerHTML=g.map(function(x){return render(x,cfg,owns(x));}).join('');
        wire(g);
      }
      if(count) count.textContent=groups().length+' PUBLISHED';
      if(mineBtn){
        var mine=groups().filter(owns).length;
        mineBtn.hidden=!user;
        mineBtn.textContent=mineOnly?'Show all':'Mine ('+mine+')';
        mineBtn.classList.toggle('on',mineOnly);
      }
    }

    function find(g,k){ return g.filter(function(x){return x.key===k;})[0]; }

    function wire(g){
      grid.querySelectorAll('.cat-dl').forEach(function(b){
        b.addEventListener('click',function(){
          var c=rows.filter(function(x){return String(x.id)===b.dataset.id;})[0];
          if(c){download(c);c.downloads++;b.blur();}
        });
      });
      grid.querySelectorAll('[data-vers]').forEach(function(b){
        b.addEventListener('click',function(){
          var box=b.closest('.wf-body').querySelector('.cat-vers');
          box.hidden=!box.hidden; b.classList.toggle('on',!box.hidden);
        });
      });
      grid.querySelectorAll('[data-edit]').forEach(function(b){
        b.addEventListener('click',function(){openEdit(find(g,b.dataset.edit));});
      });
      grid.querySelectorAll('[data-newver]').forEach(function(b){
        b.addEventListener('click',function(){openNewVersion(find(g,b.dataset.newver));});
      });
      grid.querySelectorAll('[data-delall]').forEach(function(b){
        b.addEventListener('click',function(){delItem(find(g,b.dataset.delall));});
      });
      grid.querySelectorAll('[data-delver]').forEach(function(b){
        b.addEventListener('click',function(){delVersion(b.dataset.delver);});
      });
    }

    /* -- Owner actions --------------------------------------- */
    async function delVersion(id){
      var row=rows.filter(function(r){return String(r.id)===String(id);})[0];
      if(!row) return;
      var sib=rows.filter(function(r){return r.slug===row.slug;});
      var ok=await confirmDialog(
        sib.length===1?'Delete the only version?':'Delete version '+esc(row.version)+'?',
        sib.length===1
          ? 'This is the last version of <b>'+esc(row.name)+'</b>. Deleting it removes the item entirely.'
          : 'Version <b>'+esc(row.version)+'</b> will be permanently removed. Other versions stay.',
        true);
      if(!ok) return;
      try{
        await deleteRow(row.id); await deleteFile(row.storage_path);
        rows=rows.filter(function(r){return String(r.id)!==String(id);});
        paint(); toast('Version deleted.');
      }catch(e){ toast(e.message,'err'); }
    }

    async function delItem(x){
      if(!x) return;
      var ok=await confirmDialog('Delete '+esc(x.latest.name)+'?',
        'All <b>'+x.versions.length+'</b> version'+(x.versions.length>1?'s':'')+
        ' and their files will be permanently removed. It disappears from this page '+
        'and from the in-app Market. People who already downloaded it keep their copy.',true);
      if(!ok) return;
      try{
        for(var i=0;i<x.versions.length;i++){
          await deleteRow(x.versions[i].id);
          await deleteFile(x.versions[i].storage_path);
        }
        var ids=x.versions.map(function(v){return String(v.id);});
        rows=rows.filter(function(r){return ids.indexOf(String(r.id))===-1;});
        paint(); toast('Deleted.');
      }catch(e){ toast(e.message,'err'); }
    }

    /* -- Shared modal parts (Carbon modal) ------------------
       Same fields in the three windows, so publishing, editing and
       adding a version ask the same things in the same place. */
    var IMG_ACCEPT='image/png,image/jpeg,image/webp,image/svg+xml';
    var LICENSES=['MIT','Apache-2.0','BSD-3-Clause','GPL-3.0','LGPL-3.0','MPL-2.0','CC-BY-4.0','CC0-1.0','Proprietary'];

    function modal(label,title,sub,body,primary,danger){
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.setAttribute('role','dialog'); el.setAttribute('aria-modal','true');
      el.innerHTML='<div class="cat-modal-box">'+
        '<button class="cat-modal-x" aria-label="Close">&times;</button>'+
        '<p class="cat-modal-label">'+esc(label)+'</p>'+
        '<h3 class="cat-modal-title">'+title+'</h3>'+
        '<p class="cat-modal-sub">'+sub+'</p>'+
        body+
        '<div class="cat-modal-foot"><span class="cat-status" role="status"></span><div class="cat-modal-btns">'+
          '<button class="btn btn-secondary m-cancel">Cancel</button>'+
          '<button class="btn '+(danger?'cat-btn-danger':'btn-primary')+' m-ok">'+esc(primary)+'</button>'+
        '</div></div></div>';
      document.body.appendChild(el);
      function close(){ document.removeEventListener('keydown',onKey); el.remove(); }
      function onKey(e){ if(e.key==='Escape') close(); }
      document.addEventListener('keydown',onKey);
      el.querySelector('.cat-modal-x').addEventListener('click',close);
      el.querySelector('.m-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});
      var first=el.querySelector('input:not([type=file]):not([type=checkbox]),textarea');
      if(first) setTimeout(function(){first.focus();},30);
      return {el:el, close:close, status:function(t){el.querySelector('.cat-status').textContent=t||'';},
              ok:el.querySelector('.m-ok')};
    }

    /* Image shown on the card and in the app's Market. */
    function imageField(current){
      return '<div class="cm-img">'+
        '<div class="cm-img-prev">'+(current?'<img src="'+esc(current)+'" alt="" />':'No image')+'</div>'+
        '<div class="cm-img-txt"><b>Image (optional)</b><span>PNG, JPEG, WebP or SVG, square, 2 MB max. Shown on the card.</span>'+
          '<div class="cm-img-btns">'+
            '<button type="button" class="btn btn-secondary btn-sm cm-img-pick">'+(current?'Replace image':'Choose image')+'</button>'+
            '<button type="button" class="btn btn-ghost btn-sm cm-img-rm"'+(current?'':' hidden')+'>Remove</button>'+
          '</div>'+
          '<input type="file" class="cm-img-file" accept="'+IMG_ACCEPT+'" hidden />'+
        '</div></div>';
    }
    function wireImage(el,st){
      var state={file:null, removed:false};
      var inp=el.querySelector('.cm-img-file'), prev=el.querySelector('.cm-img-prev'),
          pick=el.querySelector('.cm-img-pick'), rm=el.querySelector('.cm-img-rm');
      pick.addEventListener('click',function(){inp.click();});
      inp.addEventListener('change',function(){
        var f=inp.files[0]; if(!f) return;
        if(!/^image\//.test(f.type)){ st('That file is not an image.'); return; }
        if(f.size>2*1024*1024){ st('The image must be under 2 MB.'); inp.value=''; return; }
        st('');
        state.file=f; state.removed=false;
        prev.innerHTML='<img src="'+URL.createObjectURL(f)+'" alt="" />';
        pick.textContent='Replace image'; rm.hidden=false;
      });
      rm.addEventListener('click',function(){
        state.file=null; state.removed=true; inp.value='';
        prev.textContent='No image'; pick.textContent='Choose image'; rm.hidden=true;
      });
      return state;
    }

    /* Who the item is credited to: your name, another name (a lab,
       a team), or nobody. Stored as display_name; the account id
       behind it never changes, so ownership is unaffected. */
    function authorField(name,anon){
      return '<p class="cm-sec">Publish as</p>'+
        '<label class="cat-full">Author name shown on the card'+
          '<input class="m-author" maxlength="120" value="'+esc(anon?'':name)+'" placeholder="Your name or your lab"'+(anon?' disabled':'')+' /></label>'+
        '<label class="cm-row"><input type="checkbox" class="m-anon"'+(anon?' checked':'')+' /> Publish anonymously (shown as &ldquo;Anonymous&rdquo;)</label>';
    }
    function wireAuthor(el,fallback){
      var inp=el.querySelector('.m-author'), box=el.querySelector('.m-anon');
      var kept=inp.value||fallback||'';
      box.addEventListener('change',function(){
        if(box.checked){ kept=inp.value; inp.value=''; inp.disabled=true; }
        else { inp.disabled=false; inp.value=kept||fallback||''; inp.focus(); }
      });
      return function(){ return box.checked ? 'Anonymous' : (inp.value.trim()||fallback||'Anonymous'); };
    }

    function detailFields(c,prefix){
      c=c||{};
      var lic=c.license||'';
      return '<div class="cat-fields">'+
          (kind==='skin'
            ? '<label>Card it skins<input class="m-cat" value="'+esc(catOf(c))+'" placeholder="Bandpass Filter" /></label>'
            : '<label>Category<input class="m-cat" value="'+esc(catOf(c))+'" placeholder="Filter" /></label>')+
          '<label>Tags<input class="m-tags" value="'+esc(tagsOf(c).filter(function(t){return !/^style:/.test(t);}).join(', '))+'" placeholder="filter, wavelet" /></label>'+
        '</div>'+
        (kind==='skin' ? (function(){
          var cur=(tagsOf(c).filter(function(t){return /^style:/.test(t);})[0]||'style:vst3').slice(6);
          return '<label class="cat-full">Style<select class="m-style">'+
            [['vst3','VST3'],['modular','Modular'],['minimal','Minimal'],['retro','Retro']].map(function(o){
              return '<option value="'+o[0]+'"'+(o[0]===cur?' selected':'')+'>'+o[1]+'</option>';}).join('')+
            '</select></label>';
        })() : '')+
        '<label class="cat-full">Description<textarea class="m-desc" rows="4" placeholder="What it does, and what it expects as input.">'+esc(c.description||'')+'</textarea></label>'+
        '<div class="cat-fields">'+
          '<label>Licence<select class="m-lic"><option value="">Not stated</option>'+
            LICENSES.map(function(l){return '<option'+(l===lic?' selected':'')+'>'+l+'</option>';}).join('')+'</select></label>'+
          '<label>Source repository<input class="m-repo" type="url" value="'+esc(c.repo_url||'')+'" placeholder="https://github.com/..." /></label>'+
        '</div>';
    }
    function readDetails(el){
      var cat=el.querySelector('.m-cat').value.trim();
      var tags=el.querySelector('.m-tags').value.split(',').map(function(s){return s.trim();}).filter(Boolean).slice(0,11);
      var sty=el.querySelector('.m-style');
      if(sty) tags.push('style:'+sty.value);
      return {
        description:el.querySelector('.m-desc').value.trim(),
        tags:tags, categories:cat?[cat]:[],
        license:el.querySelector('.m-lic').value,
        repo_url:el.querySelector('.m-repo').value.trim(),
        // kept for older readers of metadata
        metadata:{category:cat, tags:tags}
      };
    }
    function safeName(n){ return String(n).replace(/[^\w.-]/g,'_'); }

    function dropZone(el,label){
      var drop=el.querySelector('.cat-drop'), input=drop.querySelector('input[type=file]');
      drop.addEventListener('click',function(){input.click();});
      drop.addEventListener('keydown',function(e){if(e.key==='Enter'||e.key===' '){e.preventDefault();input.click();}});
      drop.addEventListener('dragover',function(e){e.preventDefault();drop.classList.add('over');});
      drop.addEventListener('dragleave',function(){drop.classList.remove('over');});
      drop.addEventListener('drop',function(e){e.preventDefault();drop.classList.remove('over');input.files=e.dataTransfer.files;input.dispatchEvent(new Event('change'));});
      input.addEventListener('change',function(){
        var f=input.files[0];
        drop.querySelector('span').textContent=f?f.name+' · '+fmtSize(f.size):label;
        drop.classList.toggle('has',!!f);
      });
      return input;
    }
    function dropHtml(label){
      return '<div class="cat-drop" tabindex="0" role="button"><input type="file" hidden accept="'+esc(cfg.accept)+'" />'+
        '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M7.3 15h1.4V6.4l3 3 1-1L8 3.7 3.3 8.4l1 1 3-3zM2 1h12v1.4H2z" fill="currentColor"/></svg>'+
        '<span>'+esc(label)+'</span></div>';
    }

    /* Metadata edits apply to every version, so one slug never shows
       under two different names depending on which version you hit. */
    function openEdit(x){
      if(!x) return;
      var l=x.latest;
      var anon=authorOf(l)==='Anonymous';
      var m=modal('Edit '+cfg.label,'Edit details',
        '<code>'+esc(x.slug)+'</code> &middot; applies to all '+x.versions.length+' version'+(x.versions.length>1?'s':''),
        '<label class="cat-full">Display name<input class="m-name" value="'+esc(l.name)+'" /></label>'+
        imageField(l.icon_url)+
        detailFields(l)+
        authorField(anon?(user&&user.name):authorOf(l),anon),
        'Save changes');
      var img=wireImage(m.el,m.status);
      var author=wireAuthor(m.el,user&&user.name);
      m.ok.addEventListener('click',async function(){
        var name=m.el.querySelector('.m-name').value.trim();
        if(!name){m.status('Name cannot be empty.');return;}
        var patch=Object.assign({name:name, display_name:author()},readDetails(m.el));
        m.ok.disabled=true;
        try{
          if(img.file){
            m.status('Uploading the image...');
            var up=await uploadFile(img.file,kind,x.slug,l.version,'icon-'+safeName(img.file.name));
            patch.icon_path=up.path;
          }else if(img.removed){ patch.icon_path=''; }
          m.status('Saving...');
          for(var i=0;i<x.versions.length;i++){
            var u=await patchRow(x.versions[i].id,patch);
            var idx=rows.findIndex(function(r){return r.id===u.id;});
            if(idx>-1) rows[idx]=u;
          }
          m.close(); paint(); toast('Details updated.');
        }catch(e){ m.status(e.message); m.ok.disabled=false; }
      });
    }

    function openNewVersion(x){
      if(!x) return;
      var l=x.latest;
      var m=modal('New version of '+l.name,'New version',
        '<code>'+esc(x.slug)+'</code> &middot; latest is '+esc(l.version)+'. Name, image, author and details carry over.',
        dropHtml('Drop the new file or click to browse')+
        '<div class="cat-fields">'+
          '<label>Version<input class="v-num" value="'+esc(bumpPatch(l.version))+'" /></label>'+
          '<label>Minimum app version<input class="v-min" value="'+esc(l.min_app||'')+'" placeholder="0.9.0" /></label>'+
        '</div>'+
        '<label class="cat-full">What changed<textarea class="v-notes" rows="3" placeholder="Release notes, shown on the item page."></textarea></label>',
        'Publish version');
      var input=dropZone(m.el,'Drop the new file or click to browse');
      m.ok.addEventListener('click',async function(){
        var f=input.files[0], ver=m.el.querySelector('.v-num').value.trim();
        if(!f){m.status('Pick a file.');return;}
        if(!ver){m.status('Version is required.');return;}
        if(x.versions.some(function(v){return v.version===ver;})){ m.status('Version '+ver+' already exists.');return; }
        m.ok.disabled=true; m.status('Uploading...');
        try{
          var up=await uploadFile(f,kind,x.slug,ver);
          var notes=m.el.querySelector('.v-notes').value.trim();
          var row=await insertRow({
            kind:kind, slug:x.slug, version:ver,
            name:l.name, summary:l.summary||'', description:l.description||'',
            display_name:authorOf(l),
            icon_path:l.icon_path||'',
            tags:tagsOf(l), categories:catOf(l)?[catOf(l)]:[],
            license:l.license||'', repo_url:l.repo_url||'',
            min_app:m.el.querySelector('.v-min').value.trim()||l.min_app||'',
            changelog:notes,
            storage_path:up.path, file_name:f.name, file_size:up.size, sha256:up.sha256,
            metadata:Object.assign({},l.metadata||{},notes?{changelog:notes}:{})
          });
          rows.unshift(row); m.close(); paint(); toast('Version '+ver+' published'+(row&&row.approved===1?'.':'. It is public once a moderator approves it.'));
        }catch(e){ m.status(e.message); m.ok.disabled=false; }
      });
    }

    /* -- Publish new item ------------------------------------ */
    function openPublish(){
      if(!user){
        if(window.Clerk) window.Clerk.openSignIn({afterSignInUrl:location.href});
        return;
      }
      var m=modal('Publish','Publish '+(/^[aeiou]/i.test(cfg.label)?'an ':'a ')+cfg.label,
        esc(cfg.hint)+' Max 5 MB. Need screenshots, platforms or a long readme? Use the <a href="/publish/">full publish form</a>.',
        dropHtml('Drop a file or click to browse')+
        '<div class="cat-fields">'+
          '<label>Display name<input class="m-name" /></label>'+
          '<label>Slug<input class="f-slug" /></label>'+
          '<label>Version<input class="f-version" placeholder="1.0.0" /></label>'+
          '<label>Minimum app version<input class="f-min" placeholder="0.9.0" /></label>'+
        '</div>'+
        imageField('')+
        detailFields({})+
        authorField(user.name,false),
        'Publish');
      var input=dropZone(m.el,'Drop a file or click to browse');
      var img=wireImage(m.el,m.status);
      var author=wireAuthor(m.el,user.name);
      input.addEventListener('change',function(){
        var f=input.files[0]; if(!f) return;
        var base=f.name.replace(/\.[^.]+$/,'');
        var s=m.el.querySelector('.f-slug'), n=m.el.querySelector('.m-name');
        if(!s.value) s.value=base.toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'');
        if(!n.value) n.value=base.replace(/[-_]+/g,' ').replace(/\b\w/g,function(c){return c.toUpperCase();});
      });
      m.ok.addEventListener('click',async function(){
        var f=input.files[0];
        if(!f){m.status('Pick a file first.');return;}
        var slug=m.el.querySelector('.f-slug').value.trim();
        var name=m.el.querySelector('.m-name').value.trim();
        var ver=m.el.querySelector('.f-version').value.trim()||'1.0.0';
        if(!slug||!name){m.status('Name and slug are required.');return;}
        m.ok.disabled=true;
        try{
          var icon='';
          if(img.file){
            m.status('Uploading the image...');
            icon=(await uploadFile(img.file,kind,slug,ver,'icon-'+safeName(img.file.name))).path;
          }
          m.status('Uploading the file...');
          var up=await uploadFile(f,kind,slug,ver);
          var d=readDetails(m.el);
          var row=await insertRow(Object.assign(d,{
            kind:kind, slug:slug, version:ver, name:name,
            summary:d.description.slice(0,200),
            display_name:author(),
            icon_path:icon,
            min_app:m.el.querySelector('.f-min').value.trim(),
            storage_path:up.path, file_name:f.name, file_size:up.size, sha256:up.sha256
          }));
          rows.unshift(row); m.close(); paint(); toast(row&&row.approved===1?'Published.':'Published. It shows here for you now, and for everyone once a moderator approves it.');
        }catch(e){ m.status(e.message); m.ok.disabled=false; }
      });
    }

    /* -- Boot ------------------------------------------------ */
    async function refresh(){
      grid.innerHTML=skeleton(6);
      try{
        rows=await list(kind);
        paint();
      } catch(e){
        // Never render a raw browser error into the page. It tells
        // the reader nothing and it looks broken, which is worse
        // than being briefly unavailable.
        var offline = e.offline || /offline|failed|network/i.test(e.message||'');
        grid.innerHTML =
          '<div class="cat-empty cat-err">' +
            '<b>' + (offline
              ? 'The catalogue is not answering right now.'
              : 'The catalogue could not be read.') + '</b>' +
            '<span>' + (offline
              ? 'Your connection or ours. Published ' + cfg.plural +
                ' are unaffected; nothing has been lost.'
              : esc(e.message || 'Unknown error.')) + '</span>' +
            '<button class="btn btn-secondary cat-retry">Try again</button>' +
          '</div>';
        var rt = grid.querySelector('.cat-retry');
        if (rt) rt.addEventListener('click', refresh);
        if (count) count.textContent = 'unavailable';
      }
    }

    if(search) search.addEventListener('input',paint);
    if(pubBtn) pubBtn.addEventListener('click',openPublish);
    if(mineBtn){
      mineBtn.hidden=true;
      mineBtn.addEventListener('click',function(){mineOnly=!mineOnly;paint();});
    }

    /* Clerk may resolve after us; repaint when identity lands so owner
       controls appear without a reload. */
    /* The list is read once as a visitor, often before Clerk is ready.
       A visitor only gets approved entries, so your own entry waiting
       for review never showed up. When you are known, read it again
       with your token: you then see your pending entries too. */
    function syncUser(){
      var u=me();
      var changed=(u&&u.id)!==(user&&user.id);
      user=u;
      if(changed) refresh();
    }
    if(window.Clerk && window.Clerk.loaded){ user=me(); refresh(); }
    else{
      refresh();
      var tries=0;
      var poll=setInterval(function(){
        tries++;
        if(window.Clerk && window.Clerk.loaded){clearInterval(poll);syncUser();}
        else if(tries>40) clearInterval(poll);
      },250);
    }
    if(window.Clerk && window.Clerk.addListener){
      try{ window.Clerk.addListener(function(){syncUser();}); }catch(e){}
    }
  }

  document.addEventListener('DOMContentLoaded',function(){
    document.querySelectorAll('.cat-root').forEach(mount);
  });

  window.SSCatalog={list:list,download:download,fileUrl:fileUrl};
})();
