// The laptop's own sync (src/sync.cpp) and the web planner's on the same plan. tests/sync.sh builds and runs it under Wine
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import { createRequire } from 'node:module';
import { signIn } from './sync.test.js';
const need = createRequire(import.meta.url), R = need('../js/records.js'), S = need('../js/sync.js'), Account = need('../js/account.js'), copy = x => JSON.parse(JSON.stringify(x)), E = process.env, wait = ms => new Promise(r => setTimeout(r, ms)), WHO = E.WHO;
const blank = () => ({ profile: {}, items: [], water: {}, habits: [], goals: [], focus: { sessions: [], active: null }, journal: {}, workout: { exercises: [], plans: [], week: {}, dates: {}, rests: {}, sessions: [], timer: null } }), texts = p => R.texts(R.cut(p)), item = (id, title, more) => ({ id, title, date: '2027-01-05', time: 540, dur: null, done: false, ...more });
class Web { constructor() { this.plan = blank(); this.st = null; this.box = {}; this.account = Account.create({ config: { url: E.CLOUD, key: E.CLOUD_KEY, provider: E.CLOUD_PROVIDER }, read: k => this.box[k] && copy(this.box[k]), write: (k, v) => { this.box[k] = v && copy(v); }, go: u => this.account.opened(u) }); this.eng = S.create({ state: () => this.st && copy(this.st), save: s => { this.st = s && copy(s); }, plan: () => this.plan, take: (f, clean) => { if (clean) this.plan = blank(); f(this.plan); }, call: this.account.sync }); } change(f) { f(this.plan); this.eng.noted(this.plan); } async start(mine) { await signIn(this.account, WHO, fetch); return this.eng.begin(this.account.me().user, mine); } }
class Laptop { constructor() { this.p = spawn('wine', [E.LAPTOP], { stdio: ['pipe', 'pipe', 'ignore'] }); this.l = []; createInterface({ input: this.p.stdout }).on('line', x => this.l.shift()?.(x)); } say(...w) { return new Promise(r => { this.l.push(r); this.p.stdin.write(w.join(' ') + '\n'); }); } async info() { return JSON.parse(await this.say('info')); } async plan() { return JSON.parse(await this.say('plan')); } async until(f, s = 20) { for (let i = 0; i < s * 10; i++) { const x = await this.info(); if (f(x)) return x; await wait(100); } assert.fail('waited too long: ' + JSON.stringify(await this.info())); } }

test('the laptop and the web', { skip: !E.LAPTOP, timeout: 280000 }, async t => {
  const a = new Laptop(), w = new Web(), same = async why => assert.deepEqual(texts(await a.plan()), texts(w.plan), why); let n = 0;
  await t.test('signs in through the browser, and asks only when both sides have plans', async () => {
    w.plan.items.push(item('w1', 'From the web "quoted" / नमस्ते 🙂')); w.plan.profile = { name: 'Shubh', glass: { ml: 250, oz: 8.5 } }; assert.equal(await w.start(true), 'ok'); await a.say('cloud', JSON.stringify({ url: E.CLOUD, key: E.CLOUD_KEY, provider: E.CLOUD_PROVIDER })); await a.say('act 0'); assert.equal((await a.info()).on, false);
    await a.say('say {"signin":true}'); const i = await a.until(x => x.ask); assert.equal(i.email, WHO); assert.equal(i.on, false); await a.say('say {"mine":true}'); const j = await a.until(x => x.on && x.last && x.word === 'ok' && !x.waiting); assert.equal(j.ask, false); await w.eng.now(); await same('both sides together'); assert.equal(w.plan.items.length, 2);
  });
  await t.test('changes on both sides', async () => {
    w.change(p => { p.items.find(x => x.id === 'w1').title = 'Changed on the web'; p.habits.push({ id: 'h/1', name: 'Read', days: [], created: '2027-01-01', log: { '2027-01-05': 1 } }); }); await w.eng.now(); await a.say('act 4'); const i = JSON.parse(await a.say('go')); assert.equal(i.word, 'ok'); assert.equal(i.waiting, 0); await w.eng.now(); await same(); assert.equal(w.plan.profile.glass.oz, 8.5);
  });
  await t.test('the planner page and the phone at the same moment', async () => {
    const page = await a.plan(), wrap = d => JSON.stringify({ app: 'ambitious-planner', v: 1, data: d }); await a.say('know', wrap(page)); w.change(p => { p.items.push(item('w2', 'Came in between')); p.items[0].time = 600; }); await w.eng.now(); await a.say('go');
    const mine = copy(page); mine.items[1].title = 'Typed in the page'; assert.equal(await a.say('take', wrap(mine)), 'mixed'); await a.say('go'); await w.eng.now(); await same(); assert.deepEqual(w.plan.items.map(x => x.title).sort(), ['Came in between', 'Changed on the web', 'Typed in the page']); assert.equal(w.plan.items.find(x => x.id === 'w1').time, 600);
    await a.say('know', wrap(await a.plan())); const next = await a.plan(); next.items.pop(); assert.equal(await a.say('take', wrap(next)), 'ok'); await a.say('go'); await w.eng.now(); await same(); assert.equal(w.plan.items.length, 2);
  });
  await t.test('a file that somebody else wrote', async () => {
    const was = await a.plan(); was.items.push(item('x9', 'Put back from a backup')); was.items[0].title = 'Older words'; await a.say('write', JSON.stringify({ app: 'ambitious-planner', v: 1, data: was })); await a.say('go'); await a.say('act 4'); await a.say('go'); await a.say('go'); await w.eng.now(); await same(); assert.ok(w.plan.items.some(x => x.id === 'x9')); assert.ok(w.plan.items.some(x => x.title === 'Older words'));
  });
  await t.test('a file that another program holds, or that is no plan any more', async () => {
    await a.say('act 0'); w.change(p => { p.items[0].note = 'While it was held'; }); await w.eng.now(); const all = w.plan.items.length; await a.say('hold 4000'); await a.say('go'); const i = await a.until(x => x.word === 'file', 3); assert.ok(i.waiting > 0); await w.eng.now(); assert.equal(w.plan.items.length, all, 'nothing is lost');
    await wait(3500); await a.say('go'); await a.until(x => x.word === 'ok' && !x.waiting); await w.eng.now(); await same('goes on afterwards'); assert.equal(w.plan.items.length, all + 1); await a.say('write', '{"app": "ambitious-planner", oops'); await a.say('go'); await a.say('go'); await same('everything comes back'); await w.eng.now(); await same(); assert.equal(w.plan.items.length, all + 1);
  });
  await t.test('a page that knew no file yet takes nothing away', async () => {
    const had = (await a.plan()).items.length, page = { ...blank(), items: [item('p1', 'First words in the page')] }; await a.say('forget'); assert.equal(await a.say('take', JSON.stringify({ app: 'ambitious-planner', v: 1, data: page })), 'mixed'); assert.equal((await a.plan()).items.length, had + 1); await a.say('go'); await w.eng.now(); await same();
  });
  await t.test('anything at any time ends up the same', async () => {
    let seed = 3; const rnd = k => (seed = (seed * 48271) % 2147483647) % k, pick = l => l[rnd(l.length)], day = () => '2027-01-0' + (1 + rnd(9));
    const acts = [p => p.items.push(item('n' + ++n, 'Web ' + n)), p => p.items.push(item('n' + ++n, 'Web daily ' + n, { repeat: { freq: 'day' }, skip: [], doneOn: {} })), p => { const x = pick(p.items); if (x) x.title += '+'; }, p => { const x = pick(p.items); if (x?.repeat) { (x.doneOn ??= {})[day()] = 1; } else if (x) x.done = !x.done; }, p => (p.water[day()] ??= []).push({ id: 'w' + ++n, ml: 200 }), p => { (p.journal[day()] ??= { text: '', mood: null }).text += 'नमस्ते "x" / % '; }, p => { p.workout.week[rnd(7)] = pick(['rest', 'push']); }, p => { if (p.items.length > 5) p.items.splice(rnd(p.items.length), 1); }, p => { const x = pick(p.items); if (x) x.checks = [{ id: 'c' + ++n, text: 'Step', done: false }]; }];
    for (let i = 0; i < 260; i++) { if (rnd(2)) await a.say('act', i); else w.change(pick(acts)); if (!rnd(4)) await a.say('go'); if (!rnd(4)) await w.eng.now(); } for (let i = 0; i < 2; i++) { assert.equal(JSON.parse(await a.say('go')).word, 'ok'); assert.equal(await w.eng.now(), 'ok'); } await a.say('go'); await same(); assert.ok(w.plan.items.length > 5);
  });
  await t.test('looks by itself while it is on the screen, and sends at once', async () => {
    await a.say('watch 1'); await a.until(x => x.word === 'ok'); w.change(p => p.items.push(item('soon', 'Shows by itself'))); await w.eng.now(); for (let i = 0; i < 120 && !(await a.plan()).items.some(x => x.id === 'soon'); i++) await wait(100); assert.ok((await a.plan()).items.some(x => x.id === 'soon')); await a.say('act 4'); await wait(300); await a.until(x => !x.waiting && x.word === 'ok'); await wait(100); await w.eng.now(); await same();
  });
  await t.test('Google Calendar', { skip: !E.GOOGLE }, async () => {
    const g = async c => (await fetch(E.GOOGLE, { method: 'POST', body: c })).json(); await g('g.reset()'); await g(`(()=>{const d=n=>new Date(Date.now()+n*864e5+198e5).toISOString().slice(0,10); g.add('primary',{summary:'Lab',start:{dateTime:d(1)+'T14:00:00',timeZone:'Asia/Kolkata'},end:{dateTime:d(1)+'T15:30:00',timeZone:'Asia/Kolkata'}}); return 1})()`);
    await a.say('say {"calendar":"connect","zone":"Asia/Kolkata"}'); const i = await a.until(x => x.cal && x.cal.ran && !x.calbusy && x.word === 'ok'); assert.equal(i.cal.problem, undefined); const lab = (await a.plan()).items.find(x => x.title === 'Lab'); assert.equal(lab.time, 840); assert.ok((await g('g.list(g.own()).length')) > 0); await a.say('say {"calendar":"leave"}'); await a.until(x => !x.cal && !x.calbusy && x.word === 'ok'); await wait(500); assert.ok(!(await a.plan()).items.some(x => x.title === 'Lab'));
  });
  await t.test('signing out, and in again', async () => {
    const before = (await a.plan()).items.length; await a.say('say {"out":true}'); await a.until(x => !x.on && !x.email); assert.equal((await a.plan()).items.length, before); await a.say('act 0'); await a.say('say {"signin":true}'); await a.until(x => x.ask); await a.say('say {"mine":false}'); await a.until(x => x.on && x.last && x.word === 'ok'); await w.eng.now(); await same('only the synced plans');
    await a.say('say {"leave":true}'); await a.until(x => !x.on && !x.email); assert.match(await w.eng.now(), /^(ok|signin)$/); if (w.box.account) w.box.account.exp = 0; assert.equal(await w.eng.now(), 'signin'); await a.say('end');
  });
});
