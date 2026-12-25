// Telefonda uygulama gibi: her şey önce ağdan istenir; bağlantı yoksa son görülen kopya verilir.
const AD = 'dobby-oda-1';
self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', e => e.waitUntil(caches.keys().then(a => Promise.all(a.filter(k => k !== AD).map(k => caches.delete(k)))).then(() => self.clients.claim())));
self.addEventListener('fetch', e => {
  const r = e.request; if (r.method !== 'GET' || new URL(r.url).origin !== location.origin) return;
  e.respondWith(fetch(r).then(y => { if (y.status === 200) { const k = y.clone(); caches.open(AD).then(c => c.put(r, k)); } return y; }).catch(() => caches.match(r, {ignoreSearch: true}).then(y => y || Response.error())));
});
