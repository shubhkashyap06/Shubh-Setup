/* Keeps this device in step with your other ones, through the planner's functions in Supabase (supabase/migrations).
   Each change is a record with a time (records.js), and for each record the newest change wins. It only talks to the server
   while the planner is on the screen, and never before you sign in. Runs in the browser and in Node. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory(require('./records.js'));
  else (root.WP = root.WP || {}).syncer = factory(root.WP.records);
})(typeof self !== 'undefined' ? self : this, function (R) {
  'use strict';
  var MANY = 400, BIG = 2e6;
  function depth(p) { return p.split('/').length; }
  /* o.state(): what is remembered: { seq, fresh, dirty: { record: time }, t, seen, skew, last, clean, cal }, or null when sync is off. o.save(state)
     o.plan(): the plan. o.take(fn, clean): fn may change the plan; it is saved and shown. clean: it starts empty.
     o.call(since, put): asks the server, or fails with a word: offline, signin, server. o.clock, o.show(word, error), o.sent(names) */
  function create(o) {
    var base = null, busy = null, again = false, clock = o.clock || Date.now;
    function show(w, e) { api.word = w; api.error = e || null; if (o.show) o.show(w, e); }
    /* always later than anything seen so far: what was changed after reading a record wins over it, whatever the clocks say */
    function now(st) { return st.t = Math.max(clock() + (st.skew || 0), (st.t || 0) + 1, (st.seen || 0) + 1); }
    /* called after every save of the plan: notes which records changed here */
    function noted(plan) {
      var st = o.state(), was = base, n; if (!st) { base = null; return 0; }
      base = R.texts(R.cut(plan)); if (!was) return 0;
      n = R.changed(was, base); if (!n.length) return 0;
      var t = now(st); n.forEach(function (k) { st.dirty[k] = t; }); o.save(st); return n.length;
    }
    /* the plan was changed from outside, and whoever did that has noted it */
    function reread(plan) { base = o.state() ? R.texts(R.cut(plan)) : null; }
    async function ask(since, put) {
      var sent = clock(), r = await o.call(since, put);
      if (!r || r.error || !Array.isArray(r.get)) throw Object.assign(new Error((r && r.error) || 'server'), { word: (r && r.error) || 'server', now: r && r.now });
      r.skew = Math.round(r.now - (sent + clock()) / 2); return r;
    }
    /* this device's clock was wrong: what it noted so far moves with it */
    function fixClock(st, skew) { var by = skew - (st.skew || 0); if (Math.abs(by) < 2000) return; Object.keys(st.dirty).forEach(function (p) { if (st.dirty[p] > 1) st.dirty[p] = Math.max(st.dirty[p] + by, (st.seen || 0) + 1); }); st.t = 0; st.skew = skew; }
    async function round() {
      var st = o.state(), sent = [], put = [], got = [], size = 0, r, first = true, s2, n = 0; if (!st) return 'off';
      if (st.fresh) {
        var all = R.cut(o.plan()), names = Object.keys(st.dirty).sort(function (a, b) { return depth(a) - depth(b) || (a < b ? -1 : 1); }); /* a thing before what is inside it */
        for (var j = 0; j < names.length && put.length < MANY && size < BIG; j++) { var p = names[j], rec = all[p], l = !rec ? [p, st.dirty[p]] : rec.i == null ? [p, st.dirty[p], rec.v] : [p, st.dirty[p], rec.v, rec.i]; size += JSON.stringify(l).length; put.push(l); sent.push([p, st.dirty[p]]); }
        n = names.length - put.length;
      }
      var since = st.seq, who = st.user;
      do {
        try { r = await ask(since, first ? put : []); }
        catch (e) { if (e.word === 'clock' && first && !st.clocked) { s2 = o.state(); if (s2 && s2.user === who) { fixClock(s2, Math.round(e.now - clock())); s2.clocked = 1; o.save(s2); return 'again'; } } throw e; }
        r.get.forEach(function (g) { got.push({ path: String(g[0]), t: +g[1], v: g.length > 2 ? g[2] : undefined, i: g[3] }); });
        since = r.seq; first = false;
      } while (r.more);
      got.sort(function (a, b) { return depth(a.path) - depth(b.path) || (a.i || 0) - (b.i || 0); });
      /* from here to the end nothing waits, so nothing can come between */
      s2 = o.state(); if (!s2 || s2.user !== who) return 'off';
      if (s2.seq !== st.seq) return 'again';                /* another tab was faster */
      sent.forEach(function (x) { if (s2.dirty[x[0]] === x[1]) delete s2.dirty[x[0]]; s2.seen = Math.max(s2.seen || 0, x[1]); }); got.forEach(function (x) { s2.seen = Math.max(s2.seen || 0, x.t); });
      got = got.filter(function (x) { return !(s2.dirty[x.path] >= x.t); });
      s2.seq = since; if (!s2.fresh) n = 1; s2.fresh = true; delete s2.clocked; s2.last = clock(); s2.cal = r.cal || null; fixClock(s2, r.skew);
      if (got.length || s2.clean) {
        var clean = !!s2.clean; delete s2.clean;
        got.forEach(function (x) { delete s2.dirty[x.path]; }); o.save(s2);
        o.take(function (plan) { got.forEach(function (x) { R.put(plan, x.path, x.v, x.i); }); }, clean);
        reread(o.plan());
      } else o.save(s2);
      if (sent.length && o.sent) o.sent(sent.map(function (x) { return x[0]; }));
      return n > 0 && Object.keys(s2.dirty).length ? 'again' : 'ok';
    }
    async function run() {
      show('busy'); var w, tries = 0;
      try { do { again = false; w = await (o.alone ? o.alone(round) : round()); } while ((w === 'again' || again) && ++tries < 200); show(w === 'off' ? 'off' : 'ok'); }
      catch (e) { show(e.word || 'server', e); }
      return api.word;
    }
    var api = {
      word: o.state() ? 'ok' : 'off', error: null, noted: noted, reread: reread,
      now: function () { if (busy) { again = true; return busy; } return busy = run().finally(function () { busy = null; }); },
      /* is there a plan on the server already? */
      look: async function () { return (await ask(0, [])).seq > 0; },
      /* mine: what is already on this device stays and is added. Without it the synced plan takes its place */
      begin: function (user, mine) {
        var st = { user: user, seq: 0, fresh: false, dirty: {}, t: 0, skew: 0, last: 0 }; if (!mine) st.clean = 1;
        base = R.texts(R.cut(o.plan())); if (mine) Object.keys(base).forEach(function (p) { st.dirty[p] = 1; }); o.save(st); return api.now();
      },
      end: function () { o.save(null); base = null; show('off'); }
    };
    if (o.state()) base = R.texts(R.cut(o.plan()));
    return api;
  }
  return { create: create };
});
