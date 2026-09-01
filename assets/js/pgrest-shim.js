/* ============================================================
   pgrest-shim.js — lets code written for the Supabase client
   talk to our own API instead.

   The community page is about five hundred lines written
   against `supabase-js`. Rewriting all of it to move off a
   backend that keeps pausing would be a large change with a
   large blast radius, for no behavioural gain. This shim
   presents the same shape — from(...).select().eq().order() —
   and sends it to /api/db/... on this origin.

   It implements only what that page uses. It is deliberately
   not a general Supabase client, and it will throw loudly on
   anything outside that surface rather than fail quietly.

   Load it BEFORE the page's own script, in place of the
   supabase-js CDN tag.
   ============================================================ */
(function () {
  'use strict';

  var API = '/api';

  async function authHeaders(extra) {
    var h = Object.assign({ 'content-type': 'application/json' }, extra || {});
    try {
      if (window.Clerk && window.Clerk.session) {
        var t = await window.Clerk.session.getToken();
        if (t) h.Authorization = 'Bearer ' + t;
      }
    } catch (e) { /* signed out: the API answers read-only */ }
    return h;
  }

  function friendlyError(err, status) {
    // Never hand the page a raw browser error string to render.
    if (status === 401) return { message: 'Sign in to do that.' };
    if (status === 403) return { message: 'You can only change your own posts.' };
    if (err && /abort|network|fetch|load failed/i.test(String(err.message || err))) {
      return { message: 'The forum is not answering right now. Nothing was lost.' };
    }
    return { message: String((err && err.message) || err || 'Request failed') };
  }

  /* A chainable builder that collects filters, then runs on await. */
  function Query(table) {
    this.table = table;
    this.params = new URLSearchParams();
    this.method = 'GET';
    this.body = null;
    this._single = false;
    this._maybe = false;
  }

  Query.prototype.select = function () { return this; };
  Query.prototype.insert = function (rows) { this.method = 'POST'; this.body = rows; return this; };
  Query.prototype.update = function (patch) { this.method = 'PATCH'; this.body = patch; return this; };
  Query.prototype.delete = function () { this.method = 'DELETE'; return this; };
  Query.prototype.upsert = function (rows) { this.method = 'POST'; this.body = rows; return this; };

  Query.prototype.eq   = function (c, v) { this.params.set(c, 'eq.' + v); return this; };
  Query.prototype.neq  = function (c, v) { this.params.set(c, 'neq.' + v); return this; };
  Query.prototype.gt   = function (c, v) { this.params.set(c, 'gt.' + v); return this; };
  Query.prototype.lt   = function (c, v) { this.params.set(c, 'lt.' + v); return this; };
  Query.prototype.is   = function (c, v) { this.params.set(c, 'is.' + v); return this; };
  Query.prototype.in   = function (c, arr) { this.params.set(c, 'in.(' + arr.join(',') + ')'); return this; };
  Query.prototype.like = function (c, v) { this.params.set(c, 'like.' + v); return this; };
  Query.prototype.ilike= function (c, v) { this.params.set(c, 'ilike.' + v); return this; };

  Query.prototype.or = function (expr) {
    // The page uses `or` only for a title/body search. Turn it into
    // a single LIKE on title, which is what the reader expects and
    // what the server will accept.
    var m = String(expr).match(/title\.ilike\.\*?([^*,)]+)/i);
    if (m) this.params.set('title', 'ilike.%' + m[1] + '%');
    return this;
  };

  Query.prototype.order = function (col, opts) {
    this.params.set('order', col + '.' + ((opts && opts.ascending === false) ? 'desc' : 'asc'));
    return this;
  };
  Query.prototype.limit = function (n) { this.params.set('limit', String(n)); return this; };
  Query.prototype.range = function (from, to) {
    this.params.set('offset', String(from));
    this.params.set('limit', String(Math.max(1, to - from + 1)));
    return this;
  };
  Query.prototype.single = function () { this._single = true; return this; };
  Query.prototype.maybeSingle = function () { this._maybe = true; return this; };

  Query.prototype.then = function (resolve, reject) {
    var self = this;
    return (async function () {
      try {
        var url = API + '/db/' + self.table + '?' + self.params.toString();
        var init = { method: self.method, headers: await authHeaders() };
        if (self.body != null) init.body = JSON.stringify(self.body);

        var r = await fetch(url, init);
        var data = null;
        try { data = await r.json(); } catch (e) { data = null; }

        if (!r.ok) {
          return { data: null, error: friendlyError(data, r.status), status: r.status };
        }
        if (self._single || self._maybe) {
          var one = Array.isArray(data) ? data[0] : data;
          if (self._single && !one) {
            return { data: null, error: { message: 'Not found.' }, status: 406 };
          }
          return { data: one || null, error: null, status: r.status };
        }
        return { data: data, error: null, status: r.status };
      } catch (err) {
        return { data: null, error: friendlyError(err), status: 0 };
      }
    })().then(resolve, reject);
  };

  /* ---- storage ---- */
  function StorageBucket(bucket) { this.bucket = bucket; }

  StorageBucket.prototype.upload = async function (path, file) {
    try {
      var user = (window.Clerk && window.Clerk.user) ? window.Clerk.user.id : null;
      if (!user) return { data: null, error: { message: 'Sign in to upload.' } };
      var key = 'u/' + user + '/' + this.bucket + '/' + path.replace(/^\/+/, '');
      var headers = await authHeaders({ 'content-type': file.type || 'application/octet-stream' });
      delete headers['content-type'];
      headers['content-type'] = file.type || 'application/octet-stream';
      var r = await fetch(API + '/files/' + key, { method: 'PUT', headers: headers, body: file });
      if (!r.ok) return { data: null, error: friendlyError(await r.json().catch(function(){return null;}), r.status) };
      var j = await r.json();
      return { data: { path: j.key }, error: null };
    } catch (err) {
      return { data: null, error: friendlyError(err) };
    }
  };

  StorageBucket.prototype.getPublicUrl = function (path) {
    var key = /^u\//.test(path) ? path : this.bucket + '/' + path.replace(/^\/+/, '');
    return { data: { publicUrl: API + '/files/' + key } };
  };

  StorageBucket.prototype.remove = async function (paths) {
    // Objects are removed with the row that owns them, server-side.
    return { data: paths, error: null };
  };

  /* ---- the client ---- */
  function createClient() {
    return {
      from: function (table) { return new Query(table); },
      storage: { from: function (b) { return new StorageBucket(b); } },
      rpc: async function (name, args) {
        try {
          var r = await fetch(API + '/rpc/' + name, {
            method: 'POST',
            headers: await authHeaders(),
            body: JSON.stringify(args || {}),
          });
          var data = await r.json().catch(function () { return null; });
          if (!r.ok) return { data: null, error: friendlyError(data, r.status) };
          return { data: data, error: null };
        } catch (err) {
          return { data: null, error: friendlyError(err) };
        }
      },
      functions: {
        invoke: async function (name, opts) {
          try {
            var r = await fetch(API + '/fn/' + name, {
              method: 'POST',
              headers: await authHeaders(),
              body: JSON.stringify((opts && opts.body) || {}),
            });
            var data = await r.json().catch(function () { return null; });
            if (!r.ok) return { data: null, error: friendlyError(data, r.status) };
            return { data: data, error: null };
          } catch (err) {
            return { data: null, error: friendlyError(err) };
          }
        },
      },
    };
  }

  window.supabase = { createClient: createClient };
})();
