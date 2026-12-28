/* The plan, cut into small records, so that two devices can change it at the same time.
   "items/m1x", "habits/k2f/log/2027-01-05" and "water/2027-01-05/k3p" are records: a name and a value. For each record the
   newest change wins, so ticking a habit on the phone and moving a plan on the laptop both stay, also when one was offline.
   The laptop app (src/sync.cpp) and the phone app (Records.java) cut the plan the same way. Runs in the browser and in Node. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else (root.WP = root.WP || {}).records = factory();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';
  var ONE = 1, WORDS = 2;                                   /* one value; a list of words, such as skipped days */
  function parts(p) { return { parts: p }; }                /* fixed names */
  function each(of) { return { each: of }; }                /* any names: days, exercises */
  function list(p) { return { list: p || {} }; }            /* things with an id. p: what is kept apart inside each */
  var SHAPE = parts({
    profile: each(ONE),
    items: list({ doneOn: each(ONE), skip: WORDS, checks: list({ on: each(ONE) }) }),
    water: each(list()),
    habits: list({ log: each(ONE) }),
    goals: list({ steps: list(), marks: each(ONE) }),
    focus: parts({ sessions: list(), active: ONE }),
    journal: each(parts({ text: ONE, mood: ONE })),
    workout: parts({ exercises: list(), plans: list(), week: each(ONE), dates: each(ONE), rests: each(ONE), sessions: list({ sets: list() }), timer: ONE })
  });
  var HERE = { 'profile/reminders': 1, 'profile/sound': 1, 'profile/weekView': 1 };  /* these belong to a device, not to the person */

  function isObj(x) { return !!x && typeof x === 'object' && !Array.isArray(x); }
  function empty(x) { return x == null || x === '' || x === false || (Array.isArray(x) ? !x.length : isObj(x) && !Object.keys(x).length); }
  function esc(s) { return String(s).replace(/%/g, '%25').replace(/\//g, '%2F'); }
  function raw(s) { return s.replace(/%2F/g, '/').replace(/%25/g, '%'); }
  /* the same thing always gives the same text, whatever order it was typed in */
  function text(x) {
    if (Array.isArray(x)) return '[' + x.map(text).join(',') + ']';
    if (isObj(x)) return '{' + Object.keys(x).filter(function (k) { return !empty(x[k]); }).sort().map(function (k) { return JSON.stringify(k) + ':' + text(x[k]); }).join(',') + '}';
    return x === undefined ? 'null' : JSON.stringify(x);
  }
  function own(x, p) { var o = {}; Object.keys(x).forEach(function (k) { if (k !== 'id' && !p[k] && !empty(x[k])) o[k] = x[k]; }); return o; }

  /* every record of a plan: name -> { v: value, i: its place in its list } */
  function cut(plan) {
    var out = {};
    function walk(at, x, path) {
      if (at.parts) Object.keys(at.parts).forEach(function (k) { var a = at.parts[k], y = isObj(x) ? x[k] : null, p = path + k; if (a === ONE) { if (!empty(y)) out[p] = { v: y }; } else walk(a, y, p + '/'); });
      else if (at.each) { if (isObj(x)) Object.keys(x).forEach(function (k) { var p = path + esc(k); if (at.each === ONE) { if (!HERE[p] && x[k] !== undefined) out[p] = { v: x[k] }; } else walk(at.each, x[k], p + '/'); }); }
      else if (at === WORDS) { if (Array.isArray(x)) x.forEach(function (w) { out[path + esc(w)] = { v: 1 }; }); }
      else if (Array.isArray(x)) x.forEach(function (y, i) { if (!isObj(y) || !y.id) return; var p = path + esc(y.id); if (out[p]) return; out[p] = { v: own(y, at.list), i: i }; Object.keys(at.list).forEach(function (k) { walk(at.list[k], y[k], p + '/' + k + '/'); }); });
    }
    walk(SHAPE, plan, ''); return out;
  }
  function texts(records) { var o = {}; Object.keys(records).forEach(function (k) { o[k] = text(records[k].v); }); return o; }
  /* the names of the records that are not the same in two results of texts() */
  function changed(was, now) {
    var l = []; Object.keys(now).forEach(function (k) { if (was[k] !== now[k]) l.push(k); }); Object.keys(was).forEach(function (k) { if (!(k in now)) l.push(k); }); return l;
  }

  /* writes one record into a plan. v undefined takes it out. False when it has no place there: what it belongs to is gone, or a newer version made it */
  function put(plan, path, v, i) {
    var seg = path.split('/').map(raw), at = SHAPE, o = plan, gone = v === undefined, n, k, last, x, up = [];
    if (HERE[path]) return false;
    for (n = 0; n < seg.length; n++) {
      k = seg[n]; last = n === seg.length - 1;
      if (at === WORDS) { if (!last) return false; x = o.indexOf(k); if (gone) { if (x >= 0) o.splice(x, 1); } else if (x < 0) o.push(k); return true; }
      if (at.list) {
        x = o.filter(function (y) { return isObj(y) && String(y.id) === k; })[0];
        if (last) {
          if (gone) { if (x) o.splice(o.indexOf(x), 1); prune(up); return !!x; }
          if (!isObj(v)) return false;
          if (!x) { x = { id: k }; o.splice(i >= 0 && i < o.length ? i : o.length, 0, x); }
          Object.keys(x).forEach(function (f) { if (f !== 'id' && !at.list[f]) delete x[f]; });
          Object.keys(v).forEach(function (f) { if (f !== 'id' && !at.list[f]) x[f] = v[f]; }); return true;
        }
        if (!x) return false;
        o = x; at = parts(at.list); continue;
      }
      at = at.parts ? Object.prototype.hasOwnProperty.call(at.parts, k) && at.parts[k] : at.each;
      if (!at || k === '__proto__') return false;
      if (at === ONE) { if (!last) return false; if (gone) { delete o[k]; prune(up); } else o[k] = v; return true; }
      if (last) return false;
      if (o[k] == null || typeof o[k] !== 'object') { if (gone) return false; o[k] = at.list || at === WORDS ? [] : {}; }
      up.push([o, k]); o = o[k];
    }
    return false;
  }
  /* a day with nothing left on it goes too */
  function prune(up) { while (up.length) { var u = up.pop(), x = u[0][u[1]]; if (/^\d{4}-\d\d-\d\d$/.test(u[1]) && empty(Array.isArray(x) ? x : Object.keys(x).filter(function (k) { return !empty(x[k]); }))) delete u[0][u[1]]; else return; } }

  return { cut: cut, texts: texts, changed: changed, put: put, text: text };
});
