/* ============================================================
   Signal Studio — Generic catalog client + UI controller
   ONE file drives every catalog page (extensions, cards,
   workflows, models, skins). Configure per page via
   <div class="cat-root" data-kind="...">.
   Requires: auth.js (Clerk) loaded before this file.
   ============================================================ */
(function () {
  'use strict';

  /* ── Backend config ──────────────────────────────────────── */
  var SUPABASE_URL  = 'https://rzhvbfkppvzynfescydf.supabase.co';
  var SUPABASE_ANON = 'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InJ6aHZiZmtwcHZ6eW5mZXNjeWRmIiwicm9sZSI6ImFub24iLCJpYXQiOjE3ODAzNTY1OTAsImV4cCI6MjA5NTkzMjU5MH0.70GkR3fsJrR2huEK6VPkKsARP15FXyPUEaGLpYbsDZU';
  var BUCKET  = 'cards';
  var REST    = SUPABASE_URL + '/rest/v1';
  var STORAGE = SUPABASE_URL + '/storage/v1/object';
  var HEAD    = { apikey: SUPABASE_ANON, Authorization: 'Bearer ' + SUPABASE_ANON };

  /* ── Per-kind presentation ───────────────────────────────── */
  var KINDS = {
    extension: { label:'extension', plural:'extensions', accept:'.zip',
                 badge:'EXTENSION', hint:'A zipped card folder (card.json + run.py).' },
    card:      { label:'card',      plural:'cards',      accept:'.zip',
                 badge:'CARD',      hint:'A zipped card folder (card.json + run.py).' },
    workflow:  { label:'workflow',  plural:'workflows',  accept:'.json,.ssflow',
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
  async function sha256Hex(buf){var d=await crypto.subtle.digest('SHA-256',buf);return Array.from(new Uint8Array(d)).map(function(b){return b.toString(16).padStart(2,'0');}).join('');}
  function user(){var u=window.Clerk&&window.Clerk.user;return u?{id:u.id,name:u.username||u.fullName||'Anonymous'}:null;}

  /* ── API ─────────────────────────────────────────────────── */
  async function list(kind){
    var q = REST+'/cards?select=*&order=downloads.desc,updated_at.desc';
    if(kind) q += '&kind=eq.'+encodeURIComponent(kind);
    var r = await fetch(q,{headers:HEAD});
    if(!r.ok) throw new Error('Catalog unreachable ('+r.status+')');
    return r.json();
  }

  function fileUrl(c){
    // absolute URL => hosted elsewhere (HF / R2); else Supabase Storage
    if(/^https?:\/\//i.test(c.storage_path)) return c.storage_path;
    return STORAGE+'/public/'+BUCKET+'/'+c.storage_path;
  }

  async function upload(file, meta){
    var u = user();
    if(!u) throw new Error('Sign in to publish.');
    var buf  = await file.arrayBuffer();
    var hash = await sha256Hex(buf);
    var path = meta.kind+'/'+meta.slug+'/'+meta.version+'/'+file.name;

    var up = await fetch(STORAGE+'/'+BUCKET+'/'+path,{
      method:'POST',
      headers:Object.assign({},HEAD,{'Content-Type':file.type||'application/octet-stream','x-upsert':'true'}),
      body:buf
    });
    if(!up.ok) throw new Error('Upload failed ('+up.status+')');

    var row = {
      kind:meta.kind, slug:meta.slug, version:meta.version,
      name:meta.name, description:meta.description||'',
      author_id:u.id, author_name:u.name,
      storage_path:path, file_size:buf.byteLength, sha256:hash,
      metadata:{ category:meta.category||'', tags:meta.tags||[] }
    };
    var ins = await fetch(REST+'/cards?on_conflict=kind,slug,version',{
      method:'POST',
      headers:Object.assign({},HEAD,{'Content-Type':'application/json',Prefer:'resolution=merge-duplicates,return=representation'}),
      body:JSON.stringify(row)
    });
    if(!ins.ok) throw new Error('Catalog write failed ('+ins.status+')');
    return (await ins.json())[0];
  }

  function download(c){
    fetch(REST+'/rpc/bump_download',{
      method:'POST',
      headers:Object.assign({},HEAD,{'Content-Type':'application/json'}),
      body:JSON.stringify({card_id:c.id})
    }).catch(function(){});
    var a=document.createElement('a');
    a.href=fileUrl(c);
    a.download=c.storage_path.split('/').pop();
    a.rel='noopener';
    document.body.appendChild(a); a.click(); a.remove();
  }

  /* ── Card markup (reuses .wf-card styling) ───────────────── */
  function render(c,cfg){
    var m=c.metadata||{};
    var tags=(m.tags||[]).slice(0,3).map(function(t){return '<span class="wf-tag">'+esc(t)+'</span>';}).join('');
    return ''+
    '<article class="wf-card cat-card">'+
      '<div class="wf-thumb cat-thumb">'+
        '<span class="wf-thumb-label">'+esc(m.category||cfg.badge)+'</span>'+
      '</div>'+
      '<div class="wf-body">'+
        '<div class="wf-tags">'+tags+'</div>'+
        '<h4>'+esc(c.name)+'</h4>'+
        '<p>'+esc(c.description)+'</p>'+
        '<div class="wf-meta">'+
          '<div class="wf-meta-left">'+
            '<span class="wf-author-dot">'+esc(initials(c.author_name))+'</span>'+
            '<span>'+esc(c.author_name)+'</span>'+
          '</div>'+
          '<div class="wf-meta-right">'+
            '<span>v '+esc(c.version)+'</span>'+
            '<span title="downloads">&#8595; '+c.downloads+'</span>'+
          '</div>'+
        '</div>'+
        '<button class="btn btn-secondary cat-dl" data-id="'+c.id+'">'+
          'Download'+(c.file_size?' &middot; '+fmtSize(c.file_size):'')+
        '</button>'+
      '</div>'+
    '</article>';
  }

  function skeleton(n){var s='';for(var i=0;i<n;i++)s+='<div class="cat-skel"></div>';return s;}

  /* ── Controller: one instance per .cat-root ──────────────── */
  function mount(root){
    var kind=root.dataset.kind;
    var cfg=KINDS[kind]||KINDS.extension;
    var all=[];
    var grid=root.querySelector('.cat-grid');
    var count=root.querySelector('.cat-count');
    var search=root.querySelector('.cat-search');
    var pubBtn=root.querySelector('.cat-publish');

    function paint(){
      var q=((search&&search.value)||'').toLowerCase().trim();
      var rows=!q?all:all.filter(function(c){
        var hay=(c.name+' '+c.description+' '+((c.metadata&&(c.metadata.tags||[]).join(' '))||'')).toLowerCase();
        return hay.indexOf(q)!==-1;
      });
      if(!rows.length){
        grid.innerHTML='<div class="cat-empty">'+
          (q?'No '+cfg.plural+' match &ldquo;'+esc(q)+'&rdquo;.'
            :'No '+cfg.plural+' published yet. Be the first.')+'</div>';
      } else {
        grid.innerHTML=rows.map(function(c){return render(c,cfg);}).join('');
        grid.querySelectorAll('.cat-dl').forEach(function(b){
          b.addEventListener('click',function(){
            var c=all.find(function(x){return String(x.id)===b.dataset.id;});
            if(c){download(c);c.downloads++;b.blur();}
          });
        });
      }
      if(count) count.textContent=all.length+' PUBLISHED';
    }

    async function refresh(){
      grid.innerHTML=skeleton(6);
      try{ all=await list(kind); paint(); }
      catch(e){ grid.innerHTML='<div class="cat-empty cat-err">'+esc(e.message)+'</div>'; }
    }

    if(search) search.addEventListener('input',paint);
    if(pubBtn) pubBtn.addEventListener('click',function(){openModal(kind,cfg,refresh);});
    refresh();
  }

  /* ── Publish modal (shared single instance) ──────────────── */
  var modal;
  function buildModal(){
    modal=document.createElement('div');
    modal.className='cat-modal';
    modal.innerHTML=
      '<div class="cat-modal-box">'+
        '<button class="cat-modal-x" aria-label="Close">&times;</button>'+
        '<h3 class="cat-modal-title">Publish</h3>'+
        '<p class="cat-modal-sub"></p>'+
        '<div class="cat-drop"><input type="file" hidden />'+
          '<svg viewBox="0 0 24 24" fill="none"><path d="M12 16V4m0 0L7 9m5-5l5 5M4 20h16" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/></svg>'+
          '<span>Drop a file or click to browse</span></div>'+
        '<div class="cat-fields">'+
          '<label>Display name<input class="f-name" placeholder="Wavelet denoising suite" /></label>'+
          '<label>Slug<input class="f-slug" placeholder="wavelet-suite" /></label>'+
          '<label>Version<input class="f-version" placeholder="1.0.0" /></label>'+
          '<label>Category<input class="f-cat" placeholder="FILTER" /></label>'+
        '</div>'+
        '<label class="cat-full">Tags<input class="f-tags" placeholder="filter, wavelet, denoising" /></label>'+
        '<label class="cat-full">Description<textarea class="f-desc" rows="3" placeholder="What it does, in one or two sentences."></textarea></label>'+
        '<div class="cat-modal-foot">'+
          '<span class="cat-status"></span>'+
          '<div class="cat-modal-btns">'+
            '<button class="btn btn-secondary cat-cancel">Cancel</button>'+
            '<button class="btn btn-primary cat-submit">Publish</button>'+
          '</div>'+
        '</div>'+
      '</div>';
    document.body.appendChild(modal);

    var drop=modal.querySelector('.cat-drop');
    var input=modal.querySelector('input[type=file]');
    drop.addEventListener('click',function(){input.click();});
    drop.addEventListener('dragover',function(e){e.preventDefault();drop.classList.add('over');});
    drop.addEventListener('dragleave',function(){drop.classList.remove('over');});
    drop.addEventListener('drop',function(e){
      e.preventDefault();drop.classList.remove('over');
      input.files=e.dataTransfer.files;showFile();
    });
    input.addEventListener('change',showFile);
    function showFile(){
      var f=input.files[0];
      drop.querySelector('span').textContent=f?f.name+' \u00b7 '+fmtSize(f.size):'Drop a file or click to browse';
      drop.classList.toggle('has',!!f);
      if(f){
        var base=f.name.replace(/\.[^.]+$/,'');
        var slug=modal.querySelector('.f-slug');
        var name=modal.querySelector('.f-name');
        if(!slug.value) slug.value=base.toLowerCase().replace(/[^a-z0-9]+/g,'-');
        if(!name.value) name.value=base.replace(/[-_]+/g,' ').replace(/\b\w/g,function(m){return m.toUpperCase();});
      }
    }
    modal.querySelector('.cat-modal-x').addEventListener('click',close);
    modal.querySelector('.cat-cancel').addEventListener('click',close);
    modal.addEventListener('click',function(e){if(e.target===modal)close();});
    document.addEventListener('keydown',function(e){
      if(e.key==='Escape'&&modal.classList.contains('open'))close();
    });
  }
  function close(){modal.classList.remove('open');}

  function openModal(kind,cfg,onDone){
    if(!modal) buildModal();
    if(!user()){
      if(window.Clerk) window.Clerk.openSignIn({afterSignInUrl:location.href});
      return;
    }
    modal.querySelector('.cat-modal-title').textContent='Publish '+(/^[aeiou]/i.test(cfg.label)?'an ':'a ')+cfg.label;
    modal.querySelector('.cat-modal-sub').textContent=cfg.hint+' Max 5 MB.';
    modal.querySelector('input[type=file]').setAttribute('accept',cfg.accept);
    modal.querySelector('.cat-status').textContent='';
    modal.classList.add('open');

    var submit=modal.querySelector('.cat-submit');
    var fresh=submit.cloneNode(true);
    submit.parentNode.replaceChild(fresh,submit);
    fresh.addEventListener('click',async function(){
      var status=modal.querySelector('.cat-status');
      var f=modal.querySelector('input[type=file]').files[0];
      if(!f){status.textContent='Pick a file first.';return;}
      var meta={
        kind:kind,
        slug:modal.querySelector('.f-slug').value.trim(),
        version:modal.querySelector('.f-version').value.trim()||'1.0.0',
        name:modal.querySelector('.f-name').value.trim(),
        category:modal.querySelector('.f-cat').value.trim().toUpperCase(),
        description:modal.querySelector('.f-desc').value.trim(),
        tags:modal.querySelector('.f-tags').value.split(',').map(function(s){return s.trim();}).filter(Boolean)
      };
      if(!meta.slug||!meta.name){status.textContent='Name and slug are required.';return;}
      fresh.disabled=true;status.textContent='Uploading\u2026';
      try{
        await upload(f,meta);
        status.textContent='\u2713 Published';
        setTimeout(function(){close();onDone();resetForm();},650);
      }catch(e){status.textContent=e.message;}
      finally{fresh.disabled=false;}
    });
  }
  function resetForm(){
    modal.querySelectorAll('input:not([type=file]), textarea').forEach(function(i){i.value='';});
    modal.querySelector('input[type=file]').value='';
    var drop=modal.querySelector('.cat-drop');
    drop.classList.remove('has');
    drop.querySelector('span').textContent='Drop a file or click to browse';
  }

  /* ── Boot ────────────────────────────────────────────────── */
  document.addEventListener('DOMContentLoaded',function(){
    document.querySelectorAll('.cat-root').forEach(mount);
  });

  window.SSCatalog={list:list,upload:upload,download:download,fileUrl:fileUrl};
})();
