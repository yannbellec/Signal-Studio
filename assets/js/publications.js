/* ============================================================
   Signal Studio — Publications dashboard
   Everything the author can do with what they published:
   view, edit metadata, replace the file, publish a new version,
   delete a version, delete a whole item.

   Requires auth.js (Clerk). Standalone: does not depend on catalog.js.
   ============================================================ */
(function () {
  'use strict';

  /* ── Backend ─────────────────────────────────────────────── */
  var SUPABASE_URL  = 'https://rzhvbfkppvzynfescydf.supabase.co';
  var SUPABASE_ANON = 'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InJ6aHZiZmtwcHZ6eW5mZXNjeWRmIiwicm9sZSI6ImFub24iLCJpYXQiOjE3ODAzNTY1OTAsImV4cCI6MjA5NTkzMjU5MH0.70GkR3fsJrR2huEK6VPkKsARP15FXyPUEaGLpYbsDZU';
  var BUCKET  = 'cards';
  var REST    = SUPABASE_URL + '/rest/v1';
  var STORAGE = SUPABASE_URL + '/storage/v1/object';
  var HEAD    = { apikey: SUPABASE_ANON, Authorization: 'Bearer ' + SUPABASE_ANON };

  var KIND_LABEL = {
    extension: 'Extension', card: 'Card', workflow: 'Workflow',
    model: 'Model', skin: 'Skin'
  };
  var KIND_PAGE = {
    extension: '/extensions/', card: '/cards/', workflow: '/workflows/',
    model: '/models/', skin: '/instruments/'
  };
  var KIND_ACCEPT = {
    extension: '.zip', card: '.zip', workflow: '.json,.ssflow',
    model: '.json,.pt,.onnx', skin: '.sscard,.json'
  };

  /* ── Utils ───────────────────────────────────────────────── */
  function esc(s){return String(s==null?'':s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');}
  function fmtSize(b){if(!b)return '—';if(b<1024)return b+' B';if(b<1048576)return Math.round(b/1024)+' KB';return (b/1048576).toFixed(1)+' MB';}
  function fmtDate(iso){
    if(!iso) return '—';
    var d=new Date(iso), now=new Date(), diff=(now-d)/1000;
    if(diff<60) return 'just now';
    if(diff<3600) return Math.floor(diff/60)+'m ago';
    if(diff<86400) return Math.floor(diff/3600)+'h ago';
    if(diff<2592000) return Math.floor(diff/86400)+'d ago';
    return d.toLocaleDateString(undefined,{year:'numeric',month:'short',day:'numeric'});
  }
  function cmpVer(a,b){
    var pa=String(a).split('.').map(Number), pb=String(b).split('.').map(Number);
    for(var i=0;i<Math.max(pa.length,pb.length);i++){
      var x=pa[i]||0, y=pb[i]||0;
      if(x!==y) return y-x;   // desc
    }
    return 0;
  }
  function bumpPatch(v){
    var p=String(v||'1.0.0').split('.').map(Number);
    while(p.length<3) p.push(0);
    p[2]=(p[2]||0)+1;
    return p.join('.');
  }
  async function sha256Hex(buf){
    var d=await crypto.subtle.digest('SHA-256',buf);
    return Array.from(new Uint8Array(d)).map(function(b){return b.toString(16).padStart(2,'0');}).join('');
  }
  function me(){
    var u=window.Clerk&&window.Clerk.user;
    return u?{id:u.id,name:u.username||u.fullName||'Anonymous'}:null;
  }

  /* ── API ─────────────────────────────────────────────────── */
  async function fetchMine(authorId){
    var url=REST+'/cards?select=*&author_id=eq.'+encodeURIComponent(authorId)+'&order=updated_at.desc';
    var r=await fetch(url,{headers:HEAD});
    if(!r.ok) throw new Error('Could not load your publications ('+r.status+')');
    return r.json();
  }

  async function patchRow(id, patch){
    var r=await fetch(REST+'/cards?id=eq.'+id,{
      method:'PATCH',
      headers:Object.assign({},HEAD,{'Content-Type':'application/json',Prefer:'return=representation'}),
      body:JSON.stringify(patch)
    });
    if(!r.ok) throw new Error('Update failed ('+r.status+')');
    var j=await r.json();
    return j[0];
  }

  async function deleteRow(id){
    var r=await fetch(REST+'/cards?id=eq.'+id,{method:'DELETE',headers:HEAD});
    if(!r.ok) throw new Error('Delete failed ('+r.status+')');
  }

  async function deleteFile(path){
    if(!path || /^https?:\/\//i.test(path)) return;   // external host: leave alone
    try{
      await fetch(STORAGE+'/'+BUCKET+'/'+path,{method:'DELETE',headers:HEAD});
    }catch(e){ /* orphaned file is not fatal */ }
  }

  async function uploadFile(file, kind, slug, version){
    var buf=await file.arrayBuffer();
    var hash=await sha256Hex(buf);
    var path=kind+'/'+slug+'/'+version+'/'+file.name;
    var r=await fetch(STORAGE+'/'+BUCKET+'/'+path,{
      method:'POST',
      headers:Object.assign({},HEAD,{'Content-Type':file.type||'application/octet-stream','x-upsert':'true'}),
      body:buf
    });
    if(!r.ok) throw new Error('File upload failed ('+r.status+')');
    return {path:path, size:buf.byteLength, sha256:hash};
  }

  async function insertRow(row){
    var r=await fetch(REST+'/cards?on_conflict=kind,slug,version',{
      method:'POST',
      headers:Object.assign({},HEAD,{'Content-Type':'application/json',Prefer:'resolution=merge-duplicates,return=representation'}),
      body:JSON.stringify(row)
    });
    if(!r.ok) throw new Error('Publish failed ('+r.status+')');
    return (await r.json())[0];
  }

  function publicUrl(c){
    if(/^https?:\/\//i.test(c.storage_path)) return c.storage_path;
    return STORAGE+'/public/'+BUCKET+'/'+c.storage_path;
  }

  /* ── Toast ───────────────────────────────────────────────── */
  var toastEl;
  function toast(msg, kind){
    if(!toastEl){
      toastEl=document.createElement('div');
      toastEl.className='pub-toast';
      document.body.appendChild(toastEl);
    }
    toastEl.textContent=msg;
    toastEl.className='pub-toast show'+(kind?' '+kind:'');
    clearTimeout(toastEl._t);
    toastEl._t=setTimeout(function(){toastEl.className='pub-toast';},3200);
  }

  /* ── Confirm dialog ──────────────────────────────────────── */
  function confirmDialog(title, body, danger){
    return new Promise(function(resolve){
      var el=document.createElement('div');
      el.className='pub-modal open';
      el.innerHTML=
        '<div class="pub-modal-box pub-confirm">'+
          '<h3>'+esc(title)+'</h3>'+
          '<p>'+body+'</p>'+
          '<div class="pub-modal-foot">'+
            '<button class="btn btn-secondary pc-no">Cancel</button>'+
            '<button class="btn '+(danger?'pub-btn-danger':'btn-primary')+' pc-yes">'+
              (danger?'Delete':'Confirm')+'</button>'+
          '</div>'+
        '</div>';
      document.body.appendChild(el);
      function done(v){ el.remove(); resolve(v); }
      el.querySelector('.pc-no').addEventListener('click',function(){done(false);});
      el.querySelector('.pc-yes').addEventListener('click',function(){done(true);});
      el.addEventListener('click',function(e){if(e.target===el)done(false);});
      document.addEventListener('keydown',function esc_(e){
        if(e.key==='Escape'){document.removeEventListener('keydown',esc_);done(false);}
      });
    });
  }

  /* ── Main controller ─────────────────────────────────────── */
  function mount(root){
    var rows=[], user=null, filterKind='', query='';

    var gate    = root.querySelector('.pub-gate');
    var loading = root.querySelector('.pub-loading');
    var content = root.querySelector('.pub-content');
    var statsEl = root.querySelector('.pub-stats');
    var listEl  = root.querySelector('.pub-list');
    var searchEl= root.querySelector('.pub-search');
    var filterEl= root.querySelector('.pub-filters');

    /* group rows by kind+slug, versions sorted desc */
    function grouped(){
      var map={};
      rows.forEach(function(r){
        var k=r.kind+'::'+r.slug;
        (map[k]=map[k]||[]).push(r);
      });
      return Object.keys(map).map(function(k){
        var vs=map[k].slice().sort(function(a,b){return cmpVer(a.version,b.version);});
        return {
          key:k, kind:vs[0].kind, slug:vs[0].slug,
          latest:vs[0], versions:vs,
          downloads:vs.reduce(function(s,v){return s+(v.downloads||0);},0),
          updated:vs.reduce(function(m,v){return v.updated_at>m?v.updated_at:m;},'')
        };
      }).sort(function(a,b){return a.updated<b.updated?1:-1;});
    }

    function paintStats(){
      var g=grouped();
      var dl=rows.reduce(function(s,r){return s+(r.downloads||0);},0);
      var kinds={};
      g.forEach(function(x){kinds[x.kind]=(kinds[x.kind]||0)+1;});
      var kindBits=Object.keys(kinds).map(function(k){
        return '<span class="pub-kindchip">'+esc(KIND_LABEL[k]||k)+' &middot; '+kinds[k]+'</span>';
      }).join('');
      statsEl.innerHTML=
        '<div class="pub-stat"><span class="pub-stat-num">'+g.length+'</span><span class="pub-stat-label">Published items</span></div>'+
        '<div class="pub-stat"><span class="pub-stat-num">'+rows.length+'</span><span class="pub-stat-label">Total versions</span></div>'+
        '<div class="pub-stat"><span class="pub-stat-num">'+dl+'</span><span class="pub-stat-label">Downloads</span></div>'+
        '<div class="pub-stat pub-stat-wide">'+(kindBits||'<span class="pub-muted">Nothing published yet</span>')+'</div>';
    }

    function paint(){
      paintStats();
      var g=grouped().filter(function(x){
        if(filterKind && x.kind!==filterKind) return false;
        if(query){
          var hay=(x.latest.name+' '+x.slug+' '+(x.latest.description||'')).toLowerCase();
          if(hay.indexOf(query)===-1) return false;
        }
        return true;
      });

      if(!g.length){
        listEl.innerHTML='<div class="pub-empty">'+
          (rows.length? 'Nothing matches this filter.'
                      : 'You haven\'t published anything yet. Publish from the '+
                        '<a href="/extensions/">Extensions</a> or <a href="/cards/">Cards</a> page.')+
          '</div>';
        return;
      }

      listEl.innerHTML=g.map(function(x){
        var l=x.latest, m=l.metadata||{};
        var tags=(m.tags||[]).map(function(t){return '<span class="wf-tag">'+esc(t)+'</span>';}).join('');
        var vRows=x.versions.map(function(v,i){
          return '<tr>'+
            '<td><code>'+esc(v.version)+'</code>'+(i===0?' <span class="pub-latest">latest</span>':'')+'</td>'+
            '<td>'+fmtSize(v.file_size)+'</td>'+
            '<td>'+(v.downloads||0)+'</td>'+
            '<td>'+esc(fmtDate(v.updated_at))+'</td>'+
            '<td class="pub-vactions">'+
              '<a class="pub-mini" href="'+esc(publicUrl(v))+'" download>Download</a>'+
              '<button class="pub-mini pub-mini-danger" data-delver="'+v.id+'">Delete</button>'+
            '</td></tr>';
        }).join('');

        return '<article class="pub-item" data-key="'+esc(x.key)+'">'+
          '<div class="pub-item-head">'+
            '<div class="pub-item-id">'+
              '<span class="pub-kind">'+esc(KIND_LABEL[x.kind]||x.kind)+'</span>'+
              '<h4>'+esc(l.name)+'</h4>'+
              '<code class="pub-slug">'+esc(x.slug)+'</code>'+
            '</div>'+
            '<div class="pub-item-metrics">'+
              '<span title="total downloads">&#8595; '+x.downloads+'</span>'+
              '<span>'+x.versions.length+' version'+(x.versions.length>1?'s':'')+'</span>'+
              '<span>'+esc(fmtDate(x.updated))+'</span>'+
            '</div>'+
          '</div>'+
          '<p class="pub-desc">'+esc(l.description||'No description.')+'</p>'+
          '<div class="wf-tags">'+tags+'</div>'+
          '<div class="pub-actions">'+
            '<button class="btn btn-secondary btn-sm" data-edit="'+esc(x.key)+'">Edit details</button>'+
            '<button class="btn btn-secondary btn-sm" data-newver="'+esc(x.key)+'">New version</button>'+
            '<a class="btn btn-ghost btn-sm" href="'+esc(KIND_PAGE[x.kind]||'/')+'">View public page</a>'+
            '<button class="btn btn-ghost btn-sm pub-toggle" data-toggle="'+esc(x.key)+'">Versions</button>'+
            '<button class="btn btn-ghost btn-sm pub-danger-text" data-delall="'+esc(x.key)+'">Delete item</button>'+
          '</div>'+
          '<div class="pub-versions" hidden>'+
            '<table class="pub-vtable"><thead><tr>'+
              '<th>Version</th><th>Size</th><th>Downloads</th><th>Updated</th><th></th>'+
            '</tr></thead><tbody>'+vRows+'</tbody></table>'+
          '</div>'+
        '</article>';
      }).join('');

      wireList(g);
    }

    function findGroup(g,key){ return g.filter(function(x){return x.key===key;})[0]; }

    function wireList(g){
      listEl.querySelectorAll('[data-toggle]').forEach(function(b){
        b.addEventListener('click',function(){
          var box=b.closest('.pub-item').querySelector('.pub-versions');
          box.hidden=!box.hidden;
          b.classList.toggle('on',!box.hidden);
        });
      });
      listEl.querySelectorAll('[data-edit]').forEach(function(b){
        b.addEventListener('click',function(){ openEdit(findGroup(g,b.dataset.edit)); });
      });
      listEl.querySelectorAll('[data-newver]').forEach(function(b){
        b.addEventListener('click',function(){ openNewVersion(findGroup(g,b.dataset.newver)); });
      });
      listEl.querySelectorAll('[data-delver]').forEach(function(b){
        b.addEventListener('click',function(){ delVersion(b.dataset.delver); });
      });
      listEl.querySelectorAll('[data-delall]').forEach(function(b){
        b.addEventListener('click',function(){ delItem(findGroup(g,b.dataset.delall)); });
      });
    }

    /* ── Actions ───────────────────────────────────────────── */
    async function delVersion(id){
      var row=rows.filter(function(r){return String(r.id)===String(id);})[0];
      if(!row) return;
      var siblings=rows.filter(function(r){return r.kind===row.kind&&r.slug===row.slug;});
      if(siblings.length===1){
        var ok0=await confirmDialog('Delete the only version?',
          'This is the last version of <b>'+esc(row.name)+'</b>. Deleting it removes the item entirely.',true);
        if(!ok0) return;
      }else{
        var ok1=await confirmDialog('Delete version '+esc(row.version)+'?',
          'Version <b>'+esc(row.version)+'</b> of <b>'+esc(row.name)+'</b> will be permanently removed. Other versions stay.',true);
        if(!ok1) return;
      }
      try{
        await deleteRow(row.id);
        await deleteFile(row.storage_path);
        rows=rows.filter(function(r){return String(r.id)!==String(id);});
        paint(); toast('Version deleted.');
      }catch(e){ toast(e.message,'err'); }
    }

    async function delItem(x){
      if(!x) return;
      var ok=await confirmDialog('Delete '+esc(x.latest.name)+'?',
        'All <b>'+x.versions.length+'</b> version'+(x.versions.length>1?'s':'')+
        ' will be permanently removed, along with the uploaded files. '+
        'Anyone who already downloaded it keeps their copy, but it disappears from the catalog and the in-app Market.',true);
      if(!ok) return;
      try{
        for(var i=0;i<x.versions.length;i++){
          await deleteRow(x.versions[i].id);
          await deleteFile(x.versions[i].storage_path);
        }
        var ids=x.versions.map(function(v){return String(v.id);});
        rows=rows.filter(function(r){return ids.indexOf(String(r.id))===-1;});
        paint(); toast('Item deleted.');
      }catch(e){ toast(e.message,'err'); }
    }

    /* Edit metadata — applies to every version of the item, so the
       catalog doesn't show the same slug under different names. */
    function openEdit(x){
      if(!x) return;
      var l=x.latest, m=l.metadata||{};
      var el=document.createElement('div');
      el.className='pub-modal open';
      el.innerHTML=
        '<div class="pub-modal-box">'+
          '<button class="pub-modal-x">&times;</button>'+
          '<h3>Edit details</h3>'+
          '<p class="pub-modal-sub"><code>'+esc(x.slug)+'</code> &middot; applies to all '+
            x.versions.length+' version'+(x.versions.length>1?'s':'')+'</p>'+
          '<label>Display name<input class="e-name" value="'+esc(l.name)+'" /></label>'+
          '<label>Category<input class="e-cat" value="'+esc(m.category||'')+'" /></label>'+
          '<label>Tags<input class="e-tags" value="'+esc((m.tags||[]).join(', '))+'" /></label>'+
          '<label>Description<textarea class="e-desc" rows="4">'+esc(l.description||'')+'</textarea></label>'+
          '<div class="pub-modal-foot">'+
            '<span class="pub-status"></span>'+
            '<div class="pub-modal-btns">'+
              '<button class="btn btn-secondary e-cancel">Cancel</button>'+
              '<button class="btn btn-primary e-save">Save changes</button>'+
            '</div>'+
          '</div>'+
        '</div>';
      document.body.appendChild(el);
      function close(){el.remove();}
      el.querySelector('.pub-modal-x').addEventListener('click',close);
      el.querySelector('.e-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});

      el.querySelector('.e-save').addEventListener('click',async function(){
        var st=el.querySelector('.pub-status');
        var patch={
          name: el.querySelector('.e-name').value.trim(),
          description: el.querySelector('.e-desc').value.trim(),
          metadata: {
            category: el.querySelector('.e-cat').value.trim().toUpperCase(),
            tags: el.querySelector('.e-tags').value.split(',')
                    .map(function(s){return s.trim();}).filter(Boolean)
          }
        };
        if(!patch.name){ st.textContent='Name cannot be empty.'; return; }
        st.textContent='Saving\u2026';
        try{
          for(var i=0;i<x.versions.length;i++){
            var updated=await patchRow(x.versions[i].id, patch);
            var idx=rows.findIndex(function(r){return r.id===updated.id;});
            if(idx>-1) rows[idx]=updated;
          }
          close(); paint(); toast('Details updated.');
        }catch(e){ st.textContent=e.message; }
      });
    }

    /* Publish a new version of an existing item */
    function openNewVersion(x){
      if(!x) return;
      var suggested=bumpPatch(x.latest.version);
      var el=document.createElement('div');
      el.className='pub-modal open';
      el.innerHTML=
        '<div class="pub-modal-box">'+
          '<button class="pub-modal-x">&times;</button>'+
          '<h3>New version</h3>'+
          '<p class="pub-modal-sub"><code>'+esc(x.slug)+'</code> &middot; current latest is '+
            esc(x.latest.version)+'</p>'+
          '<div class="pub-drop"><input type="file" hidden accept="'+esc(KIND_ACCEPT[x.kind]||'')+'" />'+
            '<span>Drop the new file or click to browse</span></div>'+
          '<label>Version<input class="v-num" value="'+esc(suggested)+'" /></label>'+
          '<label>What changed<textarea class="v-notes" rows="3" placeholder="Optional changelog for this version."></textarea></label>'+
          '<div class="pub-modal-foot">'+
            '<span class="pub-status"></span>'+
            '<div class="pub-modal-btns">'+
              '<button class="btn btn-secondary v-cancel">Cancel</button>'+
              '<button class="btn btn-primary v-save">Publish version</button>'+
            '</div>'+
          '</div>'+
        '</div>';
      document.body.appendChild(el);
      function close(){el.remove();}
      el.querySelector('.pub-modal-x').addEventListener('click',close);
      el.querySelector('.v-cancel').addEventListener('click',close);
      el.addEventListener('click',function(e){if(e.target===el)close();});

      var drop=el.querySelector('.pub-drop'), input=el.querySelector('input[type=file]');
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
        var st=el.querySelector('.pub-status');
        var f=input.files[0];
        var ver=el.querySelector('.v-num').value.trim();
        if(!f){ st.textContent='Pick a file.'; return; }
        if(!ver){ st.textContent='Version is required.'; return; }
        if(x.versions.some(function(v){return v.version===ver;})){
          st.textContent='Version '+ver+' already exists.'; return;
        }
        st.textContent='Uploading\u2026';
        try{
          var up=await uploadFile(f,x.kind,x.slug,ver);
          var l=x.latest, m=l.metadata||{};
          var notes=el.querySelector('.v-notes').value.trim();
          var row=await insertRow({
            kind:x.kind, slug:x.slug, version:ver,
            name:l.name, description:l.description||'',
            author_id:user.id, author_name:user.name,
            storage_path:up.path, file_size:up.size, sha256:up.sha256,
            min_app_ver:l.min_app_ver||null,
            metadata:Object.assign({},m,notes?{changelog:notes}:{})
          });
          rows.unshift(row);
          close(); paint(); toast('Version '+ver+' published.');
        }catch(e){ st.textContent=e.message; }
      });
    }

    /* ── Filters ───────────────────────────────────────────── */
    if(searchEl) searchEl.addEventListener('input',function(){
      query=searchEl.value.toLowerCase().trim(); paint();
    });
    if(filterEl) filterEl.addEventListener('click',function(e){
      var b=e.target.closest('[data-kindf]'); if(!b) return;
      filterKind=b.dataset.kindf;
      filterEl.querySelectorAll('[data-kindf]').forEach(function(x){x.classList.toggle('on',x===b);});
      paint();
    });

    /* ── Boot ──────────────────────────────────────────────── */
    async function load(){
      user=me();
      if(!user){
        loading.hidden=true; content.hidden=true; gate.hidden=false;
        return;
      }
      gate.hidden=true; loading.hidden=false; content.hidden=true;
      try{
        rows=await fetchMine(user.id);
        loading.hidden=true; content.hidden=false;
        paint();
      }catch(e){
        loading.hidden=true; content.hidden=false;
        listEl.innerHTML='<div class="pub-empty pub-err">'+esc(e.message)+'</div>';
      }
    }

    var signInBtn=root.querySelector('.pub-signin');
    if(signInBtn) signInBtn.addEventListener('click',function(){
      if(window.Clerk) window.Clerk.openSignIn({afterSignInUrl:location.href});
    });

    // Clerk may load after us
    if(window.Clerk && window.Clerk.loaded) load();
    else {
      var tries=0;
      var poll=setInterval(function(){
        tries++;
        if(window.Clerk && window.Clerk.loaded){ clearInterval(poll); load(); }
        else if(tries>40){ clearInterval(poll); load(); }
      },250);
    }
  }

  document.addEventListener('DOMContentLoaded',function(){
    document.querySelectorAll('.pub-root').forEach(mount);
  });
})();
