/* Signing in with Google, through Supabase. The planner itself never sees a password: Google asks for it on its own page and
   sends you back with a code, which only the device that asked can use (PKCE). No library, the few requests are below.
   config.json says which Supabase project it is. Both values in it are meant to be public. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory(globalThis);
  else (root.WP = root.WP || {}).account = factory(root);
})(typeof self !== 'undefined' ? self : this, function (root) {
  'use strict';
  var SCOPES = 'https://www.googleapis.com/auth/calendar.events https://www.googleapis.com/auth/calendar.app.created';
  function b64(u) { var s = '', i; u = new Uint8Array(u); for (i = 0; i < u.length; i++) s += String.fromCharCode(u[i]); return btoa(s).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, ''); }
  function fail(word, more) { return Object.assign(new Error(more || word), { word: word }); }
  function good(c) { return c && /^https?:\/\/[^\s/]+$/.test(String(c.url || '').replace(/\/+$/, '')) && c.key ? { url: c.url.replace(/\/+$/, ''), key: String(c.key), provider: c.provider || 'google' } : null; }

  /* o.config: { url, key }. o.read(name), o.write(name, value): where it is kept. o.go(address): opens Google's page. o.alone(fn): one tab at a time */
  function create(o) {
    var C = o.config, clock = o.clock || Date.now, web = o.fetch || function (u, x) { return root.fetch(u, x); }, running = null;
    function me() { return o.read('account'); }
    async function send(path, body, token, method) {
      var r, j; try { r = await web(C.url + path, { method: method || 'POST', headers: Object.assign({ apikey: C.key, 'content-type': 'application/json' }, token ? { authorization: 'Bearer ' + token } : {}), body: JSON.stringify(body || {}), cache: 'no-store' }); } catch (e) { throw fail('offline'); }
      j = await r.json().catch(function () { return null; }); return { ok: r.ok, status: r.status, j: j };
    }
    function keep(s) { var u = s.user || {}, was = me() || {}, a = { user: u.id || was.user, email: u.email || was.email || '', at: s.access_token, rt: s.refresh_token, exp: clock() + (s.expires_in || 3600) * 1000 }; o.write('account', a); return a; }
    /* a key that is good for at least another minute. fresh: the server did not like the last one */
    function token(fresh) {
      var a = me(); if (!a) return Promise.reject(fail('signin')); if (!fresh && a.exp - clock() > 60000) return Promise.resolve(a.at);
      if (running) return running;
      function renew() {
        var b = me(); if (!b) throw fail('signin'); if (b.rt !== a.rt && b.exp - clock() > 60000) return b.at;   /* another tab was faster */
        return send('/auth/v1/token?grant_type=refresh_token', { refresh_token: b.rt }).then(function (r) { if (r.ok && r.j) return keep(r.j).at; if (r.status >= 400 && r.status < 500 && r.status !== 429) { o.write('account', null); throw fail('signin'); } throw fail('server'); });
      }
      return running = Promise.resolve(o.alone ? o.alone(renew) : renew()).finally(function () { running = null; });
    }
    async function withKey(path, body) { var r = await send(path, body, await token()); if (r.status === 401) r = await send(path, body, await token(true)); if (r.status === 401 || r.status === 403) throw fail('signin'); return r; }
    return {
      config: C, me: me, token: token,
      /* calendar: also ask for the calendar, so that it can be connected */
      signIn: async function (back, calendar) {
        var proof = b64(root.crypto.getRandomValues(new Uint8Array(32))), a = me(), q = { provider: C.provider, redirect_to: back, code_challenge: b64(await root.crypto.subtle.digest('SHA-256', new TextEncoder().encode(proof))), code_challenge_method: 's256' };
        if (calendar) { q.scopes = SCOPES; q.access_type = 'offline'; q.prompt = 'consent'; q.include_granted_scopes = 'true'; if (a && a.email) q.login_hint = a.email; } else q.prompt = 'select_account';
        o.write('signin', { proof: proof, calendar: !!calendar, at: clock() }); o.go(C.url + '/auth/v1/authorize?' + new URLSearchParams(q));
      },
      /* back from Google. Answers null, { signedIn } or { calendar: Google's lasting key } */
      finish: async function (query) {
        var q = new URLSearchParams(query), w = o.read('signin'), r, had = me(); if (!q.get('code') && !q.get('error')) return null; o.write('signin', null);
        if (q.get('error')) { if (/access_denied/.test(q.get('error') + q.get('error_code'))) return null; throw fail('google', q.get('error_description') || q.get('error')); } if (!w) return null;
        r = await send('/auth/v1/token?grant_type=pkce', { auth_code: q.get('code'), code_verifier: w.proof }); if (!r.ok || !r.j || !r.j.access_token) throw fail('google', r.j && (r.j.msg || r.j.error_description));
        if (w.calendar && had) { if (r.j.user && r.j.user.id !== had.user) send('/auth/v1/logout?scope=local', {}, r.j.access_token).catch(function () { }); else keep(r.j); return { calendar: r.j.provider_refresh_token || '' }; }   /* another Google account may bring the calendar */
        keep(r.j); return { signedIn: true, calendar: w.calendar ? r.j.provider_refresh_token || '' : undefined };
      },
      sync: async function (since, put) { var r = await withKey('/rest/v1/rpc/planner_sync', { since: since, put: put }); if (!r.ok) throw fail(r.status === 404 ? 'nostore' : 'server'); return r.j; },
      calendar: async function (body) { var r = await withKey('/functions/v1/calendar', body); if (r.status === 404) throw fail('setup'); if (!r.j) throw fail('server'); if (r.j.error) throw fail(r.j.error); return r.j; },
      signOut: async function () { var a = me(); o.write('account', null); if (a) await send('/auth/v1/logout?scope=local', {}, a.at).catch(function () { }); },
      /* the synced copy and the account go */
      leave: async function () { var r = await withKey('/rest/v1/rpc/planner_leave', {}); if (!r.ok) throw fail('server'); o.write('account', null); }
    };
  }
  return { create: create, good: good };
});
