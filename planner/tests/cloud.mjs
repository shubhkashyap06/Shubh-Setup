// A stand-in for a Supabase project, in memory: signing in, the planner's database functions and the calendar function.
// The rules are those of supabase/migrations. Only for the tests and for trying the planner on your own computer (serve.mjs)
import { createHash, randomUUID } from 'node:crypto';
import { handler } from '../supabase/functions/calendar/calendar.js';

export function cloud({ now = Date.now, google = null, life = 3600, page = 500, weight = 3e6, saved = null, changed = () => {} } = {}) {
  const people = new Map(saved?.people || []), users = new Map(saved?.users || []), sessions = new Map(saved?.sessions || []), codes = new Map(), url = 'http://cloud.test', key = 'sb_publishable_test', secret = 'sb_secret_test';
  const say = (status, body, head) => new Response(body == null ? null : JSON.stringify(body), { status, headers: { 'content-type': 'application/json', 'access-control-allow-origin': '*', ...head } });
  const person = id => { if (!people.has(id)) people.set(id, { seq: 0, rec: {}, google: null, links: {}, calendar: null }); return people.get(id); };
  function start(user) { const at = randomUUID(), rt = randomUUID(); sessions.set(at, { user: user.id, until: now() + life * 1000 }); sessions.set(rt, { user: user.id, refresh: true }); changed(); return { access_token: at, refresh_token: rt, expires_in: life, token_type: 'bearer', user }; }
  const who = o => { const s = sessions.get((o.headers?.authorization || '').replace('Bearer ', '')); return s && !s.refresh && s.until > now() && users.get(s.user) || null; };
  function write(id, put) { const p = person(id), lost = []; for (const r of put) { const old = p.rec[r[0]]; if (old && r[1] <= old[1]) { lost.push(r[0]); continue; } p.rec[r[0]] = [++p.seq, r[1], r.length < 3, r[2], r[3]]; } changed(); return { top: p.seq, lost }; }
  const fn = {
    planner_sync(id, { since = 0, put = [] }) {
      const clock = now(), no = error => ({ error, now: clock }); if (since < 0 || !Array.isArray(put) || put.length > 500 || put.some(r => !Array.isArray(r) || r.length < 2 || r.length > 4 || typeof r[0] !== 'string' || !r[0] || r[0].length > 600 || !(r[1] >= 1))) return no('refused');
      if (put.some(r => r[1] > clock + 120000)) return no('clock'); const p = people.get(id), was = p?.seq || 0; if (p && Object.keys(p.rec).length + put.length > 60000) return no('full');
      const { top, lost } = put.length ? write(id, put) : { top: was, lost: [] }, q = people.get(id), all = q ? Object.entries(q.rec).filter(([, r]) => r[0] > since && r[0] <= was).sort((a, b) => a[1][0] - b[1][0]) : [], got = []; let size = 0, more = false, upto = since;
      const out = ([path, r]) => r[2] ? [path, r[1]] : r[4] == null ? [path, r[1], r[3] ?? null] : [path, r[1], r[3] ?? null, r[4]];
      for (const x of all) { size += x[1][2] ? 0 : JSON.stringify(x[1][3] ?? null).length; if (got.length >= page || (got.length && size > weight)) { more = true; break; } got.push(x); upto = x[1][0]; } for (const l of lost) if (!got.some(x => x[0] === l)) got.push([l, q.rec[l]]);
      const g = q?.google; return { seq: more ? upto : top, more, now: clock, get: structuredClone(got.map(out)), ...(g ? { cal: { ...(g.ran ? { ran: g.ran } : {}), ...(g.problem ? { problem: g.problem } : {}), email: g.email, days: !!g.days } } : {}) };
    },
    planner_leave(id) { people.delete(id); users.delete(id); for (const [k, s] of sessions) if (s.user === id) sessions.delete(k); changed(); return null; },
    planner_calendar_open(_, { who: id, change }) {
      if (change?.token) Object.assign(person(id), { google: { ...person(id).google, person: id, token: change.token, email: change.email, zone: change.zone || 'UTC', marks: {}, pushed: 0, problem: null, lease: 0, days: !!person(id).google?.days } });
      const p = people.get(id), g = p?.google; if (!g) return null; if (typeof change?.days === 'boolean') Object.assign(g, { days: change.days, pushed: 0 }); if (g.lease > now() && !change?.force) return null; g.lease = now() + 180000;
      return structuredClone({ google: g, calendar: p.calendar, top: p.seq, links: Object.entries(p.links).map(([item, l]) => [item, ...l]), items: Object.entries(p.rec).filter(([k]) => k.startsWith('items/')).map(([k, r]) => [k, r[1], r[2], r[3] ?? null, r[0]]) });
    },
    planner_calendar_close(_, { who: id, result }) {
      const p = person(id), w = result.put?.length ? write(id, result.put) : { lost: [] }; for (const l of result.links || []) { if (l.length === 1) { delete p.links[l[0]]; continue; } for (const [k, x] of Object.entries(p.links)) if (k !== l[0] && x[0] === l[1] && x[1] === l[2]) delete p.links[k]; p.links[l[0]] = l.slice(1); }
      if ('calendar' in result) p.calendar = result.calendar; if (result.leave) { p.links = {}; p.google = null; } else if (p.google) Object.assign(p.google, { lease: 0, ran: now(), problem: result.problem ?? null, marks: result.marks ?? p.google.marks, pushed: result.pushed ?? p.google.pushed }); changed(); return w.lost;
    }
  };
  const calendar = google && handler({ url, secret, id: 'id', password: 'pw', now, fetch: (u, o) => String(u).startsWith(url) ? api.fetch(u, o) : google.fetch(u, o) });
  const api = {
    url, key, people, users, sessions, config: { url, key }, save: () => ({ people: [...people], users: [...users], sessions: [...sessions] }),
    async fetch(address, o = {}) {
      const u = new URL(address), p = u.pathname, m = o.method || 'GET', body = typeof o.body === 'string' && o.body[0] === '{' ? JSON.parse(o.body) : {}; if (m === 'OPTIONS') return say(204, null, { 'access-control-allow-headers': '*', 'access-control-allow-methods': '*' });
      if (p === '/auth/v1/authorize') { const email = u.searchParams.get('login_hint') || 'me@example.com', code = randomUUID(); let user = [...users.values()].find(x => x.email === email); if (!user) users.set((user = { id: randomUUID(), email }).id, user); codes.set(code, { user: user.id, proof: u.searchParams.get('code_challenge'), key: u.searchParams.get('access_type') === 'offline' }); const back = new URL(u.searchParams.get('redirect_to')); back.searchParams.set('code', code); return say(302, null, { location: String(back) }); }
      const k = o.headers?.apikey; if (k !== key && k !== secret) return say(401, { message: 'No API key found in request' });
      if (p === '/auth/v1/token') {
        if (u.searchParams.get('grant_type') === 'pkce') { const c = codes.get(body.auth_code); codes.delete(body.auth_code); if (!c || createHash('sha256').update(body.code_verifier).digest('base64url') !== c.proof) return say(400, { code: 400, error_code: 'bad_code_verifier', msg: 'code challenge does not match previously saved code verifier' }); return say(200, { ...start(users.get(c.user)), provider_token: 'google-key', ...(c.key ? { provider_refresh_token: 'google-lasting-key' } : {}) }); }
        const s = sessions.get(body.refresh_token); if (!s?.refresh || !users.has(s.user)) return say(400, { code: 400, error_code: 'refresh_token_not_found', msg: 'Invalid Refresh Token: Refresh Token Not Found' }); sessions.delete(body.refresh_token); return say(200, start(users.get(s.user)));
      }
      const user = who(o); if (p === '/auth/v1/user') return user ? say(200, user) : say(401, { msg: 'invalid JWT' }); if (p === '/auth/v1/logout') return say(204);
      if (p === '/functions/v1/calendar') return calendar ? calendar(new Request(address, { method: m, headers: o.headers, body: o.body })) : say(404, { message: 'Requested function was not found' });
      const f = p.replace('/rest/v1/rpc/', ''), own = f === 'planner_sync' || f === 'planner_leave'; if (!fn[f]) return say(404, { message: 'not found' }); if (own ? !user : k !== secret) return say(own ? 401 : 403, { message: 'permission denied' });
      return say(200, fn[f](user?.id, body));
    }
  };
  return api;
}
