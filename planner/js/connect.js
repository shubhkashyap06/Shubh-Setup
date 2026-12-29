/* Your other devices and Google Calendar: signing in, when to sync, the two pages for them in Settings, and what a hosted planner
   can do as an app (install, shortcuts, sharing into it, working offline). Signing in is account.js, the sync itself sync.js.
   Inside Shubh Setup or the Android app both happen in the app around the page (host.js); this file then only shows it. */
(function () {
  'use strict';
  var WP = window.WP, A = WP.app, h = A.h, icon = A.icon, S = WP.store, host = WP.host, KEY = 'ambitiousPlanner.v2.', BEFORE = 'ambitiousPlanner.v2.before';
  var GET = { android: 'https://github.com/shubhkashyap06/Shubh-Setup/raw/main/dist/ShubhPlanner.apk', windows: 'https://github.com/shubhkashyap06/Shubh-Setup', how: 'https://github.com/shubhkashyap06/Shubh-Setup/tree/main/planner#sync' };
  var here = location.origin + location.pathname.replace(/[^/]*$/, ''), online = /^https?:$/.test(location.protocol) && !host;
  var acc = null, setUp = null, eng = null, soon = 0, last = 0, fails = 0, lively = 0, word = '', open = '', words = '', asking = false, cal = { due: 0, tried: 0, busy: false, word: '' };
  function read(k) { try { return JSON.parse(localStorage.getItem(KEY + k) || 'null'); } catch (e) { return null; } }
  function write(k, v) { try { if (v == null) localStorage.removeItem(KEY + k); else localStorage.setItem(KEY + k, JSON.stringify(v)); } catch (e) { } }
  function state() { return read('cloud'); }
  function info() {
    if (host) return host.sync;
    var s = eng ? state() : null, a = read('account'); return { on: !!s, email: a ? a.email : '', word: s && !a ? 'signin' : word, last: s ? s.last : 0, waiting: s ? Object.keys(s.dirty).length : 0, cal: s ? s.cal : null, ask: asking };
  }

  /* ---- which Supabase project it is: config.json next to the page. In an app without one, the planner's website is asked ---- */
  var ready = (online || host ? fetch('config.json').then(function (r) { return r.json(); }).catch(function () { return null; }) : Promise.resolve(null)).then(function (c) {
    var g = WP.account.good(c) || (host && WP.account.good(read('site'))); setUp = !!g; if (host && g) host.tell('cloud', { url: g.url, key: g.key, provider: g.provider });
    if (g && online && window.crypto && crypto.subtle) acc = WP.account.create({ config: g, read: read, write: write, go: function (u) { location.href = u; }, alone: navigator.locks ? function (fn) { return navigator.locks.request('shubh-planner-account', fn); } : null });
    return acc;
  });
  function atSite(address) { /* planner.example -> its config.json */
    var u; try { u = new URL(/^https?:/.test(address.trim()) ? address.trim() : 'https://' + address.trim()); } catch (e) { words = 'That is not a web address.'; draw(); return; }
    words = ''; open = 'busy'; draw();
    fetch(u.href.replace(/[?#].*$/, '').replace(/[^/]*$/, '') + 'config.json').then(function (r) { return r.json(); }).then(function (c) { var g = WP.account.good(c); if (!g) throw 0; write('site', Object.assign(g, { site: u.origin + '/' })); setUp = true; host.tell('cloud', { url: g.url, key: g.key, provider: g.provider }); open = ''; draw(); })
      .catch(function () { open = ''; words = 'No planner with sync was found there.'; draw(); });
  }

  /* ---- when to sync: at once after a change and when the planner comes to the screen, now and then while it is there ---- */
  function run() { clearTimeout(soon); soon = 0; if (!eng || !state() || !read('account')) return Promise.resolve('off'); last = Date.now(); return eng.now().then(function (w) { fails = w === 'ok' ? 0 : fails + 1; return w; }); }
  function push(ms) { if (!soon) soon = setTimeout(run, ms); }
  if (online && window.crypto && crypto.subtle) {
    eng = WP.syncer.create({
      state: state, save: function (s) { write('cloud', s); }, plan: S.get, take: function (fn, clean) { lively = Date.now(); if (clean) keepOld(); S.take(fn, clean); },
      call: function (since, put) { return ready.then(function (a) { if (!a) throw Object.assign(new Error('setup'), { word: 'setup' }); return a.sync(since, put); }); },
      alone: navigator.locks ? function (fn) { return navigator.locks.request('shubh-planner-sync', fn); } : null,
      sent: function (names) { if (names.some(function (n) { return n.slice(0, 6) === 'items/'; })) cal.due = Date.now() + 3000; },
      show: function (w) { if (w !== word) { word = w; draw(); } }
    });
    S.watch.noted = function (plan) { if (eng.noted(plan)) { lively = Date.now(); push(600); } };
    S.watch.reread = eng.reread;
    setInterval(function () {
      var s = document.hidden ? null : state(), now = Date.now(); if (!s) return; var gap = fails ? Math.min(3e5, 5e3 * Math.pow(2, fails)) : now - lively < 12e4 ? 8e3 : 25e3; if (now - last > gap) run();
      if (s.cal && !cal.busy && !fails && word === 'ok' && !/signin|setup/.test(s.cal.problem || '') && now - cal.tried > 1e4 && ((cal.due && now > cal.due) || now - Math.max(s.cal.ran || 0, cal.tried) > 3e5)) calendar({});
    }, 2000);
    document.addEventListener('visibilitychange', function () { var s = state(); if (!s) return; if (!document.hidden || Object.keys(s.dirty).length) run(); });
    window.addEventListener('online', function () { fails = 0; run(); });
    window.addEventListener('storage', function (e) { if (e.key === KEY + 'cloud' || e.key === KEY + 'account') draw(); });
  }
  function zone() { try { return Intl.DateTimeFormat().resolvedOptions().timeZone || 'UTC'; } catch (e) { return 'UTC'; } }
  /* the calendar function works on the server; afterwards its changes come like those of any other device */
  function calendar(body) {
    if (host) { host.tell('sync', { calendar: body.leave ? 'leave' : body.days === true ? 'days' : body.days === false ? 'nodays' : 'now', zone: zone() }); return Promise.resolve(); }
    cal.busy = true; cal.due = 0; cal.tried = Date.now(); cal.word = ''; draw(); return acc.calendar(Object.assign({ zone: zone() }, body)).then(function () { return run(); }, function (e) { cal.word = e.word || 'server'; return run(); }).then(function () { cal.busy = false; draw(); });
  }
  if (host) host.onsync = draw;
  function draw() { if (A.ui.view === 'settings' && !A.$('app').hidden) A.render(); if (A.$('sheet').open && A.$('sheet')._kind === 'join') askSheet(); }
  setInterval(function () { if (A.ui.view === 'settings' && !document.hidden && info().on) draw(); }, 20000);

  /* ---- words ---- */
  function ago(t) { var s = Math.round((Date.now() - t) / 1000); return s < 60 ? 'just now' : s < 3600 ? Math.floor(s / 60) + ' min ago' : s < 86400 ? Math.floor(s / 3600) + (s < 7200 ? ' hour ago' : ' hours ago') : Math.floor(s / 86400) + (s < 172800 ? ' day ago' : ' days ago'); }
  function many(n) { return n === 1 ? '1 change waits' : n + ' changes wait'; }
  var TROUBLE = {
    signin: 'You were signed out. Sign in again to go on syncing. Nothing is lost.', offline: 'No connection. Try again when you are online.', full: 'The synced copy is full.', file: 'Another program is using your plan file. The planner tries again by itself.', clock: 'The clock of this device is wrong. Set the right time and try again.',
    nostore: 'The database is not ready yet. The README shows which file to run in Supabase.', setup: 'Sync is not set up on this site yet.', google: 'Google did not finish signing you in. Try again.'
  };
  function status(i) {
    if (i.word === 'busy' && !i.last) return 'Getting your plans\u2026';
    if (i.word === 'offline') return 'No connection. ' + (i.waiting ? many(i.waiting) + ' here until you are back online.' : 'It goes on by itself.');
    if (i.word && !/^(ok|busy|off)$/.test(i.word)) return TROUBLE[i.word] || 'The server has a problem. The planner keeps trying.';
    return 'Synced ' + ago(i.last || Date.now()) + (i.waiting && i.word !== 'busy' ? '. ' + many(i.waiting) : '');
  }

  /* ---- signing in ---- */
  function hasOwn() { return !A.empty(); }
  function keepOld() { try { if (hasOwn()) localStorage.setItem(BEFORE, S.exportText()); } catch (e) { } }
  A.whenSetUp = function (el) { ready.then(function () { el.hidden = !setUp; }); return el; }; /* nothing to sign in to before there is a database */
  A.signIn = function () {
    words = ''; if (host) { if (setUp) host.tell('sync', { signin: true }); else { A.toast('First tell the planner its website: Settings, Phone and laptop.'); draw(); } return; }
    ready.then(function (a) { if (!a) { words = TROUBLE.setup; if (A.$('app').hidden) A.toast(words); draw(); } else a.signIn(here).catch(function () { words = TROUBLE.google; draw(); }); });
  };
  /* back from Google: is there a synced plan already, and one here? Only then there is something to ask */
  function arrive() {
    var a = read('account'), s = state(); if (!a) return; if (s && s.user === a.user) { run(); return; } if (s) eng.end();
    word = 'busy'; draw(); eng.look().then(function (there) { if (there && hasOwn()) { asking = true; word = ''; askSheet(); draw(); } else begin(hasOwn()); }, function (e) { word = ''; words = TROUBLE[e.word] || 'The server has a problem. Try again in a moment.'; if (A.$('app').hidden) A.toast(words); draw(); });
  }
  function begin(mine) { asking = false; if (host) { if (!mine) keepOld(); host.tell('sync', { mine: mine }); return; } eng.begin(read('account').user, mine).then(function (w) { last = Date.now(); if (w === 'ok') joined(); else { A.closeSheet(); draw(); } }); }
  function joined() { A.closeSheet(); if (!A.$('welcome').hidden && !A.empty()) A.begin(); A.render(); A.toast('This device is in sync now'); }
  function askSheet() {
    A.openSheet('Your plans', function (b) {
      b.appendChild(h('div.editor.join', null, h('h2', { text: 'Your plans' }), h('p', { text: 'You are signed in as ' + info().email + '. There are plans in your account, and other plans on this device.' }), h('div.row-actions', null,
        h('button.btn.solid', { type: 'button', text: 'Put them together', 'data-fk': 'j-go', onclick: function () { begin(true); } }), h('button.btn', { type: 'button', text: 'Use the synced plans only', 'data-fk': 'j-clean', onclick: function () { begin(false); } }),
        h('button.btn.ghost', { type: 'button', text: 'Not now', 'data-fk': 'j-no', onclick: function () { asking = false; A.closeSheet(); signOut(); } }))));
    }, 'join');
  }
  function signOut() { open = ''; if (host) { host.tell('sync', { out: true }); return; } eng.end(); word = ''; acc.signOut().then(draw, draw); draw(); }

  /* ---- the panels in Settings ---- */
  function qr(text) {
    var m = WP.qr(text), n = m.length, d = ''; m.forEach(function (row, y) { row.forEach(function (on, x) { if (on) d += 'M' + (x + 3) + ' ' + (y + 3) + 'h1v1h-1z'; }); });
    var el = h('div.qr', { role: 'img', 'aria-label': 'Code with the address of your planner, for the camera of your phone', 'data-own': 1 }); el.innerHTML = '<svg viewBox="0 0 ' + (n + 6) + ' ' + (n + 6) + '" shape-rendering="crispEdges"><path d="' + d + '"/></svg>'; return el;
  }
  A.syncing = function () { return !!info().on; };
  A.stopSync = signOut;
  function button(cls, text, fk, fn, ic) { return h('button.btn' + cls, { type: 'button', 'data-fk': fk, onclick: fn }, ic ? icon(ic) : null, text); }
  function site() { var s = host && read('site'); return host ? s && s.site : here; }
  A.syncPanel = function () {
    var i = info(), kids, bad = i.word && !/^(ok|busy|off)$/.test(i.word); if (!host && !online) return null;
    if (setUp === false && !i.on) kids = host ? [ /* an app that does not know its website yet */
      h('p.help', { text: 'Have the same plans on your phone, your laptop and the web. Type the address of your planner\u2019s website, then sign in.' }), words ? h('p.help.warn', { text: words }) : null,
      h('form.inline-add', { onsubmit: function (e) { e.preventDefault(); atSite(this.querySelector('input').value); } }, h('input.field', { type: 'text', inputmode: 'url', placeholder: 'planner.example.com', 'aria-label': 'Address of your planner\u2019s website', autocomplete: 'off', autocapitalize: 'off', spellcheck: 'false', 'data-fk': 'y-site' }), h('button.btn.solid', { type: 'submit', text: open === 'busy' ? 'Looking\u2026' : 'Go on', disabled: open === 'busy' }))]
      : [h('p.help', { text: 'Have the same plans on your phone, your laptop and the web. This site is not connected to a database yet, which takes its owner about 15 minutes.' }), h('div.row-actions', null, h('a.btn', { href: GET.how, target: '_blank', rel: 'noopener', text: 'Show me how', 'data-fk': 'y-how' }))];
    else if (!i.on || i.word === 'signin') kids = [
      h('p.help' + (i.on ? '.warn' : ''), { text: i.on ? TROUBLE.signin : 'Have the same plans on your phone, your laptop and the web. Sign in with the same Google account everywhere.' }), words && !i.on ? h('p.help.warn', { text: words }) : null,
      h('div.row-actions', null, i.ask ? button('.solid', 'Go on', 'y-ask', askSheet) : h('button.btn.solid', { type: 'button', 'data-fk': 'y-in', disabled: i.word === 'busy', onclick: A.signIn }, i.word === 'busy' ? 'Getting your plans\u2026' : 'Sign in with Google'), i.on ? button('.ghost', 'Stop syncing', 'y-stop0', signOut) : null), old()];
    else kids = [
      h('p.syncline' + (bad ? '.warn' : ''), { role: 'status' }, h('i', { 'data-on': bad ? '0' : '1' }), h('span', { text: status(i) })), h('p.help', { text: 'Signed in as ' + i.email, dir: 'auto' }),
      open === 'out' ? h('div.confirm', { key: 'out', role: 'alertdialog', 'aria-label': 'Sign out' }, h('p', { text: 'Sign out on this device? Your plans stay here.' }), h('div.row-actions', null, button('.solid', 'Sign out', 'y-out2', signOut), button('.ghost.danger', 'Delete my account', 'y-del', function () { open = 'delete'; draw(); }), button('.ghost', 'Stay signed in', 'y-out0', function () { open = ''; draw(); })))
      : open === 'delete' ? h('div.confirm', { key: 'del', role: 'alertdialog', 'aria-label': 'Delete my account' }, h('p', { text: 'Delete your account and the synced copy of your plans? All your devices stop syncing. Each keeps the plans it has.' }), h('div.row-actions', null, button('.danger-solid', 'Delete for good', 'y-del2', leave), button('', 'Keep it', 'y-del0', function () { open = ''; draw(); })))
      : open === 'add' ? h('div.pair', { key: 'pair' }, site() ? qr(site()) : null, h('div', null, h('p', { text: 'Open your planner on the other device' + (site() ? ' (' + new URL(site()).host + ')' : '') + ' and sign in with ' + i.email + '. That is all.' }), h('p.help', { text: 'On an Android phone you can also get the app, which brings the widgets. On a Windows laptop, Shubh Setup has them.' }), h('div.row-actions', null, button('', 'Hide', 'y-hide', function () { open = ''; draw(); }))))
      : h('div.row-actions', { key: 'acts' }, button('.solid', 'Add a device', 'y-add', function () { open = 'add'; draw(); }, 'phone'), button('', 'Sync now', 'y-now', function () { if (host) host.tell('sync', { now: true }); else run(); }, 'sync'), button('.ghost', 'Sign out', 'y-out', function () { open = 'out'; draw(); })), old()];
    return h('section.panel.glass.lens.syncpanel', { 'aria-label': 'Phone and laptop' }, h('h2', { text: 'Phone and laptop' }), kids);
  };
  function leave() { open = ''; if (host) { host.tell('sync', { leave: true }); return; } acc.leave().then(function () { eng.end(); word = ''; draw(); A.toast('Your account is deleted. The plans on this device are still here.'); }, function () { A.toast('That did not work. Your account is still there.'); draw(); }); }
  /* what was here before this device took over the synced plans */
  function old() {
    var t = null; try { t = localStorage.getItem(BEFORE); } catch (e) { } if (!t) return null;
    return h('div.row-actions', { key: 'old' }, h('span.help', { text: 'The plans that were here before are kept.' }), h('button.btn.small', { type: 'button', text: 'Download them', 'data-fk': 'y-old', onclick: function () { A.download('planner-before-sync.json', t, 'application/json'); } }), h('button.btn.small.ghost', { type: 'button', text: 'Delete them', 'data-fk': 'y-oldx', onclick: function () { localStorage.removeItem(BEFORE); draw(); } }));
  }
  var STOP = {
    signin: 'Google ended the connection. Connect it again.', scope: 'Google was not allowed to do both things. Connect it again and leave both boxes ticked.', gone: 'The calendar \u201cPlanner\u201d was deleted in Google, so your plans are not sent. Connect again to make a new one.',
    setup: 'The Google key is missing on the server. The README shows where it goes.', google: 'Google did not answer. The planner tries again by itself.', server: 'The server has a problem. The planner tries again by itself.', offline: 'No connection.'
  };
  function link() { words = ''; if (host) { host.tell('sync', { calendar: 'connect', zone: zone() }); return; } ready.then(function (a) { a.signIn(here, true); }); }
  A.calendarPanel = function () {
    var i = info(), c = i.cal, w = cal.word || (c && c.problem) || '', busy = host ? i.calbusy : cal.busy; if (!i.on || i.word === 'signin') return null;
    return h('section.panel.glass.lens', { 'aria-label': 'Google Calendar' }, h('h2', { text: 'Google Calendar' }),
      !c ? [h('p.help', { text: 'See your Google events in the planner, and your timed plans in Google Calendar. Changes go both ways.' }), w ? h('p.help.warn', { text: STOP[w] || STOP.server }) : null, h('div.row-actions', null, h('button.btn.solid', { type: 'button', 'data-fk': 'c-in', disabled: !!busy, onclick: link }, busy ? 'Connecting\u2026' : 'Connect Google Calendar')), h('p.help', { text: 'Google may warn that it has not checked this app. That is normal for a planner you host yourself.' })]
      : open === 'calstop' ? h('div.confirm', { key: 'cs', role: 'alertdialog', 'aria-label': 'Stop the calendar sync' }, h('p', { text: 'Stop the calendar sync? Google events leave the planner, and the calendar \u201cPlanner\u201d leaves Google. Your plans here and your own calendar in Google stay as they are.' }), h('div.row-actions', null, button('.solid', 'Stop it', 'c-stop2', function () { open = ''; calendar({ leave: true }); }), button('.ghost', 'Go on syncing', 'c-stop0', function () { open = ''; draw(); })))
      : [h('p.syncline' + (w ? '.warn' : ''), { role: 'status' }, h('i', { 'data-on': w ? '0' : '1' }), h('span', { text: busy ? 'Comparing with Google\u2026' : w ? STOP[w] || STOP.server : 'Checked ' + ago(c.ran || Date.now()) })), h('p.help', { text: 'Your timed plans are in the Google calendar \u201cPlanner\u201d. Events you delete here stay in Google.' }),
        h('button.switch', { type: 'button', role: 'switch', 'aria-checked': String(!!c.days), 'data-fk': 'c-days', onclick: function () { calendar({ days: !c.days }); } }, h('i'), h('span', { text: 'Also send plans without a time' })),
        h('div.row-actions', null, /signin|scope|gone/.test(w) ? button('.solid', 'Connect again', 'c-again', link) : button('', 'Check now', 'c-now', function () { calendar({}); }, 'sync'), button('.ghost', 'Stop', 'c-stop', function () { open = 'calstop'; draw(); }))]);
  };

  /* ---- the hosted planner as an app ---- */
  var ask = null, ua = navigator.userAgent, standalone = window.matchMedia('(display-mode: standalone)').matches || navigator.standalone === true, apple = /iPhone|iPad/.test(ua) || (/Macintosh/.test(ua) && navigator.maxTouchPoints > 1);
  window.addEventListener('beforeinstallprompt', function (e) { e.preventDefault(); ask = e; draw(); });
  window.addEventListener('appinstalled', function () { ask = null; standalone = true; draw(); });
  A.appPanel = function () {
    if (!online) return null;
    var win = /Windows/.test(ua), droid = /Android/.test(ua);
    return h('section.panel.glass.lens', { 'aria-label': 'Apps and widgets' }, h('h2', { text: 'Apps and widgets' }),
      standalone ? null : h('p.help', { text: ask ? 'Install the planner and it opens like any other app, also without internet.' : apple ? 'To install it, press Share in Safari, then Add to Home Screen.' : 'To install it, open your browser\u2019s menu and choose Install or Add to Home screen.' }),
      h('div.data-actions', null, ask ? h('button.btn.solid', { type: 'button', text: 'Install', 'data-fk': 'p-in', onclick: function () { var a = ask; ask = null; a.prompt(); a.userChoice.then(draw, draw); } }) : null,
        win ? null : h('a.btn', { href: GET.android, 'data-fk': 'p-an', text: droid ? 'Get the Android app with widgets' : 'Android app with widgets' }),
        droid || apple ? null : h('a.btn', { href: GET.windows, target: '_blank', rel: 'noopener', 'data-fk': 'p-wi', text: 'Widgets for Windows' })));
  };
  /* ---- the widgets of the phone app ---- */
  var TILES = [['Today'], ['New plan', 'Add'], ['Next up', 'Next'], ['Week'], ['Month'], ['Day'], ['Coming up', 'Coming'], ['Later'], ['Water'], ['Focus'], ['Focus week', 'Time'], ['Habits'], ['Goals'], ['Workout'], ['Mood'], ['Gogo'], ['Year'], ['Clock']];
  A.widgetPanel = function () {
    if (!host || host.name !== 'android') return null;
    return h('section.panel.glass.lens', { 'aria-label': 'Widgets' }, h('h2', { text: 'Widgets' }),
      h('p.help', { text: host.pin ? 'Tap one to put it on your home screen. You can make it bigger or smaller there.' : 'Hold an empty place on your home screen, choose Widgets, then Planner.' }),
      host.pin ? h('div.tiles', null, TILES.map(function (t) { return h('button.btn.small', { type: 'button', text: t[0], 'data-fk': 'w-' + t[0], onclick: function () { host.tell('widget', t[1] || t[0]); } }); })) : null,
      h('div.set-row', null, h('div.set-label', null, h('span', { text: 'Glass' }), h('small', { text: 'Auto follows your wallpaper' })), h('div.seg', { role: 'group', 'aria-label': 'Glass of the widgets' }, [['auto', 'Auto'], ['light', 'Light'], ['dark', 'Dark']].map(function (o) {
        return h('button', { type: 'button', text: o[1], 'aria-pressed': String(host.look === o[0]), 'data-fk': 'w-look-' + o[0], onclick: function () { host.set('look', o[0]); draw(); } });
      }))));
  };
  A.typeIn = function (t) { A.jumpToAsk(); var b = A.$('say'); if (b && t) { b.value = t; b.dispatchEvent(new Event('input', { bubbles: true })); } };
  A.back = function () { if (A.closePop(true)) return true; if (A.$('sheet').open) { A.$('sheet').dispatchEvent(new Event('cancel', { cancelable: true })); return true; } if (!A.$('app').hidden && A.ui.view !== 'today') { A.go('today'); return true; } return false; };
  /* back from Google, #add and the names of the screens, and words that were shared into the app */
  function route() {
    var hash = location.hash.slice(1), q = new URLSearchParams(location.search), said = [q.get('title'), q.get('text'), q.get('url')].filter(function (x, i, a) { return x && a.indexOf(x) === i; }).join(' ');
    if ((q.get('code') || q.get('error')) && read('signin')) {
      var back = location.search; history.replaceState(null, '', location.pathname);
      ready.then(function (a) { return a && a.finish(back); }).then(function (r) { if (!r) return; if (!A.$('app').hidden) A.go('settings'); if (r.signedIn) arrive(); if (r.calendar) calendar({ token: r.calendar }); else if (r.calendar === '') { cal.word = 'scope'; draw(); } }).catch(function (e) { words = TROUBLE[e.word] || TROUBLE.google; if (A.$('app').hidden) A.toast(words); else A.go('settings'); draw(); });
      return;
    }
    if (A.$('app').hidden) return;
    if (said) { history.replaceState(null, '', location.pathname); A.typeIn(said.slice(0, 1400)); } else if (hash === 'add') { history.replaceState(null, '', location.pathname); A.jumpToAsk(); } else if (A.views[hash]) { history.replaceState(null, '', location.pathname); A.go(hash); }
  }
  A.connect = function () {
    if (host) { if (host.sync.ask) askSheet(); return; }
    if (!online) return;
    window.addEventListener('hashchange', route); route(); if (state()) run(); else if (read('account') && !read('signin')) arrive();
    if ('serviceWorker' in navigator && window.isSecureContext) navigator.serviceWorker.register('sw.js').then(function (r) {
      r.addEventListener('updatefound', function () { var w = r.installing; if (w) w.addEventListener('statechange', function () { if (w.state === 'installed' && navigator.serviceWorker.controller) A.toast('A new version is ready', null, ['Use it', function () { w.postMessage('now'); }]); }); });
      setInterval(function () { if (!document.hidden) r.update().catch(function () { }); }, 36e5);
      var had = !!navigator.serviceWorker.controller; navigator.serviceWorker.addEventListener('controllerchange', function () { if (had) location.reload(); had = true; });
    }).catch(function () { });
    if (standalone && navigator.setAppBadge) { var badge = function () { var n = A.occurrences(A.today()).filter(function (o) { return !o.done; }).length; (n ? navigator.setAppBadge(n) : navigator.clearAppBadge()).catch(function () { }); }; S.on(badge); setInterval(badge, 6e4); badge(); }
  };
  /* the app around the page tells how signing in went */
  if (host) host.onsync = function (was) { var i = host.sync; if (i.ask && !(was && was.ask)) { askSheet(); draw(); return; } if (i.on && i.last && was && !(was.on && was.last)) { joined(); return; } if (i.trouble && !(was && was.trouble === i.trouble)) { words = TROUBLE[i.trouble] || 'That did not work. Try again in a moment.'; if (A.$('app').hidden) A.toast(words); } draw(); };
})();
