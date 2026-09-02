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

  /* ── Backend ─────────────────────────────────────────────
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

  /* ── Per-kind presentation ───────────────────────────────── */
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
                 badge:'SKIN',      hint:'A card faceplate (.sscard).' }
  };

  /* ── Utils ───────────────────────────────────────────────── */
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
    return u?{id:u.id,name:u.username||u.fullName||'Anonymous'}:null;
  }

  /* ── API ─────────────────────────────────────────────────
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

  async function uploadFile(file, kind, slug, version) {
    var buf = await file.arrayBuffer();
    var hash = await sha256Hex(buf);
    var user = me();
    if (!user) throw new Error('Sign in first.');

    // Keys are namespaced by user id; the server refuses any other
    // prefix, so one author cannot overwrite another's file.
    var path = 'u/' + user.id + '/' + kind + '/' + slug + '/' + version + '/' + file.name;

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

  /* ── Toast ───────────────────────────────────────────────── */
  var toastEl;
  function toast(msg,kind){
    if(!toastEl){toastEl=document.createElement('div');toastEl.className='cat-toast';document.body.appendChild(toastEl);}
    toastEl.textContent=msg;
    toastEl.className='cat-toast show'+(kind?' '+kind:'');
    clearTimeout(toastEl._t);
    toastEl._t=setTimeout(function(){toastEl.className='cat-toast';},3200);
  }

  /* ── Confirm ─────────────────────────────────────────────── */
  function confirmDialog(title,body,danger){
    return new Promise(function(resolve){
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.innerHTML='<div class="cat-modal-box cat-confirm"><h3>'+esc(title)+'</h3><p>'+body+'</p>'+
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

  /* ── Card markup ─────────────────────────────────────────── */
  function render(group,cfg,owned){
    var c=group.latest, m=c.metadata||{};
    var tags=(m.tags||[]).slice(0,3).map(function(t){return '<span class="wf-tag">'+esc(t)+'</span>';}).join('');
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
          return '<tr><td><code>'+esc(v.version)+'</code>'+(i===0?' <span class="cat-latest">latest</span>':'')+'</td>'+
            '<td>'+fmtSize(v.file_size)+'</td><td>&#8595; '+(v.downloads||0)+'</td>'+
            '<td>'+esc(fmtDate(v.updated_at))+'</td>'+
            '<td class="cat-vact"><button class="cat-mini cat-mini-danger" data-delver="'+v.id+'">Delete</button></td></tr>';
        }).join('')+
      '</tbody></table></div>') : '';

    return '<article class="wf-card cat-card'+(owned?' cat-card-own':'')+'">'+
      '<div class="wf-thumb cat-thumb"><span class="wf-thumb-label">'+esc(m.category||cfg.badge)+'</span></div>'+
      '<div class="wf-body">'+
        '<div class="wf-tags">'+tags+'</div>'+
        '<h4>'+esc(c.name)+'</h4>'+
        '<p>'+esc(c.description)+'</p>'+
        '<div class="wf-meta">'+
          '<div class="wf-meta-left"><span class="wf-author-dot">'+esc(initials(c.author_name))+'</span>'+
            '<span>'+esc(c.author_name)+'</span></div>'+
          '<div class="wf-meta-right"><span>v '+esc(c.version)+'</span>'+
            '<span title="downloads">&#8595; '+group.downloads+'</span></div>'+
        '</div>'+
        '<button class="btn btn-secondary cat-dl" data-id="'+c.id+'">Download'+
          (c.file_size?' &middot; '+fmtSize(c.file_size):'')+'</button>'+
        ownerBar + vTable +
      '</div>'+
    '</article>';
  }

  function skeleton(n){var s='';for(var i=0;i<n;i++)s+='<div class="cat-skel"></div>';return s;}

  /* ── Controller ──────────────────────────────────────────── */
  function mount(root){
    var kind=root.dataset.kind;
    var cfg=KINDS[kind]||KINDS.extension;
    var rows=[], user=null, mineOnly=false;

    var grid=root.querySelector('.cat-grid');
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

    /* ── Owner actions ─────────────────────────────────────── */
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

    /* Metadata edits apply to every version, so one slug never shows
       under two different names depending on which version you hit. */
    function openEdit(x){
      if(!x) return;
      var l=x.latest, m=l.metadata||{};
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.innerHTML='<div class="cat-modal-box">'+
        '<button class="cat-modal-x">&times;</button>'+
        '<h3 class="cat-modal-title">Edit details</h3>'+
        '<p class="cat-modal-sub"><code>'+esc(x.slug)+'</code> &middot; applies to all '+
          x.versions.length+' version'+(x.versions.length>1?'s':'')+'</p>'+
        '<div class="cat-fields">'+
          '<label>Display name<input class="e-name" value="'+esc(l.name)+'" /></label>'+
          '<label>Category<input class="e-cat" value="'+esc(m.category||'')+'" /></label>'+
        '</div>'+
        '<label class="cat-full">Tags<input class="e-tags" value="'+esc((m.tags||[]).join(', '))+'" /></label>'+
        '<label class="cat-full">Description<textarea class="e-desc" rows="4">'+esc(l.description||'')+'</textarea></label>'+
        '<div class="cat-modal-foot"><span class="cat-status"></span><div class="cat-modal-btns">'+
          '<button class="btn btn-secondary e-cancel">Cancel</button>'+
          '<button class="btn btn-primary e-save">Save changes</button>'+
        '</div></div></div>';
      document.body.appendChild(el);
      function close(){el.remove();}
      el.querySelector('.cat-modal-x').addEventListener('click',close);
      el.querySelector('.e-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});

      el.querySelector('.e-save').addEventListener('click',async function(){
        var st=el.querySelector('.cat-status');
        var patch={
          name:el.querySelector('.e-name').value.trim(),
          description:el.querySelector('.e-desc').value.trim(),
          metadata:{
            category:el.querySelector('.e-cat').value.trim().toUpperCase(),
            tags:el.querySelector('.e-tags').value.split(',').map(function(s){return s.trim();}).filter(Boolean)
          }
        };
        if(!patch.name){st.textContent='Name cannot be empty.';return;}
        st.textContent='Saving\u2026';
        try{
          for(var i=0;i<x.versions.length;i++){
            var u=await patchRow(x.versions[i].id,patch);
            var idx=rows.findIndex(function(r){return r.id===u.id;});
            if(idx>-1) rows[idx]=u;
          }
          close(); paint(); toast('Details updated.');
        }catch(e){ st.textContent=e.message; }
      });
    }

    function openNewVersion(x){
      if(!x) return;
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.innerHTML='<div class="cat-modal-box">'+
        '<button class="cat-modal-x">&times;</button>'+
        '<h3 class="cat-modal-title">New version</h3>'+
        '<p class="cat-modal-sub"><code>'+esc(x.slug)+'</code> &middot; latest is '+esc(x.latest.version)+'</p>'+
        '<div class="cat-drop"><input type="file" hidden accept="'+esc(cfg.accept)+'" />'+
          '<svg viewBox="0 0 24 24" fill="none"><path d="M12 16V4m0 0L7 9m5-5l5 5M4 20h16" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/></svg>'+
          '<span>Drop the new file or click to browse</span></div>'+
        '<label class="cat-full">Version<input class="v-num" value="'+esc(bumpPatch(x.latest.version))+'" /></label>'+
        '<label class="cat-full">What changed<textarea class="v-notes" rows="3" placeholder="Optional changelog."></textarea></label>'+
        '<div class="cat-modal-foot"><span class="cat-status"></span><div class="cat-modal-btns">'+
          '<button class="btn btn-secondary v-cancel">Cancel</button>'+
          '<button class="btn btn-primary v-save">Publish version</button>'+
        '</div></div></div>';
      document.body.appendChild(el);
      function close(){el.remove();}
      el.querySelector('.cat-modal-x').addEventListener('click',close);
      el.querySelector('.v-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});

      var drop=el.querySelector('.cat-drop'), input=el.querySelector('input[type=file]');
      drop.addEventListener('click',function(){input.click();});
      drop.addEventListener('dragover',function(e){e.preventDefault();drop.classList.add('over');});
      drop.addEventListener('dragleave',function(){drop.classList.remove('over');});
      drop.addEventListener('drop',function(e){e.preventDefault();drop.classList.remove('over');input.files=e.dataTransfer.files;show();});
      input.addEventListener('change',show);
      function show(){
        var f=input.files[0];
        drop.querySelector('span').textContent=f?f.name+' \u00b7 '+fmtSize(f.size):'Drop the new file or click to browse';
        drop.classList.toggle('has',!!f);
      }

      el.querySelector('.v-save').addEventListener('click',async function(){
        var st=el.querySelector('.cat-status');
        var f=input.files[0], ver=el.querySelector('.v-num').value.trim();
        if(!f){st.textContent='Pick a file.';return;}
        if(!ver){st.textContent='Version is required.';return;}
        if(x.versions.some(function(v){return v.version===ver;})){
          st.textContent='Version '+ver+' already exists.';return;
        }
        st.textContent='Uploading\u2026';
        try{
          var up=await uploadFile(f,kind,x.slug,ver);
          var l=x.latest, m=l.metadata||{};
          var notes=el.querySelector('.v-notes').value.trim();
          var row=await insertRow({
            kind:kind, slug:x.slug, version:ver,
            name:l.name, description:l.description||'',
            author_id:user.id, author_name:user.name,
            storage_path:up.path, file_size:up.size, sha256:up.sha256,
            min_app_ver:l.min_app_ver||null,
            metadata:Object.assign({},m,notes?{changelog:notes}:{})
          });
          rows.unshift(row); close(); paint(); toast('Version '+ver+' published.');
        }catch(e){ st.textContent=e.message; }
      });
    }

    /* ── Publish new item ──────────────────────────────────── */
    function openPublish(){
      if(!user){
        if(window.Clerk) window.Clerk.openSignIn({afterSignInUrl:location.href});
        return;
      }
      var el=document.createElement('div');
      el.className='cat-modal open';
      el.innerHTML='<div class="cat-modal-box">'+
        '<button class="cat-modal-x">&times;</button>'+
        '<h3 class="cat-modal-title">Publish '+(/^[aeiou]/i.test(cfg.label)?'an ':'a ')+cfg.label+'</h3>'+
        '<p class="cat-modal-sub">'+esc(cfg.hint)+' Max 5 MB.</p>'+
        '<div class="cat-drop"><input type="file" hidden accept="'+esc(cfg.accept)+'" />'+
          '<svg viewBox="0 0 24 24" fill="none"><path d="M12 16V4m0 0L7 9m5-5l5 5M4 20h16" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/></svg>'+
          '<span>Drop a file or click to browse</span></div>'+
        '<div class="cat-fields">'+
          '<label>Display name<input class="f-name" /></label>'+
          '<label>Slug<input class="f-slug" /></label>'+
          '<label>Version<input class="f-version" placeholder="1.0.0" /></label>'+
          '<label>Category<input class="f-cat" placeholder="FILTER" /></label>'+
        '</div>'+
        '<label class="cat-full">Tags<input class="f-tags" placeholder="filter, wavelet" /></label>'+
        '<label class="cat-full">Description<textarea class="f-desc" rows="3"></textarea></label>'+
        '<div class="cat-modal-foot"><span class="cat-status"></span><div class="cat-modal-btns">'+
          '<button class="btn btn-secondary p-cancel">Cancel</button>'+
          '<button class="btn btn-primary p-save">Publish</button>'+
        '</div></div></div>';
      document.body.appendChild(el);
      function close(){el.remove();}
      el.querySelector('.cat-modal-x').addEventListener('click',close);
      el.querySelector('.p-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});

      var drop=el.querySelector('.cat-drop'), input=el.querySelector('input[type=file]');
      drop.addEventListener('click',function(){input.click();});
      drop.addEventListener('dragover',function(e){e.preventDefault();drop.classList.add('over');});
      drop.addEventListener('dragleave',function(){drop.classList.remove('over');});
      drop.addEventListener('drop',function(e){e.preventDefault();drop.classList.remove('over');input.files=e.dataTransfer.files;show();});
      input.addEventListener('change',show);
      function show(){
        var f=input.files[0];
        drop.querySelector('span').textContent=f?f.name+' \u00b7 '+fmtSize(f.size):'Drop a file or click to browse';
        drop.classList.toggle('has',!!f);
        if(f){
          var base=f.name.replace(/\.[^.]+$/,'');
          var s=el.querySelector('.f-slug'), n=el.querySelector('.f-name');
          if(!s.value) s.value=base.toLowerCase().replace(/[^a-z0-9]+/g,'-');
          if(!n.value) n.value=base.replace(/[-_]+/g,' ').replace(/\b\w/g,function(c){return c.toUpperCase();});
        }
      }

      el.querySelector('.p-save').addEventListener('click',async function(){
        var st=el.querySelector('.cat-status');
        var f=input.files[0];
        if(!f){st.textContent='Pick a file first.';return;}
        var slug=el.querySelector('.f-slug').value.trim();
        var name=el.querySelector('.f-name').value.trim();
        var ver=el.querySelector('.f-version').value.trim()||'1.0.0';
        if(!slug||!name){st.textContent='Name and slug are required.';return;}
        st.textContent='Uploading\u2026';
        try{
          var up=await uploadFile(f,kind,slug,ver);
          var row=await insertRow({
            kind:kind, slug:slug, version:ver, name:name,
            description:el.querySelector('.f-desc').value.trim(),
            author_id:user.id, author_name:user.name,
            storage_path:up.path, file_size:up.size, sha256:up.sha256,
            metadata:{
              category:el.querySelector('.f-cat').value.trim().toUpperCase(),
              tags:el.querySelector('.f-tags').value.split(',').map(function(s2){return s2.trim();}).filter(Boolean)
            }
          });
          rows.unshift(row); close(); paint(); toast('Published.');
        }catch(e){ st.textContent=e.message; }
      });
    }

    /* ── Boot ──────────────────────────────────────────────── */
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
    function syncUser(){
      var u=me();
      var changed=(u&&u.id)!==(user&&user.id);
      user=u;
      if(changed && rows.length) paint();
    }
    if(window.Clerk && window.Clerk.loaded){ syncUser(); refresh(); }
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
