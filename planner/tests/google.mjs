// A stand-in for Google Calendar, as far as the planner uses it. Only for the tests
export function fakeGoogle({ now = Date.now } = {}) {
  const cals = new Map(), log = []; let count = 0, version = 0, made = 0, clock = 0;
  const tick = () => { clock = Math.max(clock + 1, now()); return new Date(clock).toISOString(); }, cal = id => cals.get(id === 'primary' ? 'me@example.com' : id);
  cals.set('me@example.com', { id: 'me@example.com', summary: 'me@example.com', events: new Map() });
  const instant = x => Date.parse(x.dateTime || x.date + 'T00:00:00Z');
  function check(e) { for (const k of ['start', 'end']) { const t = e[k]; if (!t || !!t.date === !!t.dateTime || (t.dateTime && !/([+-]\d\d:\d\d|Z)$/.test(t.dateTime) && !t.timeZone)) return 'bad ' + k; } if (e.start.dateTime && e.recurrence?.length && !e.start.timeZone) return 'a repeat needs a time zone'; return null; }
  function whole(t) { if (!t) return t; const o = { ...t }; for (const k of Object.keys(o)) if (o[k] == null) delete o[k]; if (o.dateTime && !/([+-]\d\d:\d\d|Z)$/.test(o.dateTime)) { const zone = { 'Asia/Kolkata': 330, 'Asia/Calcutta': 330, UTC: 0 }[o.timeZone] ?? 0; o.dateTime += zone ? `+${String(Math.floor(zone / 60)).padStart(2, '0')}:${String(zone % 60).padStart(2, '0')}` : 'Z'; } return o; }
  function save(c, e) { e.updated = tick(); e.v = ++version; c.events.set(e.id, e); return e; }
  const shown = e => { const { v, ...o } = e; return structuredClone(o); };
  const api = {
    cals, log, get calls() { return count; }, refuse: null, expired: false, scope: null, denied: false,
    /* what a person does in Google Calendar itself */
    add(id, e) { const c = cal(id), x = { id: 'ev' + ++made, status: 'confirmed', iCalUID: `ev${made}@google.com`, eventType: 'default', organizer: { self: true }, ...e }; x.start = whole(x.start); x.end = whole(x.end); return shown(save(c, x)); },
    change(id, ev, e) { const c = cal(id), x = c.events.get(ev); Object.assign(x, structuredClone(e)); x.start = whole(x.start); x.end = whole(x.end); return shown(save(c, x)); },
    cancel(id, ev) { const c = cal(id), x = c.events.get(ev); x.status = 'cancelled'; save(c, x); },
    /* one day of a repeating event. to: null takes it out */
    day(id, ev, start, to) { const c = cal(id), m = c.events.get(ev), o = whole(start), x = { id: `${ev}_${(o.dateTime || o.date).replace(/[^\dT]/g, '').slice(0, 15)}`, recurringEventId: ev, originalStartTime: o, status: to ? 'confirmed' : 'cancelled', ...(to ? { summary: m.summary, eventType: 'default', iCalUID: m.iCalUID, start: whole(to.start), end: whole(to.end) } : {}) }; return shown(save(c, x)); },
    list: id => [...cal(id).events.values()].filter(e => e.status !== 'cancelled').map(shown),
    drop: id => cals.delete(id), own: () => [...cals.values()].filter(c => c.summary === 'Planner').map(c => c.id).pop() || null, set: o => { Object.assign(api, o); }, writes: () => log.splice(0).map(l => l[0] + ' ' + l[1].split('/').slice(1).join('/')),
    forbid: on => { api.refuse = on ? (m, p) => m === 'PATCH' && /primary/.test(p) ? 403 : 0 : null; }, reset: () => { cals.clear(); cals.set('me@example.com', { id: 'me@example.com', summary: 'me@example.com', events: new Map() }); Object.assign(api, { refuse: null, expired: false, scope: null, denied: false, page: 0 }); log.length = 0; },
    async fetch(url, o = {}) {
      const u = new URL(url), m = o.method || 'GET', body = o.body ? (typeof o.body === 'string' && o.body[0] === '{' ? JSON.parse(o.body) : o.body) : null, say = (s, b) => new Response(b == null ? null : JSON.stringify(b), { status: s, headers: { 'content-type': 'application/json' } }), no = (s, w) => say(s, { error: { code: s, message: w } }); count++;
      if (/token$/.test(u.pathname)) { const q = new URLSearchParams(body); if (api.denied || q.get('refresh_token') !== 'google-lasting-key') return say(400, { error: 'invalid_grant' }); return say(200, { access_token: 'google-key', expires_in: 3599, scope: api.scope ?? 'https://www.googleapis.com/auth/calendar.events https://www.googleapis.com/auth/calendar.app.created openid', token_type: 'Bearer' }); }
      if (!/^Bearer google-key/.test(o.headers?.authorization || '')) return no(401, 'Invalid Credentials'); if (api.refuse) { const r = api.refuse(m, u.pathname, body); if (r) return no(r, r === 429 ? 'rateLimitExceeded' : 'refused'); }
      const p = decodeURIComponent(u.pathname.replace(/^.*\/calendars/, '')).split('/').filter(Boolean); if (m !== 'GET') log.push([m, p.join('/'), body]);
      if (!p.length) { const c = { id: `cal${cals.size}@group.calendar.google.com`, summary: body.summary, timeZone: body.timeZone, events: new Map() }; cals.set(c.id, c); return say(200, { id: c.id, summary: c.summary }); }
      const c = cal(p[0]); if (!c) return no(404, 'Not Found'); if (p.length === 1) { if (m === 'DELETE') { if (p[0] === 'primary') return no(403, 'never'); cals.delete(c.id); return say(204); } return say(200, { id: c.id }); }
      const e = p[2] && c.events.get(p[2]);
      if (p.length === 3 && !e) return no(404, 'Not Found');
      if (m === 'GET' && !p[2]) {
        const token = u.searchParams.get('syncToken'), min = u.searchParams.get('timeMin'), size = api.page || 2500, at = +(u.searchParams.get('pageToken') || 0); if (token && min) return no(400, 'timeMin with syncToken'); if (token && api.expired) { api.expired = false; return no(410, 'Gone'); }
        const all = [...c.events.values()].filter(x => token ? x.v > +token : x.status !== 'cancelled' && (!min || x.recurrence?.length || !x.end || instant(x.end) > Date.parse(min))).sort((a, b) => a.v - b.v), page = all.slice(at, at + size);
        return say(200, { items: page.map(shown), ...(at + size < all.length ? { nextPageToken: String(at + size) } : { nextSyncToken: String(version) }) });
      }
      if (m === 'GET') return say(200, shown(e));
      if (m === 'POST') { if (body.id && c.events.has(body.id)) return no(409, 'The requested identifier already exists.'); if (body.id && !/^[a-v0-9]{5,1024}$/.test(body.id)) return no(400, 'Invalid resource id value.'); const x = { iCalUID: (body.id || 'x' + ++made) + '@google.com', status: 'confirmed', eventType: 'default', id: 'x' + made, ...body, start: whole(body.start), end: whole(body.end) }, w = check(x); if (w) return no(400, w); return say(200, shown(save(c, x))); }
      if (m === 'PATCH') { const x = { ...e, ...body, start: whole({ ...e.start, ...body.start }), end: whole({ ...e.end, ...body.end }) }, w = check(x); if (w) return no(400, w); return say(200, shown(save(c, x))); }
      if (m === 'DELETE') { if (e.status === 'cancelled') return no(410, 'Resource has been deleted'); e.status = 'cancelled'; save(c, e); return say(204); }
      return no(405, 'method');
    }
  };
  return api;
}
