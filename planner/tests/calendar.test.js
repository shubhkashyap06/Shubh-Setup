// The plan and Google Calendar: npm test. With CLOUD... and GOOGLE set it also runs against real Supabase servers
import test from 'node:test';
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import { cloud } from './cloud.mjs';
import { fakeGoogle } from './google.mjs';
import { signIn } from './sync.test.js';
import { fromEvent, fromItem, local, mark, moment, readRule, toEvent } from '../supabase/functions/calendar/calendar.js';
const need = createRequire(import.meta.url), R = need('../js/records.js'), S = need('../js/sync.js'), Account = need('../js/account.js'), D = need('../js/dates.js'), copy = x => JSON.parse(JSON.stringify(x));
const ZONE = 'Asia/Kolkata', day = n => D.addDays(local(Date.now(), ZONE).date, n), at = (d, t, z = ZONE) => ({ dateTime: `${d}T${t}:00`, timeZone: z }), plan = () => ({ profile: {}, items: [], water: {}, habits: [], goals: [], focus: { sessions: [], active: null }, journal: {}, workout: { exercises: [], plans: [], week: {}, dates: {}, rests: {}, sessions: [], timer: null } });

test('events and plans say the same thing in both languages', () => {
  const V = [{ title: 'Gym', date: '2027-01-05', time: 1080, dur: 60 }, { title: 'Late', date: '2027-01-05', time: 1430, dur: 45 }, { title: 'Call', date: '2027-01-05', time: 0 }, { title: 'Holiday', date: '2027-01-05' }, { title: 'Trip', date: '2027-01-30', end: '2027-02-02' }, { title: 'नमस्ते 🙂', date: '2027-02-28', time: 5, dur: 1440 },
    ...[{ freq: 'day' }, { freq: 'day', every: 3, until: '2027-02-01' }, { freq: 'week', days: [1, 3, 5] }, { freq: 'week', every: 2, days: [0, 6], until: '2027-03-31' }, { freq: 'month', dom: 31 }, { freq: 'month', dom: 'last' }, { freq: 'month', nth: 1, wd: 2 }, { freq: 'month', nth: -1, wd: 5, every: 2 }, { freq: 'year' }].flatMap(repeat => [{ title: 'Again', date: '2027-01-05', time: 540, dur: 30, repeat }, { title: 'Again', date: '2027-01-05', repeat }])];
  for (const zone of [ZONE, 'America/New_York', 'UTC', 'Pacific/Auckland']) for (const v of V) { const skip = v.repeat ? ['2027-01-12', '2027-01-19'] : [], f = fromItem(v, skip), e = toEvent(f, zone); for (const k of ['start', 'end']) if (e[k].dateTime) e[k].dateTime = new Date(moment(e[k].dateTime.slice(0, 10), +e[k].dateTime.slice(11, 13) * 60 + +e[k].dateTime.slice(14, 16), zone)).toISOString(); assert.equal(mark(fromEvent({ summary: e.summary, start: e.start, end: e.end, recurrence: e.recurrence }, zone)), mark(f), zone + ' ' + JSON.stringify(v)); }
});
test('events from other time zones land on the right day', () => {
  const e = { summary: 'Team', start: { dateTime: '2027-01-05T20:00:00-05:00', timeZone: 'America/New_York' }, end: { dateTime: '2027-01-05T21:30:00-05:00', timeZone: 'America/New_York' }, recurrence: ['EXDATE;TZID=America/New_York:20270112T200000', 'RRULE:FREQ=WEEKLY;UNTIL=20270203T045959Z;BYDAY=TU'] }, f = fromEvent(e, ZONE);
  assert.deepEqual([f.date, f.time, f.dur], ['2027-01-06', 390, 90]); assert.deepEqual(f.repeat, { freq: 'week', days: [3], until: '2027-02-03' }); assert.deepEqual(f.skip, ['2027-01-13']);
  assert.deepEqual(fromEvent({ start: { date: '2027-01-05' }, end: { date: '2027-01-08' } }, ZONE).end, '2027-01-07'); assert.equal(fromEvent({ status: 'confirmed' }, ZONE), null);
  assert.deepEqual(local(moment('2027-03-28', 90, 'Europe/London'), 'Europe/London'), { date: '2027-03-28', time: 150 }); assert.equal(readRule('RRULE:FREQ=HOURLY', '2027-01-05', ZONE), null); assert.equal(readRule('FREQ=DAILY;COUNT=5', '2027-01-05', ZONE).until, '2027-01-09'); assert.equal(readRule('FREQ=WEEKLY;COUNT=4;BYDAY=MO,WE', '2027-01-04', ZONE).until, '2027-01-13');
});

const mem = fakeGoogle(), places = { memory: () => ({ c: cloud({ google: mem }), g: async (name, ...a) => structuredClone(await mem[name](...a) ?? null) }) }, real = process.env.CLOUD; let person = 0;
if (real) places.supabase = () => ({ c: { config: { url: real, key: process.env.CLOUD_KEY, provider: process.env.CLOUD_PROVIDER }, fetch, url: real }, g: async (name, ...a) => { const r = await fetch(process.env.GOOGLE, { method: 'POST', body: `g[${JSON.stringify(name)}](...${JSON.stringify(a)})` }); return r.json(); } });
class Desk { // a planner that is signed in, and the person's Google Calendar
  constructor({ c, g }) { this.c = c; this.g = g; this.plan = plan(); this.box = {}; this.st = null; this.account = Account.create({ config: Account.good(c.config), read: k => this.box[k] && copy(this.box[k]), write: (k, v) => { this.box[k] = v && copy(v); }, go: u => this.account.opened(u), fetch: c.fetch });
    this.eng = S.create({ state: () => this.st && copy(this.st), save: s => { this.st = s && copy(s); }, plan: () => this.plan, take: f => f(this.plan), call: this.account.sync }); }
  async open(connect = true) { await this.g('reset'); const who = `cal${++person}-${process.pid}@example.com`; await signIn(this.account, who, this.c.fetch); await this.eng.begin(this.account.me().user, true); if (connect) await this.connect(); return this; }
  async connect() { const r = await signIn(this.account, this.account.me().email, this.c.fetch, true); assert.ok(r.calendar); await this.account.calendar({ token: r.calendar, zone: ZONE }); await this.eng.now(); }
  change(f) { f(this.plan); this.eng.noted(this.plan); }
  async sync() { await this.eng.now(); const r = await this.account.calendar({}); await this.eng.now(); return r; }
  item(title) { return this.plan.items.find(x => x.title === title); }
  async event(title, cal) { return (await this.g('list', cal || await this.g('own'))).find(e => e.summary === title); }
}
const item = (title, more) => ({ id: 'p' + Math.random().toString(36).slice(2, 10), title, date: day(1), time: 1080, dur: 60, done: false, ...more });

for (const [name, make] of Object.entries(places)) {
  test(name + ': connecting brings events into the plan and plans into a calendar of their own', async () => {
    const d = await new Desk(make()).open(false), { g } = d; await g('add', 'primary', { summary: 'Lecture', start: at(day(2), '10:00'), end: at(day(2), '11:30'), location: 'Room 12' }); await g('add', 'primary', { summary: 'Fest', start: { date: day(3) }, end: { date: day(5) } }); await g('add', 'primary', { summary: 'Long ago', start: at(day(-90), '10:00'), end: at(day(-90), '11:00') });
    await g('add', 'primary', { summary: 'Asha', eventType: 'birthday', start: { date: day(3) }, end: { date: day(4) }, recurrence: ['RRULE:FREQ=YEARLY'] }); await g('add', 'primary', { summary: 'No thanks', attendees: [{ self: true, responseStatus: 'declined' }], start: at(day(2), '10:00'), end: at(day(2), '11:00') });
    d.plan.items.push(item('Gym', { repeat: { freq: 'week', days: [1, 3, 5] }, skip: [], doneOn: {} }), item('Call home', { dur: null, note: 'Ask about the trip' }), item('Buy milk', { time: null, dur: null }), item('Someday', { date: null, time: null }), item('Yesterday', { date: day(-1) }), item('From a file', { cal: 1 })); d.eng.reread(d.plan); d.st = null; await d.eng.begin(d.account.me().user, true);
    await d.connect(); assert.deepEqual(d.plan.items.map(x => x.title).sort(), ['Buy milk', 'Call home', 'Fest', 'From a file', 'Gym', 'Lecture', 'Someday', 'Yesterday']);
    const l = d.item('Lecture'), f = d.item('Fest'); assert.deepEqual([l.date, l.time, l.dur, l.cal, l.note], [day(2), 600, 90, 1, 'Room 12']); assert.deepEqual([f.date, f.end, f.time ?? null], [day(3), day(4), null]);
    const own = await g('list', await g('own')); assert.deepEqual(own.map(e => e.summary).sort(), ['Call home', 'Gym']); const gym = own.find(e => e.summary === 'Gym'), call = own.find(e => e.summary === 'Call home'); assert.deepEqual(gym.recurrence, ['RRULE:FREQ=WEEKLY;BYDAY=MO,WE,FR']); assert.equal(gym.start.dateTime, `${day(1)}T18:00:00+05:30`); assert.equal(gym.end.dateTime, `${day(1)}T19:00:00+05:30`); assert.equal(call.end.dateTime, `${day(1)}T18:30:00+05:30`); assert.equal(call.description, 'Ask about the trip'); assert.deepEqual(gym.reminders.overrides, []);
    assert.ok((await g('list', 'primary')).every(e => !['Gym', 'Call home'].includes(e.summary)), 'the main calendar is left alone'); await g('writes'); for (let i = 0; i < 3; i++) assert.equal((await d.sync()).changes, 0); assert.deepEqual(await g('writes'), [], 'and then nothing more is sent'); assert.ok(d.st.cal.ran); assert.equal(d.st.cal.problem, undefined);
  });
  test(name + ': changes go both ways', async () => {
    const d = await new Desk(make()).open(false), { g } = d; const lec = await g('add', 'primary', { summary: 'Lecture', start: at(day(2), '10:00'), end: at(day(2), '11:30') }), week = await g('add', 'primary', { summary: 'Standup', start: at(day(-8), '09:00'), end: at(day(-8), '09:15'), recurrence: ['RRULE:FREQ=DAILY'] }); d.change(p => p.items.push(item('Gym', { repeat: { freq: 'day' }, skip: [], doneOn: {} }), item('Dentist'))); await d.eng.now(); await d.connect(); await g('writes');
    d.change(() => { Object.assign(d.item('Dentist'), { time: 990 }); d.item('Gym').doneOn = { [day(0)]: 1 }; d.item('Gym').title = 'Gym with Sam'; }); await d.sync(); assert.equal((await d.event('Dentist')).start.dateTime, `${day(1)}T16:30:00+05:30`); assert.ok(await d.event('Gym with Sam')); assert.equal((await g('writes')).length, 2);
    const own = await g('own'), gym = await d.event('Gym with Sam'), den = await d.event('Dentist'); await g('change', own, gym.id, { start: at(day(1), '19:00'), end: at(day(1), '20:30') }); await g('change', own, den.id, { summary: 'Dentist, Dr Rao' }); await g('change', 'primary', lec.id, { start: at(day(4), '14:00'), end: at(day(4), '15:30') }); await d.sync();
    const it = d.item('Gym with Sam'); assert.deepEqual([it.time, it.dur, it.doneOn[day(0)], it.repeat.freq], [1140, 90, 1, 'day']); assert.ok(d.item('Dentist, Dr Rao')); assert.deepEqual([d.item('Lecture').date, d.item('Lecture').time], [day(4), 840]); assert.deepEqual(await g('writes'), []);
    d.change(() => { Object.assign(d.item('Lecture'), { time: 900, title: 'Lecture 7' }); Object.assign(d.item('Standup'), { time: 555 }); }); await d.sync(); const e = await d.event('Lecture 7', 'primary'), s = await d.event('Standup', 'primary'); assert.deepEqual([e.start.dateTime, e.end.dateTime], [`${day(4)}T15:00:00+05:30`, `${day(4)}T16:30:00+05:30`]); assert.deepEqual([s.start.dateTime, s.end.dateTime, s.recurrence], [`${day(-8)}T09:15:00+05:30`, `${day(-8)}T09:30:00+05:30`, ['RRULE:FREQ=DAILY']]); assert.equal((await d.sync()).changes, 0); await g('writes'); await d.sync(); assert.deepEqual(await g('writes'), []); assert.ok(week);
    d.change(() => { const x = d.item('Dentist, Dr Rao'); x.time = null; x.dur = null; }); await d.sync(); assert.equal(await d.event('Dentist, Dr Rao'), undefined, 'without a time it leaves the calendar'); assert.ok(d.item('Dentist, Dr Rao'));
  });
  test(name + ': deleting', async () => {
    const d = await new Desk(make()).open(false), { g } = d, a = await g('add', 'primary', { summary: 'Goes in Google', start: at(day(2), '10:00'), end: at(day(2), '11:00') }), b = await g('add', 'primary', { summary: 'Hidden here', start: at(day(2), '12:00'), end: at(day(2), '13:00') }); d.change(p => p.items.push(item('Plan A', { repeat: { freq: 'day' }, skip: [day(3)], doneOn: { [day(0)]: 1 } }), item('Plan B'))); await d.eng.now(); await d.connect();
    const own = await g('own'), pa = await d.event('Plan A'); await g('cancel', 'primary', a.id); await g('cancel', own, pa.id); d.change(p => { p.items = p.items.filter(x => !['Hidden here', 'Plan B'].includes(x.title)); }); await d.sync(); assert.deepEqual(d.plan.items, []); assert.deepEqual(await g('list', own), []); assert.deepEqual((await g('list', 'primary')).map(e => e.summary), ['Hidden here'], 'never deleted in the main calendar');
    await g('change', 'primary', b.id, { summary: 'Hidden here, moved' }); await d.sync(); await g('set', { expired: true }); await d.sync(); await d.sync(); assert.deepEqual(d.plan.items, [], 'and it does not come back'); await d.connect(); assert.deepEqual(d.plan.items, []);
  });
  test(name + ': one day of a repeating event', async () => {
    const d = await new Desk(make()).open(false), { g } = d, m = await g('add', 'primary', { summary: 'Class', start: at(day(0), '09:00'), end: at(day(0), '10:00'), recurrence: ['RRULE:FREQ=DAILY'] }); d.change(p => p.items.push(item('Run', { date: day(0), repeat: { freq: 'day' }, skip: [], doneOn: {} }))); await d.eng.now(); await d.connect();
    await g('day', 'primary', m.id, at(day(2), '09:00'), null); await g('day', 'primary', m.id, at(day(3), '09:00'), { start: at(day(3), '15:00'), end: at(day(3), '16:00') }); const run = await d.event('Run'); await g('day', await g('own'), run.id, at(day(4), '18:00'), { start: at(day(4), '20:00'), end: at(day(4), '21:00') }); await d.sync();
    const c = d.plan.items.filter(x => x.title === 'Class'), series = c.find(x => x.repeat), one = c.find(x => !x.repeat); assert.deepEqual([...series.skip].sort(), [day(2), day(3)]); assert.deepEqual([one.date, one.time], [day(3), 900]); assert.deepEqual(d.plan.items.filter(x => x.title === 'Run').map(x => [!!x.repeat, x.time]).sort(), [[false, 1200], [true, 1080]]);
    await g('writes'); await d.sync(); assert.deepEqual(await g('writes'), [], 'nothing goes back'); d.change(() => { const x = d.plan.items.find(y => y.title === 'Run' && y.repeat); x.skip.push(day(6)); }); await d.sync(); const e = (await g('list', await g('own'))).find(x => x.recurrence?.length); assert.deepEqual(e.recurrence[1], `EXDATE;TZID=Asia/Kolkata:${day(6).replace(/-/g, '')}T180000`, 'only the day skipped here'); assert.equal((await d.sync()).changes, 0);
  });
  test(name + ': changed on both sides, the newer one stays', async () => {
    const d = await new Desk(make()).open(false), { g } = d; d.change(p => p.items.push(item('One'), item('Two'))); await d.eng.now(); await d.connect(); const own = await g('own'), one = await d.event('One'), two = await d.event('Two');
    await g('change', own, one.id, { summary: 'One from Google' }); await new Promise(r => setTimeout(r, 30)); d.change(() => { d.item('One').title = 'One from here'; d.item('Two').title = 'Two from here'; }); await d.eng.now(); await new Promise(r => setTimeout(r, 30)); await g('change', own, two.id, { summary: 'Two from Google' }); await d.sync();
    assert.deepEqual(d.plan.items.map(x => x.title).sort(), ['One from here', 'Two from Google']); assert.deepEqual((await g('list', own)).map(e => e.summary).sort(), ['One from here', 'Two from Google']);
  });
  test(name + ': what Google can answer', async () => {
    const d = await new Desk(make()).open(false), { g } = d; for (let i = 0; i < 7; i++) await g('add', 'primary', { summary: 'E' + i, start: at(day(2), '1' + i + ':00'), end: at(day(2), '1' + i + ':30') }); await g('set', { page: 2 }); d.change(p => p.items.push(item('Mine'))); await d.eng.now(); await d.connect(); assert.equal(d.plan.items.length, 8);
    const e = await d.event('E3', 'primary'); await g('cancel', 'primary', e.id); await g('set', { expired: true }); await d.sync(); assert.equal(d.item('E3'), undefined, 'found out from the whole list'); assert.equal(d.plan.items.length, 7);
    await g('forbid', true); d.change(() => { d.item('E4').title = 'Not mine to change'; }); await d.sync(); assert.ok(d.item('E4'), 'shown as it is in Google'); await g('forbid', false);
    await g('drop', await g('own')); await d.sync(); await d.sync(); assert.equal(d.st.cal.problem, 'gone'); assert.equal(await g('own'), null, 'a deleted calendar is not made again'); assert.ok(d.item('Mine')); await d.connect(); assert.ok(await d.event('Mine')); assert.equal(d.st.cal.problem, undefined);
    await g('set', { denied: true }); await assert.rejects(d.account.calendar({}), { word: 'signin' }); await d.eng.now(); assert.equal(d.st.cal.problem, 'signin'); assert.equal(d.plan.items.length, 7); await g('set', { denied: false }); await d.connect(); assert.equal(d.st.cal.problem, undefined); assert.equal(d.plan.items.length, 7);
  });
  test(name + ': plans without a time only when wanted, and calendar files are not doubled', async () => {
    const d = await new Desk(make()).open(false), { g } = d, e = await g('add', 'primary', { summary: 'Exam', start: at(day(9), '10:00'), end: at(day(9), '13:00') }); d.change(p => p.items.push(item('Exam', { date: day(9), time: 600, dur: 180, cal: 1, uid: e.iCalUID }), item('Buy milk', { time: null, dur: null }), item('Trip', { time: null, dur: null, end: day(4) }))); await d.eng.now(); await d.connect();
    assert.equal(d.plan.items.filter(x => x.title === 'Exam').length, 1); assert.equal(await g('own'), null); await d.account.calendar({ days: true }); await d.eng.now(); assert.equal(d.st.cal.days, true); const own = await g('list', await g('own')); assert.deepEqual(own.map(x => [x.summary, x.start.date, x.end.date]).sort(), [['Buy milk', day(1), day(2)], ['Trip', day(1), day(5)]]);
    await d.account.calendar({ days: false }); assert.deepEqual(await g('list', await g('own')), []); await d.eng.now(); assert.equal(d.plan.items.length, 3);
  });
  test(name + ': stopping puts both sides back', async () => {
    const d = await new Desk(make()).open(false), { g } = d; await g('add', 'primary', { summary: 'Lecture', start: at(day(2), '10:00'), end: at(day(2), '11:30') }); d.change(p => p.items.push(item('Gym'))); await d.eng.now(); await d.connect(); assert.equal(d.plan.items.length, 2); await d.account.calendar({ leave: true }); await d.eng.now(); assert.deepEqual(d.plan.items.map(x => x.title), ['Gym']); assert.equal(await g('own'), null); assert.equal((await g('list', 'primary')).length, 1); assert.equal(d.st.cal, null); assert.equal((await d.account.calendar({})).changes, 0);
  });
  test(name + ': anything at any time on both sides ends up the same', async () => {
    const d = await new Desk(make()).open(false), { g } = d; let seed = 11, n = 0; const rnd = k => (seed = (seed * 48271) % 2147483647) % k, pick = l => l[rnd(l.length)], hh = () => String(8 + rnd(10)).padStart(2, '0'); await d.connect(); d.change(p => p.items.push(item('Start'))); await d.sync(); const hidden = new Set();
    for (let i = 0; i < (name === 'memory' ? 400 : 120); i++) {
      const own = await g('own'), k = rnd(9), mine = d.plan.items.filter(x => !x.cal), theirs = d.plan.items.filter(x => x.cal), h = hh(), dd = day(1 + rnd(20));
      if (k === 0) d.change(p => p.items.push(item('P' + ++n, { date: dd, time: 480 + 15 * rnd(40), dur: rnd(2) ? null : 45, ...(rnd(3) ? {} : { repeat: { freq: 'week', days: [rnd(7)] }, skip: [], doneOn: {} }) })));
      if (k === 1) { const s = await g('list', 'primary'); if (s.length < 9 || rnd(2)) await g('add', 'primary', { summary: 'G' + ++n, start: at(dd, h + ':00'), end: at(dd, h + ':30') }); else await g('cancel', 'primary', pick(s).id); }
      if (k === 2 && mine.length) d.change(() => { const x = pick(mine); x.title += '.'; if (rnd(2)) x.time = 480 + 15 * rnd(40); });
      if (k === 3 && theirs.length) d.change(() => { pick(theirs).title += '-'; });
      if (k === 4) { const l = await g('list', own); if (l.length) { const e = pick(l); await g('change', own, e.id, e.recurrence?.length ? { summary: e.summary + '+' } : { summary: e.summary + '+', start: at(dd, h + ':00'), end: at(dd, h + ':45') }); } }
      if (k === 5) { const l = await g('list', 'primary'); if (l.length) await g('change', 'primary', pick(l).id, { start: at(dd, h + ':00'), end: at(dd, h + ':30') }); }
      if (k === 6 && mine.length > 5) d.change(p => { const x = pick(mine); p.items = p.items.filter(y => y !== x); });
      if (k === 7 && theirs.length > 5) d.change(p => { const x = pick(theirs); hidden.add(x.id); p.items = p.items.filter(y => y !== x); });
      if (k === 8) { const l = await g('list', own); if (l.length > 5) await g('cancel', own, pick(l).id); }
      if (!rnd(3)) await d.sync(); await new Promise(r => setTimeout(r, 2));
    }
    for (let i = 0; i < 3; i++) await d.sync(); await g('writes'); assert.equal((await d.sync()).changes, 0); assert.deepEqual(await g('writes'), []);
    const show = e => { const f = fromEvent(e, ZONE); return [f.title, f.date, f.time, f.dur || 30].join(' '); }, here = x => [x.title, x.date, x.time, x.dur || 30].join(' '), own = await g('own'); assert.deepEqual((await g('list', own)).map(show).sort(), d.plan.items.filter(x => !x.cal).map(here).sort()); const main = (await g('list', 'primary')).map(show).sort(), cal = d.plan.items.filter(x => x.cal).map(here).sort(); for (const x of cal) assert.ok(main.includes(x), x); assert.ok(main.length - cal.length <= hidden.size); assert.ok(d.plan.items.length > 8);
  });
}
