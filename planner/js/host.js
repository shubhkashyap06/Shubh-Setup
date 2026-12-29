/* The planner inside an app of its own: Shubh Setup on the laptop, the Android app on the phone. The app keeps the plan in one
   file that its widgets use too, brings the reminders and does the syncing. On the web none of this runs.
   ShubhHost: { name, first: { plan, remind, view, sync, water, look, pin }, send(text), on(fn) } is put there by the app before the page starts. */
(function () {
  'use strict';
  var H = window.ShubhHost; if (!H) return;
  var WP = window.WP = window.WP || {}, KEY = 'ambitiousPlanner.v2', first = H.first || {}, remind = !!first.remind, store = null, late = 0, rev = 0;
  function tell(kind, x) { H.send(kind + ':' + (x == null ? '' : typeof x === 'string' ? x : JSON.stringify(x))); }
  /* the file has the last word */
  function put(text, now) {
    try {
      var d = JSON.parse(text), rev = (+localStorage.getItem(KEY + '.rev') || 0) + 1; d = d.data || d; d.profile = d.profile || {}; d.profile.reminders = remind;
      localStorage.setItem(KEY, JSON.stringify(d)); localStorage.setItem(KEY + '.rev', String(rev));
      if (now) window.dispatchEvent(new StorageEvent('storage', { key: KEY + '.rev', newValue: String(rev) }));
    } catch (e) { }
  }
  /* only the first time: after a reload the page itself knows more than this text */
  try { if (!sessionStorage.getItem('shubh-host')) { sessionStorage.setItem('shubh-host', '1'); if (first.plan) put(first.plan, false); } else first.view = ''; } catch (e) { }

  var host = WP.host = {
    name: H.name, tell: tell, sync: first.sync || { on: false }, onsync: null, water: +first.water || 0, look: first.look || 'auto', pin: !!first.pin,
    set: function (k, v) { host[k] = v; tell(k, v); },
    reminders: H.name === 'android' ? 'Comes as a notification, also when the app is closed.' : 'Your dog tells you, also when this window is closed.',
    where: H.name === 'android' ? 'Saved in this app. The widgets on your home screen use the same plans.' : 'Saved in your Documents folder as Shubh Planner. The desktop widgets use the same file.'
  };
  /* the app brings the reminders, so the page only passes on what it wants to say */
  function Note(title) { tell('note', title); } Note.permission = 'granted'; Note.requestPermission = function () { return Promise.resolve('granted'); }; Note.prototype.close = function () { };
  try { Object.defineProperty(window, 'Notification', { value: Note, configurable: true, writable: true }); } catch (e) { }

  function send() {
    clearTimeout(late); late = 0; var s = store.get(), on = !!s.profile.reminders;
    if (on !== remind) { if (s.profile.setup || s.items.length) { remind = on; tell('remind', on ? '1' : '0'); } else s.profile.reminders = remind; }
    tell('save', rev + ':' + store.exportText());   /* rev: the last plan from the app that went in here, so the app knows what is new in this one */
  }
  function changed() { if (!late) late = setTimeout(send, 0); }
  function go(v) { try { if (v && !document.getElementById('app').hidden) { if (v.slice(0, 5) === 'type ') WP.app.typeIn(v.slice(5)); else if (v === 'type') WP.app.jumpToAsk(); else WP.app.go(v); } } catch (e) { } }
  H.on(function (t) {
    var i = t.indexOf(':'), k = t.slice(0, i), v = t.slice(i + 1);
    if (k === 'plan') { if (late) return; i = v.indexOf(':'); remind = v[0] === '1'; rev = +v.slice(1, i); put(v.slice(i + 1), true); }
    if (k === 'water') { host.water = +v || 0; if (WP.app && WP.app.ui.view === 'settings') WP.app.render(); }
    if (k === 'view') go(v);
    if (k === 'back' && !(WP.app && WP.app.back && WP.app.back())) tell('exit');
    if (k === 'sync') { var was = host.sync; try { host.sync = JSON.parse(v); } catch (e) { return; } if (host.onsync) host.onsync(was); }
  });
  document.addEventListener('contextmenu', function (e) { if (!e.target.closest('input, textarea, [contenteditable]')) e.preventDefault(); });
  document.addEventListener('DOMContentLoaded', function () {
    store = WP.store; if (!store) return;
    store.get().profile.reminders = remind;
    var change = store.change; store.change = function (fn, o) { var r = change(fn, o); changed(); return r; };
    store.on(function (why) { if (why !== 'remote' && why !== 'status') changed(); });
    document.addEventListener('visibilitychange', function () { if (document.hidden) { if (late) send(); tell('hidden'); } });
    if (!first.plan && (store.get().profile.setup || store.get().items.length)) send();
    /* a page inside an app cannot save files itself on a phone */
    if (H.name === 'android') WP.app.download = function (name, text, type) { tell('file', { name: name, text: text, type: type }); };
    /* on battery the sky holds still, plugged in it moves */
    try { navigator.getBattery().then(function (b) { function calm() { if (!b.charging) WP.sky.lower(0); else if (calm.was) WP.sky.lower(2); calm.was = !b.charging; document.dispatchEvent(new Event('visibilitychange')); } calm(); b.addEventListener('chargingchange', calm); }); } catch (e) { }
    go(first.view); tell('ready');
  });
})();
