/* The sentence box can change things too: "move gym to 7", "push lunch with Sam to friday 1pm", "gym done",
   "cancel dentist", "rename call Mike to call Mike and Ana". This file only works out what was meant and which
   thing it is about. It returns null when nothing in the plan matches, and then the words are added as usual. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory(require('./dates.js'), require('./mend.js'), require('./parse.js'));
  else (root.WP = root.WP || {}).change = factory(root.WP.dates, root.WP.mend, root.WP.parse);
})(typeof self !== 'undefined' ? self : this, function (D, M, P) {
  'use strict';
  var FILL = /^(?:my|the|a|an|and|with|that|this|our|appointment|appt|task|item|event|thing|one)$/i;
  var N = '(\\d+(?:\\.\\d+)?|an?|one|two|three|four|five|six|half an?)';
  var NUM = { a: 1, an: 1, one: 1, two: 2, three: 3, four: 4, five: 5, six: 6 };

  function words(t) { return String(t || '').toLowerCase().replace(/\bw\//g, 'with ').replace(/&/g, ' and ').split(/[^0-9a-z\u00c0-\uffff]+/).filter(Boolean); }
  /* how well a title fits what was typed: 100 the same words, 80 starts with them, 60 has them side by side, 20 up when each word is in there */
  function fit(title, q) {
    var t = words(title), k = words(q).filter(function (w, i, all) { return all.length === 1 || !FILL.test(w); }), i, j, best, sum = 0;
    if (!k.length || !t.length) return 0;
    var a = t.join(' '), b = k.join(' ');
    if (a === b || t.filter(function (w) { return !FILL.test(w); }).join(' ') === b) return 100;
    if ((a + ' ').indexOf(b + ' ') === 0) return 80;
    if ((' ' + a + ' ').indexOf(' ' + b + ' ') >= 0) return 60;
    for (i = 0; i < k.length; i++) {
      best = 0;
      for (j = 0; j < t.length; j++) {
        if (t[j] === k[i]) best = 3;
        else if (k[i].length >= 3 && t[j].indexOf(k[i]) === 0) best = Math.max(best, 2);
        else if (k[i].length >= 4 && M.slip(t[j], k[i]) <= (k[i].length >= 8 ? 2 : 1)) best = Math.max(best, 1);
      }
      if (!best) return 0;
      sum += best;
    }
    return 20 + sum * 5 / k.length;
  }

  /* things in the plan that could be meant, best first. kind: done, move, cancel, rename */
  function find(q, kind, ctx, was) {
    var t = ctx.today, out = [], seen = {}, said = null, plain = q.trim().replace(/^["']|["']$/g, '');
    function add(it, date, sc, habit) { var k = it.id + '|' + (date || ''); if (seen[k]) return; seen[k] = 1; out.push({ id: it.id, title: habit ? it.name : it.title, date: date || null, time: habit ? null : D.timeOn(it, date), dur: habit ? null : it.dur || null, repeat: !!it.repeat, habit: !!habit, sc: sc, done: false }); }
    function look(text, when) {
      ctx.items.forEach(function (it) {
        var sc = fit(it.title, text), d;
        if (!sc) return;
        if (it.repeat) {
          d = when && when.said.date ? (D.occursOn(it, when.date) ? when.date : null) : D.nextOccurrence(it, t, 400);
          if (was && D.occursOn(it, t) && it.doneOn && it.doneOn[t]) { add(it, t, sc); return; }
          if (was || !d || (kind === 'done' && (d > t || (it.doneOn && it.doneOn[d])))) return;
          if (kind !== 'done' && !when && it.doneOn && it.doneOn[d]) d = D.nextOccurrence(it, D.addDays(d, 1), 400) || d;
        } else {
          if (was ? !it.done || (it.date !== t && it.doneAt !== t) : it.done && kind !== 'rename') return;
          if (it.cal && it.date && (it.end || it.date) < t) return;
          d = it.date;
          if (when && when.said.date && !(d && D.occursOn(it, when.date)) && !(when.date == null && d == null)) return;
        }
        if (when && when.said.time && (it.time == null || (it.time !== when.time && !(when.assumed && (it.time + 720) % 1440 === when.time)))) return;
        add(it, d, sc);
      });
      if (kind === 'done') (ctx.habits || []).forEach(function (hb) { var sc = fit(hb.name, text), d = when && when.said.date && when.date <= t ? when.date : t; if (sc && !hb.log[d] === !was) add(hb, d, sc, true); });
    }
    look(plain, null);
    if (!out.some(function (x) { return x.sc >= 60; })) {
      /* "friday's gym", "the 3pm meeting", "gym tomorrow": the day or time says which one */
      said = P.parse(plain.replace(/\b((?:sun|mon|tues|wednes|thurs|fri|satur)day|today|tomorrow|tonight)'s\b/i, '$1'), { now: ctx.now })[0];
      if (said && said.kind === 'item' && !said.repeat && (said.said.date || said.said.time)) look(said.title, said);
    }
    if (!out.length) return [];
    var top = Math.max.apply(null, out.map(function (x) { return x.sc; }));
    out = out.filter(function (x) { return top === 100 ? x.sc === 100 : top >= 60 ? x.sc >= 60 : x.sc > top - 6; });
    if (kind === 'done') {
      /* finished things are today's, earlier ones or ones with no day. Later days only when there is nothing else. */
      var near = out.filter(function (x) { return !x.date || x.date <= t; });
      if (near.length) out = near;
    }
    out.sort(function (a, b) { return b.sc - a.sc || (a.date || '9') .localeCompare(b.date || '9') || (a.time == null ? 2000 : a.time) - (b.time == null ? 2000 : b.time); });
    return out.slice(0, 6);
  }

  /* where something goes: { date, time } with only the parts that were said, or { by: days } or { mins } */
  function dest(text, ctx) {
    var t = text.trim().replace(/[.!]+$/, ''), w;
    if (/^(?:later|some ?day|the later list|no (?:day|date))$/i.test(t)) return { date: null, saidDate: true };
    w = P.when(t, { now: ctx.now });
    if (!w) return null;
    return { date: w.date, saidDate: w.said.date, time: w.time, saidTime: w.said.time, assumed: !!w.assumed, dur: w.dur || null, part: w.part, guess: w.guess || null, settled: !!w.settled, night: w.night || null };
  }
  /* the new day and time for one thing. An hour with no am or pm takes the half of the day the thing was in. */
  function aim(x, d, ctx) {
    var o = { date: x.date, time: x.time, dur: x.dur }, tm, base, total;
    if (d.mins != null) {
      if (x.time == null) return null;
      base = x.date || ctx.today; total = x.time + d.mins;
      o.date = D.addDays(base, Math.floor(total / 1440)); o.time = ((total % 1440) + 1440) % 1440;
      return o;
    }
    if (d.days != null) { o.date = D.addDays(x.date || ctx.today, d.days); return o; }
    if (d.saidDate) o.date = d.date;
    /* "to midnight" is the end of the night of the day it is on */
    if (d.night) { o.night = d.saidDate ? d.night : x.date && x.date >= ctx.today ? x.date : ctx.today; o.date = D.addDays(o.night, 1); o.time = 0; if (d.dur) o.dur = d.dur; return o; }
    if (d.saidDate && d.date == null) { o.time = x.time; return o; }
    if (d.saidTime) {
      tm = d.time;
      if (d.assumed) {
        var am = tm % 720, pm = am + 720;
        if (x.time != null) tm = Math.abs(am - x.time) <= Math.abs(pm - x.time) ? am : pm;
        if (am < 300 && x.time == null) tm = pm;
        if ((o.date || ctx.today) === ctx.today && tm < ctx.nowMin && pm >= ctx.nowMin) tm = pm;
        o.assumed = true; o.settled = d.settled || x.time != null; o.alt = (tm + 720) % 1440;
      }
      o.time = tm; if (d.dur) o.dur = d.dur;
      if (!o.date) o.date = ctx.today;
      if (!d.saidDate && o.date < ctx.today) o.date = tm >= ctx.nowMin ? ctx.today : D.addDays(ctx.today, 1);
    } else if (d.part && !d.saidDate) return null;
    return o;
  }

  function shift(text) {
    /* "by 30 min", "an hour later", "2 days", "back a week" */
    var m = new RegExp('^(.+?)\\s+(?:(?:out|back|up|forward|ahead|earlier|later)\\s+)?(?:by\\s+)?' + N + '\\s*(minutes?|mins?|min|hours?|hrs?|hr|days?|weeks?)(?:\\s+(later|earlier|back|forward|ahead|out))?$', 'i').exec(text), n, u;
    if (!m) return null;
    n = /^half/i.test(m[2]) ? 0.5 : NUM[m[2].toLowerCase()] || parseFloat(m[2]); u = m[3].charAt(0).toLowerCase();
    var sign = /earlier/i.test(text) || /^\s*(?:bring|move)\b.*\b(?:up|forward)\b/i.test(text) ? -1 : 1;
    return { q: m[1].replace(/\s+(?:out|back|up|forward|ahead|by)$/i, ''), d: u === 'm' ? { mins: Math.round(n) * sign } : u === 'h' ? { mins: Math.round(n * 60) * sign } : { days: Math.round(n) * (u === 'w' ? 7 : 1) * sign } };
  }
  function strip(t) { return t.trim().replace(/^(?:(?:please|can you|could you|i need to|i have to|need to|and|also|then)\s+)+/i, ''); }

  /* "mov gym to 7", "cancle dentist": the first word with a slip in it. Real words stay what they are. */
  var DO = 'move push shift reschedule postpone delay change switch bump cancel delete remove rename'.split(' '), REAL = /^(?:more|love|dove|cove|moved?|moves|mode|mole|mow|pus|rush|bush|posh|shirt|swift|relay|decay|chance|charge|swatch|stitch|dump|jump|pump|lump|hump|burp|bum|bumpy|remote|removed|canal|deleted|delayed|changes|changed|pushed|shifts)$/;
  function verb(t) {
    var m = /^([a-z]{3,})\s+(.+)$/i.exec(t), w = m && m[1].toLowerCase(), hit = null; if (!m || REAL.test(w) || DO.indexOf(w) >= 0) return t;
    DO.forEach(function (v) { if (v.charAt(0) === w.charAt(0) && M.slip(v, w) <= (v.length > 7 ? 2 : 1)) hit = v; });
    return hit ? hit + ' ' + m[2] : t;
  }
  /* the day or time at the end of the words, and the thing in front of it */
  function tailEnd(words, ctx, strict, out) {
    var w = words.split(/\s+/), i, d, list;
    for (i = 1; i < w.length; i++) {
      d = dest(w.slice(i).join(' '), ctx); if (!d) continue;
      list = find(w.slice(0, i).join(' '), 'move', ctx).filter(function (x) { return !strict || x.sc >= 60; });
      if (list.length) return out('move', list, { dest: d, guess: d.guess });
    }
    return null;
  }

  function read(piece, ctx, before) {
    var t = verb(strip(piece)), m, i, q, d, list, best, last = before && before[before.length - 1];
    function out(verb, q, extra) { var o = { kind: 'change', verb: verb, text: piece, choices: q, scope: 'one' }; if (extra) Object.keys(extra).forEach(function (k) { o[k] = extra[k]; }); return o; }
    if ((m = /^rename\s+(.+)$/i.exec(t))) {
      var re = /\s+(?:to|as|into)\s+/gi, x; best = null;
      while ((x = re.exec(m[1]))) {
        q = m[1].slice(0, x.index); list = find(q, 'rename', ctx);
        if (list.length && (!best || list[0].sc > best.list[0].sc)) best = { list: list, name: m[1].slice(x.index + x[0].length).trim() };
      }
      if (!best || !best.name) return null;
      return out('rename', best.list, { name: best.name.replace(/^["']|["']$/g, '').slice(0, 500) });
    }
    if ((m = /^(?:move|push|shift|reschedule|postpone|delay|bring|change|switch|slide|bump)\s+(.+)$/i.exec(t)) || (last && last.kind === 'change' && last.verb === 'move' && (m = /^(.+\s+to\s+.+)$/i.exec(t)))) {
      var rest = m[1].replace(/[.!]+$/, ''), cuts = [], r2 = /\s+(?:to|until|till|for|on|onto|at|into)\s+/gi, c;
      while ((c = r2.exec(rest))) { cuts.push([c.index, /at|on|for/i.test(c[0].trim()) && !/to|until|till|into|onto/i.test(c[0].trim()) ? c[0].trim() + ' ' : '', c.index + c[0].length]); r2.lastIndex = c.index + 1; }
      for (i = 0; i < cuts.length; i++) {
        q = rest.slice(0, cuts[i][0]); d = dest(rest.slice(cuts[i][2]), ctx);
        if (!d) continue;
        list = find(q.replace(/\s+(?:back|out|up|forward|over)$/i, ''), 'move', ctx);
        if (list.length) return out('move', list, { dest: d, guess: d.guess });
      }
      if ((c = shift(rest))) { list = find(c.q, 'move', ctx).filter(function (x) { return c.d.mins == null || x.time != null; }); if (list.length) return out('move', list, { dest: c.d }); }
      /* "push gym tomorrow": no "to", so the day at the end is where it goes */
      return tailEnd(rest, ctx, false, out);
    }
    /* "call mom at 9 instead", "gym 7 instead of 6", "gym is now at 7" */
    if ((m = /^(?:(?:actually|no|ok|make|do|let'?s do)[\s,]+)*(.+?)[\s,]+instead(?:\s+of\s+.+)?[.!]*$/i.exec(t))) return tailEnd(m[1], ctx, true, out);
    if ((m = /^(.+?)\s+(?:is|was|got|has been)?\s*(?:now|moved)\s+((?:to|at|on)\s+.+?)[.!]*$/i.exec(t))) { d = dest(m[2].replace(/^to\s+/i, ''), ctx); list = d ? find(m[1], 'move', ctx).filter(function (x) { return x.sc >= 60; }) : []; return list.length ? out('move', list, { dest: d, guess: d.guess }) : null; }
    if ((m = /^(?:cancel|delete|remove|scrap|skip)\s+(.+)$/i.exec(t))) {
      list = find(m[1].replace(/[.!]+$/, ''), 'cancel', ctx);
      return list.length ? out('cancel', list) : null;
    }
    if ((m = /^(?:mark|tick(?:\s+off)?|check(?:\s+off)?|cross\s+off)\s+(.+?)\s+(?:as\s+|is\s+)?(?:done|complete|completed|finished|off)[.!]*$/i.exec(t)) || (m = /^(?:tick\s+off|check\s+off|cross\s+off|mark\s+off|finished|completed|done\s+with|did|done)\s+(.+?)[.!]*$/i.exec(t)) || (m = /^(.+?)\s+(?:is\s+|are\s+|was\s+)?(?:all\s+)?(?:done|finished|completed)[.!]*$/i.exec(t))) {
      list = find(m[1], 'done', ctx);
      if (list.length) return out('done', list);
      /* ticked today already: say so, and do not put it in the plan a second time */
      list = find(m[1], 'done', ctx, true).filter(function (x) { return x.sc >= 60; });
      return list.length ? out('done', list.slice(0, 1), { already: true }) : null;
    }
    return null;
  }

  /* The whole sentence. opts: { now, defaultDate, items, habits } */
  function understand(text, opts) {
    var now = opts.now || new Date(), ctx = { now: now, today: D.fromDate(now), nowMin: now.getHours() * 60 + now.getMinutes(), items: opts.items || [], habits: opts.habits || [] };
    /* a new name is taken exactly as typed, commas and all */
    if (/^\s*(?:please\s+)?rename\b/i.test(text) && !/[;\n]/.test(text)) { var one = read(text, ctx, null); if (one) return [one]; }
    return P.parse(text, { now: now, defaultDate: opts.defaultDate, each: function (piece, before) { return (opts.first && opts.first(piece)) || read(piece, ctx, before); } });
  }
  return { understand: understand, find: find, fit: fit, aim: aim, dest: dest };
});
