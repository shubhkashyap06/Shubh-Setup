// Keeps the planner on the device, so it opens at once and without internet. All files of a version are fetched together and change together.
// The two lines below are written by: npm run stamp. Vercel does that by itself for every new version.
const VERSION = 'e8c6bdd16117';
const FILES = ['./','styles.css','manifest.webmanifest','config.json','js/account.js','js/app.js','js/body.js','js/change.js','js/connect.js','js/dates.js','js/edit.js','js/glass.js','js/host.js','js/ics.js','js/mend.js','js/more.js','js/muscles.js','js/parse.js','js/qr.js','js/records.js','js/sky.js','js/start.js','js/store.js','js/sync.js','js/today.js','js/train.js','js/water.js','js/week.js','js/workout.js','fonts/albert-sans-ext.woff2','fonts/albert-sans.woff2','img/aurora-phone.jpg','img/aurora.jpg','img/back-big-lit.webp','img/back-big.webp','img/back-lit.webp','img/back.webp','img/drift.webp','img/front-big-lit.webp','img/front-big.webp','img/front-lit.webp','img/front.webp','img/light-phone.webp','img/light.webp','icons/apple-touch-icon.png','icons/badge.png','icons/favicon.png','icons/icon-192.png','icons/icon-512.png','icons/maskable-512.png'];
const NAME = 'planner-' + VERSION;

self.addEventListener('install', e => e.waitUntil(caches.open(NAME).then(c => c.addAll(FILES.map(f => new Request(f, { cache: 'reload' }))))));
self.addEventListener('message', e => { if (e.data === 'now') self.skipWaiting(); });
self.addEventListener('activate', e => e.waitUntil((async () => {
  for (const k of await caches.keys()) if (k.startsWith('planner-') && k !== NAME) await caches.delete(k);
  await self.clients.claim();
})()));
self.addEventListener('fetch', e => {
  const u = new URL(e.request.url), home = new URL('./', self.registration.scope);
  if (e.request.method !== 'GET' || u.origin !== home.origin || !u.pathname.startsWith(home.pathname)) return;
  const page = e.request.mode === 'navigate' && (u.pathname === home.pathname || u.pathname === home.pathname + 'index.html');
  e.respondWith(caches.open(NAME).then(c => c.match(page ? home.href : e.request, { ignoreSearch: true })).then(r => r || fetch(e.request)));
});
self.addEventListener('notificationclick', e => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type: 'window', includeUncontrolled: true }).then(l => l.length ? l[0].focus() : self.clients.openWindow('./')));
});
