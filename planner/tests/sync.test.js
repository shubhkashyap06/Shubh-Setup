// Several devices, one plan: npm test
// With CLOUD (address), CLOUD_KEY and CLOUD_PROVIDER set, everything also runs against that Supabase project
import test from 'node:test';
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import { cloud } from './cloud.mjs';
const need = createRequire(import.meta.url), R = need('../js/records.js'), S = need('../js/sync.js'), Account = need('../js/account.js');
const copy = x => JSON.parse(JSON.stringify(x)), same = (a, b, why) => assert.deepEqual(R.texts(R.cut(a)), R.texts(R.cut(b)), why);
const blank = () => ({ profile: {}, items: [], water: {}, habits: [], goals: [], focus: { sessions: [], active: null }, journal: {}, workout: { exercises: [], plans: [], week: {}, dates: {}, rests: {}, sessions: [], timer: null } });

/* signs in the way a browser does: follows Google's page back to the planner */
export async function signIn(account, email, web, calendar) {
  let at; account.opened = u => { at = u; }; await account.signIn('http://localhost:8090/', calendar); at += (at.includes('login_hint') ? '&' : '&login_hint=' + encodeURIComponent(email) + '&') + 'x=1';
  for (let n = 0; n < 8 && !at.startsWith('http://localhost:8090/'); n++) { const r = await web(at, { redirect: 'manual' }); at = new URL(r.headers.get('location'), at).href; } return account.finish(new URL(at).search);
}
class Device { // what store.js and connect.js do in the browser, in a few lines
  constructor(c, plan = blank(), skew = 0, through = c.fetch) {
    this.plan = plan; this.st = null; this.on = true; this.skew = skew; this.calls = 0; this.box = {}; this.cloud = c;
    this.web = (u, x) => { this.calls++; return this.on ? through(u, x) : Promise.reject(new Error('no net')); };
    this.account = Account.create({ config: Account.good(c.config), read: k => this.box[k] && copy(this.box[k]), write: (k, v) => { this.box[k] = v && copy(v); }, go: u => this.account.opened(u), fetch: (u, x) => this.web(u, x) });
    this.eng = S.create({ state: () => this.st && copy(this.st), save: s => { this.st = s && copy(s); }, plan: () => this.plan, take: (f, clean) => { if (clean) this.plan = Object.assign(blank(), { profile: this.plan.profile.reminders == null ? {} : { reminders: this.plan.profile.reminders } }); f(this.plan); }, clock: () => Device.time + this.skew, call: this.account.sync });
  }
  change(f) { Device.time += 5; f(this.plan); this.eng.noted(this.plan); }
  async start(who) { await signIn(this.account, who, this.cloud.fetch); return this.eng.begin(this.account.me().user, true); }
  async join(who, mine = false) { await signIn(this.account, who, this.cloud.fetch); return this.eng.begin(this.account.me().user, mine); }
  go() { return this.eng.now(); }
}
const stores = { memory: () => cloud({ now: () => Device.time }) }, real = process.env.CLOUD;
if (real) stores.supabase = () => ({ config: { url: real, key: process.env.CLOUD_KEY, provider: process.env.CLOUD_PROVIDER }, fetch, url: real, key: process.env.CLOUD_KEY });
const item = (id, title, more) => ({ id, title, date: '2027-01-05', time: 540, dur: null, done: false, ...more }); let person = 0;

test('a plan survives being cut into records and put together again', () => {
  const p = blank(); p.profile = { name: 'Asha', target: 2000, glass: { oz: 8, ml: 250 } };
  p.items = [item('a', 'Gym', { repeat: { freq: 'week', days: [1, 3] }, skip: ['2027-01-06'], doneOn: { '2027-01-05': 1 } }), item('b', 'Trip/plan 100%', { checks: [{ id: 'c1', text: 'Ticket', done: true }, { id: 'c2', text: 'Bag', done: false }], time: 0 })];
  p.water = { '2027-01-05': [{ id: 'w1', ml: 250 }] }; p.habits = [{ id: 'h/1', name: 'Read', days: [], created: '2027-01-01', log: { '2027-01-05': 1 } }];
  p.goals = [{ id: 'g', title: 'Books', steps: [{ id: 's', text: 'One', done: true }], marks: { '2027-01-02': 1 }, target: { n: 24, unit: 'books', have: 0 } }];
  p.focus = { sessions: [{ id: 'f', date: '2027-01-05', minutes: 25 }], active: { start: 5, length: 9 } }; p.journal = { '2027-01-05': { text: 'नमस्ते 🙂', mood: 4 } };
  p.workout = { exercises: [{ id: 'x', name: 'Row' }], plans: [{ id: 'push', name: 'Push', items: [{ ex: 'bench', sets: 3 }] }], week: { 1: 'push' }, dates: { '2027-01-06': null }, rests: { bench: 90 }, sessions: [{ id: 's1', date: '2027-01-05', sets: [{ id: 'z', ex: 'bench', r: 5, w: 60 }] }], timer: null };
  const c = R.cut(p), q = blank(); for (const k of Object.keys(c).sort((x, y) => x.split('/').length - y.split('/').length || (c[x].i || 0) - (c[y].i || 0))) assert.equal(R.put(q, k, copy(c[k].v), c[k].i), true, k);
  same(p, q); assert.deepEqual(q.items.map(x => x.id), ['a', 'b']); assert.equal(q.items[1].time, 0); assert.ok('2027-01-06' in q.workout.dates);
  R.put(q, 'water/2027-01-05/w1'); assert.deepEqual(q.water, {}); R.put(q, 'items/a'); assert.equal(R.put(q, 'items/a/doneOn/2027-01-08', 1), false); assert.equal(q.items.length, 1);
});

for (const [name, make] of Object.entries(stores)) {
  const fresh = () => { Device.time = Date.now(); return { reply: make(), key: `person${++person}-${process.pid}@example.com` }; };
  test(name + ': two devices, changes on both sides', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply);
    a.plan.items.push(item('a', 'Gym', { repeat: { freq: 'day' }, skip: [], doneOn: {} })); a.plan.habits.push({ id: 'h', name: 'Read', days: [], log: {} }); a.plan.profile.name = 'Asha';
    assert.equal(await a.start(key), 'ok'); assert.equal(await b.join(key), 'ok'); same(a.plan, b.plan);
    a.change(p => { p.items[0].title = 'Gym with Sam'; }); b.change(p => { (p.items[0].doneOn ??= {})['2027-01-05'] = 1; (p.habits[0].log ??= {})['2027-01-05'] = 1; }); b.change(p => { p.water['2027-01-05'] = [{ id: 'w1', ml: 250 }]; });
    await a.go(); await b.go(); await a.go(); same(a.plan, b.plan); assert.equal(a.plan.items[0].title, 'Gym with Sam'); assert.equal(a.plan.items[0].doneOn['2027-01-05'], 1); assert.equal(a.plan.water['2027-01-05'].length, 1);
    const n = a.calls; await a.go(); assert.equal(a.calls, n + 1); assert.deepEqual(a.st.dirty, {});
  });
  test(name + ': the newest change wins, whichever device syncs first', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); a.plan.items.push(item('a', 'One')); await a.start(key); await b.join(key);
    a.change(p => { p.items[0].title = 'older'; }); b.change(p => { p.items[0].title = 'newer'; }); await b.go(); await a.go(); await b.go(); assert.equal(a.plan.items[0].title, 'newer'); same(a.plan, b.plan);
    a.change(p => { p.items = []; }); b.change(p => { p.items[0].time = 600; }); await a.go(); await b.go(); await a.go(); same(a.plan, b.plan); assert.equal(a.plan.items[0].time, 600);
    b.change(p => { p.items[0].time = 660; }); a.change(p => { p.items = []; }); await a.go(); await b.go(); await a.go(); same(a.plan, b.plan); assert.equal(b.plan.items.length, 0);
  });
  test(name + ': a device with plans of its own can bring them or drop them', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply), c = new Device(reply); a.plan.items.push(item('a', 'A')); a.plan.profile.name = 'Asha'; await a.start(key);
    b.plan.items.push(item('b', 'B')); b.plan.profile.name = 'Someone'; await b.join(key, true); await a.go(); same(a.plan, b.plan); assert.deepEqual(a.plan.items.map(x => x.id).sort(), ['a', 'b']); assert.equal(b.plan.profile.name, 'Asha');
    c.plan.items.push(item('c', 'C')); await c.join(key); same(c.plan, a.plan);
  });
  test(name + ': reminders and sound stay with the device', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); a.plan.profile = { name: 'A', reminders: true, sound: true, weekView: 'hours', clock: 12 }; b.plan.profile = { reminders: false }; await a.start(key); await b.join(key);
    assert.equal(b.plan.profile.reminders, false); assert.equal(b.plan.profile.clock, 12); assert.equal('weekView' in b.plan.profile, false);
  });
  test(name + ': wrong clocks are put right', async () => {
    const { reply, key } = fresh(), a = new Device(reply, blank(), 3 * 864e5), b = new Device(reply, blank(), -5 * 36e5); a.plan.items.push(item('a', 'One')); assert.equal(await a.start(key), 'ok'); assert.equal(await b.join(key), 'ok');
    a.change(p => { p.items[0].title = 'first'; }); b.change(p => { p.items[0].title = 'second'; }); assert.equal(await a.go(), 'ok'); await b.go(); await a.go(); assert.equal(a.plan.items[0].title, 'second'); same(a.plan, b.plan);
    const c = new Device(reply, blank(), 0); await c.join(key); c.skew = 9e5; c.change(p => { p.items[0].title = 'third'; }); assert.equal(await c.go(), 'ok'); await a.go(); assert.equal(a.plan.items[0].title, 'third'); Device.time += 1e3; a.change(p => { p.items[0].title = 'fourth'; }); await a.go(); await c.go(); assert.equal(c.plan.items[0].title, 'fourth');
  });
  test(name + ': offline work waits, and nothing is lost when an answer is', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); await a.start(key); await b.join(key); a.on = false; a.change(p => p.items.push(item('a', 'Offline'))); assert.equal(await a.go(), 'offline'); assert.deepEqual(Object.keys(a.st.dirty), ['items/a']);
    a.on = true; const real = a.eng; let cutOff = true; const c = new Device(reply, copy(a.plan), 0, async (u, x) => { const r = await reply.fetch(u, x); if (cutOff) { cutOff = false; throw new Error('cut off'); } return r; }); c.box = copy(a.box); c.st = copy(a.st); c.eng.reread(c.plan);
    assert.equal(await c.go(), 'offline'); assert.equal(await c.go(), 'ok'); await b.go(); assert.equal(b.plan.items.length, 1); assert.deepEqual(c.st.dirty, {}); assert.ok(real);
  });
  test(name + ': nobody gets at the plan of somebody else', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); a.plan.items.push(item('a', 'Mine')); await a.start(key); assert.equal(await b.join('other-' + key), 'ok'); assert.equal(b.plan.items.length, 0); assert.notEqual(a.account.me().user, b.account.me().user);
    const post = async (path, body, token) => { const r = await reply.fetch(reply.url + path, { method: 'POST', headers: { apikey: reply.key, 'content-type': 'application/json', ...(token ? { authorization: 'Bearer ' + token } : {}) }, body: JSON.stringify(body) }), t = await r.text(); return [r.status, t ? JSON.parse(t) : null]; }, mine = a.account.me().at;
    assert.ok([401, 403, 404].includes((await post('/rest/v1/rpc/planner_sync', { since: 0, put: [] }))[0])); assert.ok([401, 403].includes((await post('/rest/v1/rpc/planner_sync', { since: 0, put: [] }, 'x.y.z'))[0]));
    for (const f of ['planner_calendar_open', 'planner_calendar_close']) assert.ok([401, 403, 404].includes((await post('/rest/v1/rpc/' + f, f.endsWith('open') ? { who: a.account.me().user, change: null } : { who: a.account.me().user, result: {} }, mine))[0]), f);
    for (const put of [[['items/x']], [['', 5, 1]], [['items/x', 0, 1]], [['items/x', 'soon', 1]], 'no', Array(501).fill(['items/x', 5, 1])]) assert.equal((await post('/rest/v1/rpc/planner_sync', { since: 0, put }, mine))[1].error, 'refused', JSON.stringify(put).slice(0, 40)); assert.equal((await post('/rest/v1/rpc/planner_sync', { since: -1, put: [] }, mine))[1].error, 'refused');
    assert.equal(await a.eng.look(), true); assert.equal(await new Device(reply).go(), 'off');
  });
  test(name + ': keys run out and are renewed, once for many requests', async () => {
    const { reply, key } = fresh(), a = new Device(reply); await a.start(key); const old = a.box.account.rt; a.box.account.exp = 0; const [x, y] = await Promise.all([a.account.token(), a.account.token()]); assert.equal(x, y); assert.notEqual(a.box.account.rt, old); assert.ok(a.box.account.exp > Date.now());
    a.box.account.at = 'broken.key.here'; a.change(p => p.items.push(item('a', 'Still fine'))); assert.equal(await a.go(), 'ok'); assert.deepEqual(a.st.dirty, {});
    a.box.account.exp = 0; a.on = false; assert.equal(await a.go(), 'offline'); assert.ok(a.box.account); a.on = true; a.box.account.rt = 'nonsense'; assert.equal(await a.go(), 'signin'); assert.equal(a.box.account, null); assert.equal(a.plan.items.length, 1); assert.ok(a.st, 'what waits is kept');
    a.change(p => { p.items[0].title = 'While signed out'; }); assert.equal(await a.go(), 'signin'); await signIn(a.account, key, reply.fetch); assert.equal(await a.go(), 'ok'); const b = new Device(reply); await b.join(key); assert.equal(b.plan.items[0].title, 'While signed out');
  });
  test(name + ': leaving takes the copy and the account away, and the plans stay', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); a.plan.items.push(item('a', 'Stays here')); await a.start(key); await b.join(key); await a.account.leave(); a.eng.end(); assert.equal(a.plan.items.length, 1); assert.equal(a.st, null); assert.equal(b.plan.items.length, 1);
    b.box.account.exp = 0; assert.equal(await b.go(), 'signin'); const c = new Device(reply); await signIn(c.account, key, reply.fetch); assert.equal(await c.eng.look(), false);
  });
  test(name + ': thousands of records come in pages, and children wait for their parents', async () => {
    const { reply, key } = fresh(), a = new Device(reply), b = new Device(reply); for (let i = 0; i < 700; i++) a.plan.items.push(item('i' + String(i).padStart(4, '0'), 'Item ' + i, { repeat: { freq: 'day' }, skip: [], doneOn: { '2027-01-01': 1, '2027-01-02': 1 } })); a.plan.journal['2027-01-01'] = { text: 'x'.repeat(50000), mood: 3 };
    assert.equal(await a.start(key), 'ok'); a.change(p => p.items.forEach(x => { x.title += '!'; })); assert.equal(await a.go(), 'ok'); assert.equal(await b.join(key), 'ok'); same(a.plan, b.plan); assert.deepEqual(b.plan.items.map(x => x.id), a.plan.items.map(x => x.id));
  });
  test(name + ': three devices doing anything at any time end up the same', async () => {
    const { reply, key } = fresh(); let seed = 7; const rnd = n => (seed = (seed * 48271) % 2147483647) % n, d = [new Device(reply), new Device(reply), new Device(reply)]; let id = 0; const pick = l => l[rnd(l.length)], day = () => '2027-01-0' + (1 + rnd(9));
    await d[0].start(key); await d[1].join(key); await d[2].join(key);
    const acts = [p => p.items.push(item('n' + ++id, 'New ' + id, rnd(2) ? { repeat: { freq: 'day' }, skip: [], doneOn: {} } : {})), p => { const x = pick(p.items); if (x) x.title += '.'; }, p => { const x = pick(p.items); if (x && x.repeat) { x.doneOn ??= {}; const k = day(); if (x.doneOn[k]) delete x.doneOn[k]; else x.doneOn[k] = 1; } else if (x) x.done = !x.done; }, p => { if (p.items.length > 4) p.items.splice(rnd(p.items.length), 1); },
      p => { (p.water[day()] ??= []).push({ id: 'w' + ++id, ml: 250 }); }, p => { const k = Object.keys(p.water)[0]; if (k) { p.water[k].pop(); if (!p.water[k].length) delete p.water[k]; } }, p => { (p.journal[day()] ??= { text: '', mood: null }).mood = 1 + rnd(5); }, p => { p.focus.active = rnd(2) ? { start: ++id, length: 5 } : null; }, p => { p.workout.week[rnd(7)] = pick(['rest', 'push']); }];
    for (let i = 0; i < 900; i++) { const x = pick(d); x.change(pick(acts)); if (!rnd(4)) await pick(d).go(); if (!rnd(9)) await Promise.all([d[0].go(), d[1].go(), d[2].go()]); }
    for (let i = 0; i < 2; i++) for (const x of d) assert.equal(await x.go(), 'ok'); same(d[0].plan, d[1].plan); same(d[1].plan, d[2].plan); const e = new Device(reply); await e.join(key); same(e.plan, d[0].plan); assert.ok(d[0].plan.items.length > 5);
  });
}
