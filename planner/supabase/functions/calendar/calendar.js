// Keeps the plan and Google Calendar in step.
//   Google -> planner: the events of the person's main calendar come into the plan as events.
//   Planner -> Google: plans with a time go into a calendar of their own, called "Planner", so they can be hidden with one click.
// A change goes both ways, and the newer one wins. Two things keep it safe: an event of the main calendar is never deleted
// from here (deleting it in the planner only hides it there), and its repeats are never rewritten.
// Everything Google and Supabase is passed in, so the same code runs in Supabase, in Node and in the tests.

export const SCOPES = 'https://www.googleapis.com/auth/calendar.events https://www.googleapis.com/auth/calendar.app.created';
const API = 'https://www.googleapis.com/calendar/v3', TOKENS = 'https://oauth2.googleapis.com/token', DAY = 864e5, BACK = 45, MOST = 200;
const NAMES = ['SU', 'MO', 'TU', 'WE', 'TH', 'FR', 'SA'], FREQ = { day: 'DAILY', week: 'WEEKLY', month: 'MONTHLY', year: 'YEARLY' };

// ---- days are texts like 2027-01-31, times are minutes
const pad = n => String(n).padStart(2, '0'), dayOf = ms => new Date(ms).toISOString().slice(0, 10), ms = d => Date.parse(d + 'T00:00:00Z');
const add = (d, n) => dayOf(ms(d) + n * DAY), between = (a, b) => Math.round((ms(b) - ms(a)) / DAY), dow = d => new Date(ms(d)).getUTCDay(), clock = m => pad(Math.floor(m / 60)) + ':' + pad(m % 60);
const shapes = {}; function shape(zone) { return shapes[zone] ||= new Intl.DateTimeFormat('en-CA', { timeZone: zone, hourCycle: 'h23', year: 'numeric', month: '2-digit', day: '2-digit', hour: '2-digit', minute: '2-digit' }); }
export function zoneOk(z) { try { shape(z); return true; } catch { return false; } }
export function local(t, zone) { const p = {}; for (const x of shape(zone).formatToParts(new Date(t))) p[x.type] = x.value; return { date: `${p.year}-${p.month}-${p.day}`, time: +p.hour * 60 + +p.minute }; }
export function moment(date, time, zone) { // a time that the clocks skip in spring comes out an hour later
  const want = ms(date) + time * 6e4, off = t => { const l = local(t, zone); return ms(l.date) + l.time * 6e4 - t; }, a = want - off(want), b = want - off(a); return b + off(b) === want ? b : Math.max(a, b);
}

// ---- repeats. The planner knows fewer kinds than Google, so rare ones come out simpler
function stamp(v, zone, from) { // 20270114, 20270114T140000, 20270114T140000Z
  const m = /^(\d{4})(\d\d)(\d\d)(?:T(\d\d)(\d\d)(\d\d)?(Z)?)?$/.exec(v.trim()); if (!m) return null;
  const date = `${m[1]}-${m[2]}-${m[3]}`; if (Number.isNaN(ms(date))) return null; if (m[4] == null) return { date, time: null };
  const time = +m[4] * 60 + +m[5]; return m[7] ? local(ms(date) + time * 6e4, zone) : from && from !== zone && zoneOk(from) ? local(moment(date, time, from), zone) : { date, time };
}
function occurs(start, r, d) {
  if (d < start || (r.until && d > r.until)) return false;
  const every = r.every || 1, n = between(start, d), [y, m, k] = d.split('-').map(Number), [fy, fm, fk] = start.split('-').map(Number), last = new Date(Date.UTC(y, m, 0)).getUTCDate();
  if (r.freq === 'day') return n % every === 0;
  if (r.freq === 'week') { const monday = x => add(x, -((dow(x) + 6) % 7)); return r.days.includes(dow(d)) && between(monday(start), monday(d)) / 7 % every === 0; }
  if (r.freq === 'month') { if (((y - fy) * 12 + m - fm) % every) return false; if (r.nth) return dow(d) === r.wd && (r.nth < 0 ? k + 7 > last : Math.ceil(k / 7) === r.nth); return r.dom === 'last' ? k === last : k === Math.min(r.dom || fk, last); }
  return (y - fy) % every === 0 && m === fm && k === Math.min(fk, last);
}
export function readRule(text, start, zone, shift = 0) {
  const o = Object.fromEntries(text.replace(/^RRULE:/i, '').split(';').map(x => x.split('=')).map(([k, v]) => [k.toUpperCase(), v || ''])), freq = Object.keys(FREQ).find(k => FREQ[k] === (o.FREQ || '').toUpperCase()); if (!freq) return null;
  const r = { freq }, every = parseInt(o.INTERVAL, 10), turn = k => (k + shift + 7) % 7; if (every > 1) r.every = every;
  if (freq === 'week') { const days = (o.BYDAY || '').split(',').map(x => NAMES.indexOf(x.slice(-2).toUpperCase())).filter(k => k >= 0).map(turn); r.days = days.length ? [...new Set(days)].sort() : [dow(start)]; }
  if (freq === 'month') {
    const by = /^([+-]?\d)?([A-Z]{2})$/i.exec((o.BYDAY || '').trim()), pos = by ? parseInt(by[1] || o.BYSETPOS, 10) : NaN, wd = by ? NAMES.indexOf(by[2].toUpperCase()) : -1, dom = parseInt(o.BYMONTHDAY, 10);
    if (wd >= 0 && pos >= -1 && pos <= 5 && pos) { r.nth = pos === 5 ? -1 : pos; r.wd = turn(wd); } else r.dom = dom === -1 ? 'last' : dom >= 1 && dom <= 31 ? dom + shift || 1 : +start.slice(8);
  }
  if (o.UNTIL) { const u = stamp(o.UNTIL, zone); if (u) r.until = u.date; }
  else if (parseInt(o.COUNT, 10) > 0) { let left = parseInt(o.COUNT, 10); for (let d = start, n = 0; n < 8000; n++, d = add(d, 1)) if (occurs(start, r, d) && !--left) { r.until = d; break; } }
  return r;
}
function ruleWords(r, start) { // the same repeat always gives the same words. UNTIL is a day here
  if (!r || !FREQ[r.freq]) return ''; let s = 'FREQ=' + FREQ[r.freq]; if (r.every > 1) s += ';INTERVAL=' + r.every;
  if (r.freq === 'week') s += ';BYDAY=' + (r.days?.length ? [...new Set(r.days)].sort() : [dow(start)]).map(d => NAMES[d]).join(',');
  if (r.freq === 'month') s += r.nth ? ';BYDAY=' + r.nth + NAMES[r.wd] : ';BYMONTHDAY=' + (r.dom === 'last' ? -1 : r.dom || +start.slice(8));
  return r.until ? s + ';UNTIL=' + r.until : s;
}

// ---- what both sides have in common: { title, date, time, dur, end, repeat, skip }
export function fromEvent(e, zone) {
  const s = e.start, f = e.end; if (!s) return null;
  const out = { title: (e.summary || '').trim().slice(0, 500) || 'Untitled', date: null, time: null, dur: null, end: null, repeat: null, skip: [] }; let shift = 0;
  if (s.date) { out.date = s.date; const last = f?.date ? add(f.date, -1) : s.date; if (last > s.date) out.end = last; }
  else {
    const a = Date.parse(s.dateTime), b = Date.parse(f?.dateTime ?? s.dateTime); if (Number.isNaN(a)) return null;
    const l = local(a, zone), total = Math.round((b - a) / 6e4); out.date = l.date; out.time = l.time; if (total > 0 && total <= 1440) out.dur = total; else if (total > 1440) { const z = local(b - 6e4, zone).date; if (z > l.date) out.end = z; }
    if (s.timeZone && zoneOk(s.timeZone)) shift = between(local(a, s.timeZone).date, l.date);
  }
  for (const x of e.recurrence || []) {
    if (/^RRULE/i.test(x) && !out.repeat) out.repeat = readRule(x, out.date, zone, shift);
    if (/^EXDATE/i.test(x)) { const i = x.indexOf(':'), tz = /TZID=([^;:]+)/i.exec(x.slice(0, i))?.[1]; for (const v of x.slice(i + 1).split(',')) { const d = stamp(v, zone, tz); if (d) out.skip.push(d.date); } }
  }
  if (out.repeat) out.end = null; else out.skip = []; return out;
}
export function fromItem(v, skip) { return { title: (v.title || '').trim() || 'Untitled', date: v.date || null, time: v.time ?? null, dur: v.dur || null, end: !v.repeat && v.end > v.date ? v.end : null, repeat: v.repeat || null, skip: v.repeat ? [...skip] : [], note: words(v) }; }
function words(v) { return [v.note, ...(v.steps || [])].filter(Boolean).join('\n').slice(0, 4000); }
const length = f => f.end ? 'to ' + f.end : f.time == null ? '' : f.dur || 30; // half an hour when nothing else was said, on both sides
/* title, day, time, length, repeat, skipped days, words below. The first six can come from either side */
export function mark(f) { return JSON.stringify([f.title, f.date, f.time, length(f), ruleWords(f.repeat, f.date), [...new Set(f.skip)].sort(), f.note || '']); }
const ALL = [0, 1, 2, 3, 4, 5], MAIN = [0, 1, 2, 3], WORDS = [...ALL, 6], WHEN = [1, 2, 4, 5];
const like = (a, b, which = ALL) => { if (!a || !b) return false; const x = JSON.parse(a), y = JSON.parse(b); return which.every(i => JSON.stringify(x[i]) === JSON.stringify(y[i])); };

const compact = (d, t) => d.replace(/-/g, '') + (t == null ? '' : 'T' + clock(t).replace(':', '') + '00');
function when(date, time, zone) { return time == null ? { date, dateTime: null, timeZone: null } : { dateTime: `${add(date, Math.floor(time / 1440))}T${clock(time % 1440)}:00`, timeZone: zone, date: null }; }
export function toEvent(f, zone, theirs = []) { // theirs: days that Google itself changed, which must not be named again
  const e = { summary: f.title, start: when(f.date, f.time, zone), end: f.time == null ? when(add(f.end || f.date, 1), null, zone) : f.end ? when(f.end, 1439, zone) : when(f.date, f.time + (f.dur || 30), zone), description: f.note || '', reminders: { useDefault: false, overrides: [] }, recurrence: [] }; // the planner reminds, so Google does not
  if (f.repeat) {
    const u = f.repeat.until, rule = ruleWords({ ...f.repeat, until: null }, f.date) + (u ? ';UNTIL=' + (f.time == null ? compact(u) : new Date(moment(u, 1439, zone) + 59e3).toISOString().replace(/[-:]|\.\d+/g, '')) : ''), out = f.skip.filter(d => !theirs.includes(d)).sort(); e.recurrence.push('RRULE:' + rule);
    if (out.length) e.recurrence.push((f.time == null ? 'EXDATE;VALUE=DATE:' : `EXDATE;TZID=${zone}:`) + out.map(d => compact(d, f.time)).join(','));
  }
  return e;
}
async function digest(s) { return [...new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(s)))].map(b => b.toString(16).padStart(2, '0')).join(''); }

// ---- Google
export class Trouble extends Error { constructor(word, status) { super(word); this.word = word; this.status = status; } }
export function google({ access, fetch, api = API }) {
  async function call(method, path, body, query) {
    for (let n = 0; ; n++) {
      const r = await fetch(api + path + (query ? '?' + new URLSearchParams(query) : ''), { method, headers: { authorization: 'Bearer ' + access, ...(body ? { 'content-type': 'application/json' } : {}) }, body: body ? JSON.stringify(body) : undefined });
      if (r.ok) return r.status === 204 ? null : await r.json(); const t = await r.text();
      if (n < 3 && (r.status === 429 || r.status >= 500 || (r.status === 403 && /rateLimit|quotaExceeded/i.test(t)))) { await new Promise(k => setTimeout(k, 400 * 2 ** n)); continue; }
      throw new Trouble(r.status === 401 ? 'signin' : r.status === 403 && /insufficient/i.test(t) ? 'scope' : 'google', r.status);
    }
  }
  const at = (cal, id) => `/calendars/${encodeURIComponent(cal)}/events` + (id ? '/' + encodeURIComponent(id) : '');
  return {
    make: (summary, timeZone) => call('POST', '/calendars', { summary, timeZone, description: 'Your plans, sent by the planner. This calendar goes away when you stop the calendar sync there.' }),
    drop: cal => call('DELETE', '/calendars/' + encodeURIComponent(cal)),
    get: (cal, id) => call('GET', at(cal, id)), insert: (cal, e) => call('POST', at(cal), e), patch: (cal, id, e) => call('PATCH', at(cal, id), e), remove: (cal, id) => call('DELETE', at(cal, id)),
    /* everything that changed since the last time, or everything there is. whole: it was everything */
    async list(cal, token, from) {
      const events = []; let page = '', next;
      do {
        const q = [['maxResults', '2500'], ['singleEvents', 'false']]; for (const k of ['default', 'fromGmail', 'focusTime', 'outOfOffice']) q.push(['eventTypes', k]); if (token) q.push(['syncToken', token]); else if (from) q.push(['timeMin', from]); if (page) q.push(['pageToken', page]); let r;
        try { r = await call('GET', at(cal), null, q); } catch (e) { if (e.status === 410 && token) return this.list(cal, null, from); throw e; }
        events.push(...(r.items || [])); page = r.nextPageToken; next = r.nextSyncToken;
      } while (page);
      return { events, next, whole: !token };
    }
  };
}

// ---- one run. state: what planner_calendar_open gave. Returns what planner_calendar_close wants
const raw = s => s.replace(/%2F/g, '/').replace(/%25/g, '%'), esc = s => s.replace(/%/g, '%25').replace(/\//g, '%2F');
export async function step(state, g, { now = Date.now(), can = { read: true, write: true } } = {}) {
  const { zone, days } = state.google, marks = { ...state.google.marks }, items = new Map(), byItem = new Map(), byEvent = new Map(), put = [], changed = new Map(); let calendar = state.calendar, problem = null, calls = 0, more = false;
  const today = local(now, zone).date, first = add(today, -BACK), item = id => { let x = items.get(id); if (!x) items.set(id, x = { id, v: null, t: 0, gone: true, seq: 0, skip: new Set(), steps: [], under: [] }); return x; };
  for (const [path, t, gone, v, seq] of state.items) {
    const p = path.split('/').map(raw), x = item(p[1]);
    if (p.length === 2) { Object.assign(x, { v: gone ? null : v, t, gone }); x.seq = Math.max(x.seq, seq); continue; }
    if (!gone) x.under.push([path, t]); if (p[2] === 'skip') { x.seq = Math.max(x.seq, seq); if (!gone) x.skip.add(p[3]); } if (p[2] === 'checks' && p.length === 4) { x.seq = Math.max(x.seq, seq); if (!gone) x.steps.push('- ' + v.text); }
  }
  for (const [id, cal, event, was] of state.links) { const l = { id, cal, event, was }; byItem.set(id, l); byEvent.set(cal + ' ' + event, l); }
  const link = (id, cal, event, was) => { const old = byItem.get(id); if (old) byEvent.delete(old.cal + ' ' + old.event); const l = { id, cal, event, was }; byItem.set(id, l); byEvent.set(cal + ' ' + event, l); changed.set(id, l); return l; };
  const unlink = l => { byItem.delete(l.id); byEvent.delete(l.cal + ' ' + l.event); changed.set(l.id, null); };
  const time = (e, x) => Math.max(1, Math.min(now, Date.parse(e.updated) || now), (x?.t || 0) + 1), path = id => 'items/' + esc(id), now_ = x => fromItem({ ...x.v, steps: x.steps }, x.skip);
  function write(x, f, t, extra) { // f: what the calendar says
    const v = { ...x.v, ...extra, title: f.title, date: f.date }, keep = (k, val) => { if (val == null || val === '') delete v[k]; else v[k] = val; };
    keep('time', f.time); keep('dur', f.time == null || f.end ? null : f.dur === (x.v?.dur || 30) ? x.v?.dur : f.dur); keep('end', f.end); keep('repeat', f.repeat); if (f.time != null) delete v.part;
    put.push([path(x.id), t, v]); Object.assign(x, { v, t, gone: false }); for (const d of f.skip) if (!x.skip.has(d)) skip(x, d, t);
  }
  function skip(x, d, t) { x.skip.add(d); put.push([`${path(x.id)}/skip/${d}`, t, 1]); }
  function drop(x, t) { put.push([path(x.id), t]); for (const [p, u] of x.under) put.push([p, Math.max(t, u + 1)]); Object.assign(x, { v: null, gone: true, t }); }
  const theirs = l => (l?.was && JSON.parse(l.was)[7]) || [], withTheirs = (m, list) => list.length ? JSON.stringify([...JSON.parse(m), list]) : m;

  // ---- what is new in Google
  const own = async f => { try { return await f(); } catch (e) { if (e.status === 404 || e.status === 410) return undefined; throw e; } };
  for (const cal of ['main', 'own']) {
    if (cal === 'main' ? !can.read : !calendar || !can.write) continue;
    const r = cal === 'main' ? await g.list('primary', marks.main, first + 'T00:00:00Z') : await own(() => g.list(calendar, marks.own)); 
    if (!r) { calendar = null; delete marks.own; marks.off = 1; for (const l of [...byItem.values()]) if (l.cal === 'own') unlink(l); continue; } // the person deleted it: then it stays deleted
    const seen = new Set(), said = e => (e.attendees || []).find(a => a.self)?.responseStatus;
    for (const e of r.events.sort((a, b) => !!a.recurringEventId - !!b.recurringEventId)) {
      seen.add(e.id); if (['birthday', 'workingLocation'].includes(e.eventType)) continue;
      let l = byEvent.get(cal + ' ' + e.id); const off = e.status === 'cancelled' || said(e) === 'declined', x = l && items.get(l.id);
      if (e.recurringEventId) { // one day of a repeating event was moved or taken out
        const m = byEvent.get(cal + ' ' + e.recurringEventId), y = m && items.get(m.id), o = e.originalStartTime, d = o && (o.date || local(Date.parse(o.dateTime), zone).date);
        if (!m || m.was == null || !y || y.gone || !d) continue;
        if (!y.skip.has(d)) { const list = [...new Set([...theirs(m), d])]; skip(y, d, time(e)); const w = JSON.parse(m.was); w[5] = [...new Set([...w[5], d])].sort(); link(m.id, cal, m.event, withTheirs(JSON.stringify(w.slice(0, 7)), list)); }
      }
      if (off) { if (!l) continue; if (l.was != null && x && !x.gone) drop(x, time(e, x)); unlink(l); continue; }
      const f = fromEvent(e, zone); if (!f) continue; if (f.repeat && l) f.skip = [...new Set([...f.skip, ...theirs(l)])]; const h = mark(f);
      if (l) {
        if (l.was == null || like(l.was, h) || !x || x.gone) continue; const p = mark(now_(x));
        if (!like(p, h)) { if (!like(p, l.was) && x.t >= time(e)) continue; write(x, f, time(e, x)); } // changed on both sides: the newer one stays, and the planner's goes out below
        link(l.id, cal, e.id, withTheirs(mark({ ...f, note: JSON.parse(l.was)[6] }), theirs(l))); continue;
      }
      if ((f.repeat ? f.repeat.until || first : f.end || f.date) < first) continue;
      const known = cal === 'main' && e.iCalUID && [...items.values()].find(y => !y.gone && y.v.uid === e.iCalUID && !byItem.has(y.id)); // it came in from a calendar file before
      const id = known ? known.id : 'g' + (await digest(cal + ' ' + e.id)).slice(0, 18), y = item(id); if (y.gone && y.t) { link(id, cal, e.id, null); continue; } // taken out of the planner earlier
      if (!known || !like(mark(now_(y)), h)) write(y, f, time(e, y), known ? {} : cal === 'main' ? { cal: 1, ...(e.iCalUID ? { uid: e.iCalUID.slice(0, 300) } : {}), ...(e.location ? { note: e.location.slice(0, 500) } : {}) } : {});
      link(id, cal, e.id, mark({ ...f, note: '' }));
    }
    if (r.whole) for (const l of [...byItem.values()]) { // the whole list came: what is not in it any more was deleted
      const x = items.get(l.id); if (l.cal !== cal || l.was == null || seen.has(l.event) || !x || x.gone || changed.has(l.id)) continue; const v = x.v; if (cal === 'main' && !(v.repeat ? !v.repeat.until || v.repeat.until >= first : (v.end || v.date) >= first)) continue;
      drop(x, Math.max(now, x.t + 1)); unlink(l);
    }
    marks[cal] = r.next;
  }

  // ---- what is new in the plan
  const ready = async () => { if (!calendar) { calendar = (await g.make('Planner', zone)).id; marks.own = null; } return calendar; };
  for (const x of [...items.values()].sort((a, b) => a.seq - b.seq)) {
    if (x.seq <= state.google.pushed) continue; if (calls >= MOST) { more = true; break; }
    const l = byItem.get(x.id);
    if (x.gone) { if (!l) continue; if (l.cal === 'main') { if (l.was != null) link(x.id, l.cal, l.event, null); } else { calls++; await own(() => g.remove(calendar, l.event)); unlink(l); } continue; }
    const f = now_(x), m = mark(f), fits = f.date && (f.time != null || days);
    if (l?.cal === 'main') {
      if (l.was == null) { link(x.id, 'main', l.event, m); continue; } if (like(l.was, m, MAIN) || !f.date) continue; // only its name, day, time and length go back
      calls++; const e = await own(() => g.get('primary', l.event)); if (!e || e.status === 'cancelled') continue; const old = JSON.parse(l.was), body = {};
      if (old[0] !== f.title) body.summary = f.title;
      if (old[1] !== f.date || old[2] !== f.time || old[3] !== length(f)) { const t = toEvent(f, zone); body.start = t.start; body.end = t.end; if (old[3] === length(f) && f.time != null && e.start.dateTime) body.end = when(f.date, f.time + Math.round((Date.parse(e.end.dateTime) - Date.parse(e.start.dateTime)) / 6e4), zone); }
      try { await g.patch('primary', l.event, body); link(x.id, 'main', l.event, m); } catch (err) { if (err.status !== 403 && err.status !== 400) throw err; const back = fromEvent(e, zone); write(x, back, Math.max(now, x.t + 1)); link(x.id, 'main', l.event, mark({ ...back, note: '' })); } // not theirs to change: the planner shows it as it is
      continue;
    }
    if (l) {
      if (!fits) { calls++; await own(() => g.remove(calendar, l.event)); unlink(l); continue; } if (like(l.was, m, WORDS)) continue;
      calls++; const e = toEvent(f, zone, theirs(l)); if (like(l.was, m, WHEN)) delete e.recurrence;
      if (await own(() => g.patch(calendar, l.event, e))) { link(x.id, 'own', l.event, withTheirs(m, theirs(l))); continue; }
    }
    if (!fits || x.v.cal || marks.off || !can.write || (!l && (f.repeat ? f.repeat.until && f.repeat.until < today : (f.end || f.date) < today))) continue; // events from a calendar file have a calendar already, and the past needs none
    calls++; const cal = await ready(), event = 'sp' + (await digest(x.id)).slice(0, 30), e = { ...toEvent(f, zone), id: event };
    try { await g.insert(cal, e); } catch (err) { if (err.status !== 409) throw err; await g.patch(cal, event, { ...toEvent(f, zone), status: 'confirmed' }); } // it was there once
    link(x.id, 'own', event, m);
  }
  if (marks.off) problem = 'gone'; else if (!can.read || !can.write) problem = 'scope';
  return { result: { put, links: [...changed].map(([id, l]) => l ? [id, l.cal, l.event, l.was] : [id]), marks, calendar, problem, pushed: more ? undefined : state.top }, more, changes: put.length };
}

// ---- the web request
export function handler({ url, secret, id, password, fetch = globalThis.fetch, api = API, tokens = TOKENS, now = Date.now }) {
  const HEAD = { 'content-type': 'application/json', 'access-control-allow-origin': '*', 'access-control-allow-headers': 'authorization, apikey, content-type, x-client-info', 'access-control-allow-methods': 'POST, OPTIONS', 'access-control-max-age': '86400' }, say = (status, body) => new Response(JSON.stringify(body), { status, headers: HEAD });
  const rpc = async (name, body) => { const r = await fetch(`${url}/rest/v1/rpc/${name}`, { method: 'POST', headers: { apikey: secret, authorization: 'Bearer ' + secret, 'content-type': 'application/json' }, body: JSON.stringify(body) }); if (!r.ok) throw new Error(name + ' ' + r.status + ' ' + (await r.text()).slice(0, 300)); const t = await r.text(); return t ? JSON.parse(t) : null; };
  async function unlock(token) { // Google gives a key for an hour in return for the lasting one
    const r = await fetch(tokens, { method: 'POST', headers: { 'content-type': 'application/x-www-form-urlencoded' }, body: new URLSearchParams({ client_id: id, client_secret: password, refresh_token: token, grant_type: 'refresh_token' }) }), j = await r.json().catch(() => ({}));
    if (!r.ok) throw new Trouble(j.error === 'invalid_grant' ? 'signin' : j.error === 'invalid_client' ? 'setup' : 'google', r.status); const has = s => (j.scope || SCOPES).split(' ').includes(s); return { access: j.access_token, can: { read: has(SCOPES.split(' ')[0]) || has('https://www.googleapis.com/auth/calendar'), write: has(SCOPES.split(' ')[1]) || has('https://www.googleapis.com/auth/calendar') } };
  }
  return async function (req) {
    if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: HEAD }); if (req.method !== 'POST') return say(405, { error: 'refused' });
    if (!id || !password) return say(200, { error: 'setup' });
    try {
      const r = await fetch(url + '/auth/v1/user', { headers: { apikey: secret, authorization: req.headers.get('authorization') || '' } }); if (!r.ok) return say(401, { error: 'signin' });
      const user = await r.json(), body = await req.json().catch(() => ({})), change = {}; let keys = null;
      if (typeof body.token === 'string') { try { keys = await unlock(body.token); } catch (e) { return say(200, { error: e.word || 'google' }); } if (!keys.can.read && !keys.can.write) return say(200, { error: 'scope' }); Object.assign(change, { token: body.token, email: user.email || '', zone: zoneOk(body.zone) ? body.zone : 'UTC' }); }
      if (typeof body.days === 'boolean') change.days = body.days; if (change.token || body.leave) change.force = true;
      let changes = 0;
      for (let n = 0; n < 3; n++) {
        const state = await rpc('planner_calendar_open', { who: user.id, change: n ? null : change }); if (!state) return say(200, { ok: true, changes, busy: true });
        let out = null, problem = null;
        try {
          keys ||= await unlock(state.google.token); const g = google({ access: keys.access, fetch, api });
          if (body.leave) { if (state.calendar) await g.drop(state.calendar).catch(e => { if (e.status !== 404 && e.status !== 410) throw e; }); }
          else out = await step(state, g, { now: now(), can: keys.can });
        } catch (e) { if (!(e instanceof Trouble)) console.error(e); problem = e.word || 'google'; }
        if (body.leave) { // the events that came from Google leave the planner again
          const t = now(), mine = new Set(state.links.filter(l => l[1] === 'main').map(l => l[0])), put = state.items.filter(x => !x[2] && mine.has(raw(x[0].split('/')[1]))).map(x => [x[0], Math.max(t, x[1] + 1)]);
          for (let i = 0; i < put.length; i += 500) await rpc('planner_calendar_close', { who: user.id, result: { put: put.slice(i, i + 500) } }); await rpc('planner_calendar_close', { who: user.id, result: { leave: true, ...(problem ? {} : { calendar: null }) } }); return say(200, { ok: true, changes: put.length });
        }
        if (!out) { await rpc('planner_calendar_close', { who: user.id, result: { problem } }); return say(200, { error: problem, changes }); }
        await rpc('planner_calendar_close', { who: user.id, result: out.result }); changes += out.changes; if (!out.more) break;
      }
      return say(200, { ok: true, changes });
    } catch (e) { console.error(e); return say(502, { error: 'store' }); }
  };
}
