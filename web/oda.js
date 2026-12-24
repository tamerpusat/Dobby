// Dobby'nin odası: models/ klasöründeki 3B modelle, tarayıcıda. Kurulum yok, hiçbir şey gönderilmez.
import * as THREE from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {OrbitControls} from 'three/addons/controls/OrbitControls.js';
import {odayiKur, YUKSEK, UST, ON} from './dekor.js';

const MODELLER = window.MODELLER || '../models/';
const M = 0.40;   // modellerin ölçeği: çizimdeki 1 birim = 40 cm (cizim/model3d.py)
const HIZ = 0.32; // yürüme hızı, m/s (walk hareketinin adımı)

// ---- diller: Türkçe tarayıcıda Türkçe, diğerlerinde İngilizce (uygulamadaki gibi) ----
const EN = {baslik: "Dobby's room", ipucu: 'Tap him: pet · Tap the floor: throw a ball', geliyor: 'Dobby is coming…', sev: 'Pet', odul: 'Treat', top: 'Throw a ball', pencere: 'Window', isin: 'Warm up', uyu: 'Go home', kazak: 'Colourful pullover', cizgili: 'Striped vest', haki: 'Khaki vest', orgu: 'Knitted by Mum', sade: 'No outfit', vurus: 'Paw taps', yuklenemedi: 'Could not load the model. Please reload the page.'};
const TR = navigator.language.toLowerCase().startsWith('tr');
if (!TR) { document.documentElement.lang = 'en'; document.title = EN.baslik; for (const e of document.querySelectorAll('[data-yazi]')) e.textContent = EN[e.dataset.yazi]; }

// ---- sahne ----
const renderer = new THREE.WebGLRenderer({antialias: true, alpha: true});
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
document.body.prepend(renderer.domElement);
const scene = new THREE.Scene();
const camera = new THREE.PerspectiveCamera(32, 1, 0.05, 40);
const bakis = new OrbitControls(camera, renderer.domElement);
Object.assign(bakis, {enablePan: false, enableDamping: true, minDistance: 1.1, maxDistance: 5, minPolarAngle: 0.95, maxPolarAngle: 1.5, minAzimuthAngle: -0.55, maxAzimuthAngle: 0.55});
const gok = new THREE.HemisphereLight(0xffffff, 0x8a7a6a, 1.9); scene.add(gok);
const gunes = new THREE.DirectionalLight(0xfff2e4, 2.3); gunes.position.set(-1, 2.2, 1.6); gunes.castShadow = true;
gunes.shadow.mapSize.set(2048, 2048); Object.assign(gunes.shadow.camera, {left: -2.4, right: 2.4, top: 2.4, bottom: -2.4, near: 0.1, far: 7}); gunes.shadow.bias = -0.0005; gunes.shadow.radius = 3; scene.add(gunes);
const oda = odayiKur(scene);

// ---- top ----
const top_ = new THREE.Mesh(new THREE.SphereGeometry(0.042, 32, 16), (() => {
  const c = document.createElement('canvas'); c.width = c.height = 128; const g = c.getContext('2d'); g.fillStyle = '#e6603f'; g.fillRect(0, 0, 128, 128); g.fillStyle = '#f7e3c4'; for (let y = 8; y < 128; y += 32) g.fillRect(0, y, 128, 10);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return new THREE.MeshStandardMaterial({map: t, roughness: 0.6});
})());
top_.castShadow = true; top_.visible = false; scene.add(top_);

// ---- yerleşim: dar (telefon) ekranda ev ve pencere birbirine yakın ----
const ev = new THREE.Group(), pencere = new THREE.Group(), kedi = new THREE.Group();
ev.rotation.y = pencere.rotation.y = Math.PI / 2;   // glTF ileri (+z) → ekranda sağ: masaüstündeki bakış
scene.add(ev, pencere, kedi);
function yerles() {
  const w = innerWidth, h = innerHeight, dar = w / h < 0.9;
  renderer.setSize(w, h); camera.aspect = w / h; camera.fov = dar ? 46 : 30; camera.updateProjectionMatrix();
  const {duvarZ} = oda.yerles(dar);
  ev.position.set(dar ? -0.36 : -0.68, 0, duvarZ + (dar ? 0.25 : 0.23)); pencere.position.set(dar ? 0.46 : 0.58, 0, duvarZ + 0.275); oda.pencereYeri(pencere.position);
  const genislik = dar ? 1.45 : 2.15, d = genislik / 2 / Math.tan(THREE.MathUtils.degToRad(camera.fov / 2)) / camera.aspect;
  const uzak = THREE.MathUtils.clamp(d, 1.9, dar ? 4.9 : 3.6), yukseklik = (dar ? 0.55 : 0.42) + uzak * 0.18;
  bakis.target.set(0, dar ? 0.46 : 0.31, dar ? -0.25 : -0.12); camera.position.set(0, yukseklik, uzak); bakis.update();
}
addEventListener('resize', yerles); yerles();

// ---- model ve hareketler ----
const yukle = new GLTFLoader();
let mixer = null, klipler = {}, aktif = null, model = null, sonKlip = null;
function golgeli(o) { o.traverse(m => { if (m.isMesh) { m.castShadow = true; m.receiveShadow = true; m.frustumCulled = false; } }); return o; }
function kediYukle(ad, ilerleme) {
  return new Promise((ok, red) => yukle.load(MODELLER + ad + '.glb', g => {
    patiSakli = []; if (model) kedi.remove(model); model = golgeli(g.scene); model.userData.patiDuz = patiDuzu(model); kedi.add(model);
    mixer = new THREE.AnimationMixer(model); klipler = Object.fromEntries(g.animations.map(a => [a.name, a])); aktif = null;
    if (sonKlip) klip(sonKlip.ad, sonKlip);
    ok();
  }, e => ilerleme && e.total && ilerleme(e.loaded / e.total), red));
}
function klip(ad, {dongu = false, ters = false, hiz = 1, gecis = 0.18} = {}) {
  const c = klipler[ad]; if (!c) return null;
  const a = mixer.clipAction(c); a.reset(); a.setLoop(dongu ? THREE.LoopRepeat : THREE.LoopOnce, Infinity); a.clampWhenFinished = true;
  a.timeScale = ters ? -hiz : hiz; if (ters) a.time = c.duration; a.paused = false; a.enabled = true; a.setEffectiveWeight(1); a.play();
  if (aktif && aktif !== a) a.crossFadeFrom(aktif, gecis, false);
  aktif = a; sonKlip = {ad, dongu, ters, hiz}; return a;
}

// ---- tek bir yaşam döngüsü: her an tek bir şey yapar, yeni istek gelince bekleyen döngüyü keser ----
const KESILDI = Symbol('kesildi');
let istek = null, kesilecek = false, bekleyen = null;
function bekle(kosul, kesin = false) { return new Promise((ok, red) => { bekleyen = {kosul, ok, red, kesin}; }); }
function islet(dt) {
  const b = bekleyen; if (!b) return;
  if (kesilecek && !b.kesin) { bekleyen = null; b.red(KESILDI); } else if (b.kosul(dt)) { bekleyen = null; b.ok(); }
}
function gecen(sn, kesin) { let t = 0; return bekle(dt => (t += dt) >= sn, kesin); }
async function oynat(ad, {kez = 1, ters = false, hiz = 1, kesin = false} = {}) {
  const a = klip(ad, {dongu: kez > 1, ters, hiz}); if (a) await gecen(klipler[ad].duration * kez / hiz - 0.02, kesin);
}
const rastgele = (a, b) => a + Math.random() * (b - a);
const secim = l => l[Math.floor(Math.random() * l.length)];
function acisi(dx, dz) { return Math.atan2(dx, dz); }
function yaklas(a, b, k) { let f = Math.atan2(Math.sin(b - a), Math.cos(b - a)); return a + f * Math.min(1, k); }
async function soldur(hedef, sn = 0.22) {
  const malz = []; model.traverse(m => m.isMesh && malz.push(m.material)); const bas = malz[0].opacity; let t = 0;
  await bekle(dt => { t += dt; const o = bas + (hedef - bas) * Math.min(1, t / sn); for (const m of malz) { m.transparent = o < 1; m.opacity = o; } return t >= sn; }, true);
}

// ---- duruşlar: ayakta, oturuyor, yatiyor, uyuyor; bir de evde, pencerede, kaloriferde ısınıyor ----
let durus = 'ayakta', kalan = 0;
const SIRA = ['ayakta', 'oturuyor', 'yatiyor', 'uyuyor'], GECIS = ['sitdown', 'liedown', 'doze'];
// Pozlar masaüstündeki bakışa göre hazırlandı: başlık π/2 iken oturan kedi izleyene döner (oturunca gövdesi yönünden 0,8 rad sapar).
const OTURUS = 0.8, izleyiciye = () => Math.PI / 2 + rastgele(-0.2, 0.2);
const aciFarki = (a, b) => Math.abs(Math.atan2(Math.sin(a - b), Math.cos(a - b)));
async function gec(hedef, {cevrilme = true} = {}) {
  if (durus === 'pencerede') await pencereden();
  if (durus === 'evde') await evden();
  if (durus === 'isiniyor') await isinmadan();
  let i = SIRA.indexOf(durus); const j = SIRA.indexOf(hedef);
  if (cevrilme && i === 0 && j > 0 && aciFarki(kedi.rotation.y, Math.PI / 2) > 0.7) await don(izleyiciye());
  while (i < j) { await oynat(GECIS[i], {kesin: true}); durus = SIRA[++i]; }
  while (i > j) { await oynat(GECIS[i - 1], {ters: true, kesin: true}); durus = SIRA[--i]; }
}
async function yuru(x, z) {
  await gec('ayakta');
  if (Math.hypot(x - kedi.position.x, z - kedi.position.z) < 0.04) return;
  klip('walk', {dongu: true});
  await bekle(dt => {
    const dx = x - kedi.position.x, dz = z - kedi.position.z, l = Math.hypot(dx, dz); kedi.rotation.y = yaklas(kedi.rotation.y, acisi(dx, dz), dt * 7);
    if (l <= HIZ * dt + 0.005) { kedi.position.set(x, 0, z); return true; }
    kedi.position.x += dx / l * HIZ * dt; kedi.position.z += dz / l * HIZ * dt; return false;
  });
}
async function don(aci) { await bekle(dt => { kedi.rotation.y = yaklas(kedi.rotation.y, aci, dt * 8); return Math.abs(Math.atan2(Math.sin(aci - kedi.rotation.y), Math.cos(aci - kedi.rotation.y))) < 0.04; }, true); kedi.rotation.y = aci; }
async function zipla(x, y, z, sn = 0.45) {   // sıçrayıp bir yere çıkar ya da iner
  const bas = kedi.position.clone(); let t = 0; klip('leap', {hiz: klipler.leap.duration / sn});
  await bekle(dt => { t = Math.min(1, t + dt / sn); kedi.position.set(bas.x + (x - bas.x) * t, bas.y + (y - bas.y) * t + 0.12 * Math.sin(Math.PI * t), bas.z + (z - bas.z) * t); return t >= 1; }, true);
  await oynat('land', {kesin: true});
}

// pencerenin altında kaloriferdeki yatak: önünde durur; wup hareketi çömelip sıçrayarak yatağa çıkar (tersi iniş)
const onu = () => new THREE.Vector3(pencere.position.x, 0, pencere.position.z + 0.22);
async function yataginOnune() { const o = onu(); await yuru(o.x - 0.12, o.z + 0.08); await yuru(o.x, o.z); }
// wup, tüneğin yerinden öne doğru çömelir: başta onu() kadar öndedir, kedi çömelirken o kadar geri alınır ki yerinde kalsın
async function wupla(ters) {
  const p = pencere.position, o = onu(), sure = klipler.wup.duration; let t = 0; klip('wup', {ters});
  await bekle(dt => { t = Math.min(sure, t + dt); const u = (ters ? sure - t : t) / sure; kedi.position.set(p.x, 0, p.z + (o.z - p.z) * (1 - THREE.MathUtils.smoothstep(u, 0, 0.24))); return t >= sure - 0.02; }, true);
}
async function pencereye(sure) {
  if (durus !== 'pencerede') { await yataginOnune(); await don(Math.PI / 2); durus = 'pencerede'; await wupla(false); }
  kalan = sure; klip('wsit', {dongu: true});
}
async function pencereden() { await wupla(true); durus = 'ayakta'; klip('stand', {dongu: true}); await gecen(0.1, true); }
// ısınmak: yatağa sıçrar, yan devrilip uyur, bir patisini kaloriferin üstüne koyar (patiyiKoy)
async function isinmaya(sure) {
  if (durus !== 'isiniyor') {
    await yataginOnune(); await don(Math.PI); const p = pencere.position; await zipla(p.x + 0.02, YUKSEK + 0.028, p.z - 0.06);
    await don(-Math.PI / 2); await gec('yatiyor', {cevrilme: false}); await oynat('flop'); durus = 'isiniyor';
  }
  kalan = sure; klip('side', {dongu: true});
}
async function isinmadan() { await oynat('flop', {ters: true, kesin: true}); durus = 'yatiyor'; await gec('ayakta'); await don(0); const o = onu(); await zipla(o.x, 0, o.z); }
// ev: kapının önüne yürür, solup içeriden kapıda belirir (hin), sonra yatar
const kapi = () => new THREE.Vector3(ev.position.x - 0.19, 0, ev.position.z + 0.30);
async function evine(sure) {
  if (durus !== 'evde') {
    const k = kapi(); await yuru(k.x + 0.05, k.z + 0.12); await yuru(k.x, k.z - 0.03); await don(Math.PI);
    await soldur(0); kedi.position.copy(ev.position); kedi.rotation.y = Math.PI / 2; klip('hin', {gecis: 0}); durus = 'evde'; await soldur(1); await gecen(klipler.hin.duration, true); await oynat('hpeek');
  }
  kalan = sure;
}
async function evden() {
  await oynat('hin', {ters: true, kesin: true}); await soldur(0);
  const k = kapi(); kedi.position.set(k.x, 0, k.z); kedi.rotation.y = 0; klip('stand', {dongu: true, gecis: 0}); durus = 'ayakta'; await soldur(1);
}
// ---- kendi hâli ----
let fare = {x: 0, y: 0, t: -1e9};
const ekranda = v => { const p = v.clone().project(camera); return {x: (p.x + 1) / 2 * innerWidth, y: (1 - p.y) / 2 * innerHeight}; };
async function izle(sn) {   // otururken imleci gözleriyle takip eder (watch: bakış yelpazesi)
  const a = klip('watch'); if (!a) return gecen(sn); a.paused = true; let t = 0, su = a.getClip().duration / 2; a.time = su;
  await bekle(dt => {
    t += dt; const yakin = performance.now() - fare.t < 2500; let hedef = a.getClip().duration / 2;
    if (yakin) { const k = ekranda(kedi.position), ileri = ekranda(kedi.position.clone().add(new THREE.Vector3(Math.sin(kedi.rotation.y), 0, Math.cos(kedi.rotation.y)).multiplyScalar(0.3))); let u = THREE.MathUtils.clamp((fare.x - k.x) / (innerWidth * 0.22) * 0.5 + 0.5, 0, 1); if (ileri.x < k.x) u = 1 - u; hedef = u * a.getClip().duration; }
    su += THREE.MathUtils.clamp(hedef - su, -dt * 9, dt * 9); a.time = Math.min(su, a.getClip().duration - 0.001); return t >= sn;
  });
}
// ---- gündüz, akşam: saate göre ışık ----
function isikAyarla(simdi) {
  const s = simdi.getHours() + simdi.getMinutes() / 60, g = s >= 19.5 || s < 6 ? 1 : s >= 18 ? (s - 18) / 1.5 : s < 7.5 ? (7.5 - s) / 1.5 : 0;
  gok.intensity = 1.9 - 1.15 * g; gok.color.set(0xffffff).lerp(new THREE.Color(0xa9b8e8), g); gunes.intensity = 2.3 - 1.85 * g; gunes.color.set(0xfff2e4).lerp(new THREE.Color(0x9db4ff), g);
  oda.aksam(g); document.body.classList.toggle('gece', g > 0.5);
}
const DENEME_SAATI = new URLSearchParams(location.search).get('saat');   // ?saat=21: akşamı denemek için
const simdi = () => { const d = new Date(); if (DENEME_SAATI !== null) d.setHours(+DENEME_SAATI, 0); return d; };

const bosYer = () => new THREE.Vector3(rastgele(-0.55, 0.45) * (innerWidth / innerHeight < 0.9 ? 0.7 : 1), 0, rastgele(-0.05, 0.42));
async function serbest() {
  if (durus === 'pencerede') { if (kalan <= 0) return gec('oturuyor'); const k = secim(['wsit', 'wsit', 'wlook', 'wback']); await oynat(k); klip('wsit', {dongu: true}); await gecen(rastgele(1.5, 4)); kalan -= 4; return; }
  if (durus === 'evde') { if (kalan <= 0) { await gec('oturuyor'); return; } const [g, p] = secim([['hcene', 'hchin'], ['hyan', 'harm'], ['hdon', 'hside']]); await oynat(g, {kesin: true}); await oynat(p, {kez: 2 + Math.floor(rastgele(0, 3))}); await oynat(g, {ters: true, kesin: true}); await oynat('hpeek'); kalan -= 8; return; }
  if (durus === 'isiniyor') { if (kalan <= 0) { await gec('oturuyor'); return; } await oynat('side', {kez: 2}); kalan -= 5; return; }
  if (pencere.children.length && Math.random() < 0.05) return ISLER.isin();   // kendi de gider ısınır
  const r = Math.random();
  if (durus !== 'oturuyor' && durus !== 'ayakta' && r < 0.6) { await oynat(durus === 'uyuyor' ? 'sleep' : 'loaf', {kez: 3}); return; }
  if (r < 0.34) { await gec('oturuyor'); await izle(rastgele(2.5, 6)); }
  else if (r < 0.66) { await gec('oturuyor'); await oynat(secim(['lick', 'sniff', 'groom', 'slowblink', 'yawn', 'paw'])); }
  else if (r < 0.82) { const y = bosYer(); await yuru(y.x, y.z); await don(secim([0, Math.PI / 2, -Math.PI / 2])); }
  else if (r < 0.87) { await gec('ayakta'); await oynat('stretch'); }
  else if (r < 0.91) { await gec('yatiyor'); await oynat('loaf', {kez: 3}); }
  else if (r < 0.93) { await gec('uyuyor'); await oynat('sleep', {kez: 5}); }
  else if (r < 0.97 && model && pencere.children.length) await pencereye(rastgele(12, 25));
  else if (ev.children.length) await evine(rastgele(14, 30));
}
async function selamla() { kedi.position.set(-1.3, 0, 0.25); kedi.rotation.y = Math.PI / 2; await yuru(0, 0.2); await gec('oturuyor'); await oynat('happy', {kez: 2}); }
async function yasam() {
  let ilk = selamla;
  for (;;) {
    const s = ilk || istek || serbest; ilk = null; istek = null; kesilecek = false;
    try { await s(); } catch (e) { if (e !== KESILDI) { console.error(e); await gecen(1, true); } }
  }
}
function emret(is) { istek = is; kesilecek = true; }

// ---- istekler ----
const ISLER = {
  async sev() {
    if (durus === 'pencerede') { await oynat('wback'); klip('wsit', {dongu: true}); return; }
    if (durus === 'evde') { await oynat('hpeek'); return; }
    if (durus === 'isiniyor') { await oynat('flop', {ters: true}); await oynat('loaf'); await oynat('flop'); klip('side', {dongu: true}); return; }   // uyanıp bakar, geri yatar
    if (durus === 'yatiyor' || durus === 'uyuyor') { await gec('yatiyor'); await oynat('loaf'); return; }
    await gec('oturuyor'); await oynat(secim(['happy', 'rub'])); await izle(2);
  },
  async odul() { await gec('oturuyor'); if (aciFarki(kedi.rotation.y, Math.PI / 2) > 0.35) { await gec('ayakta'); await don(Math.PI / 2); await gec('oturuyor', {cevrilme: false}); } await oynat('treat', {kez: 5}); await oynat('happy'); },   // tüp bu açıdan ağzında görünür
  async pencere() { if (pencere.children.length) { if (durus === 'pencerede') await gec('oturuyor'); else await pencereye(40); } },
  async uyu() { if (ev.children.length) { if (durus === 'evde') await gec('oturuyor'); else await evine(60); } },
  async isin() { if (pencere.children.length) { if (durus === 'isiniyor') await gec('oturuyor'); else await isinmaya(40); } },
};

// ---- top ----
const hizTop = new THREE.Vector3(); let vurus = 0;
function topAt(x, z) { top_.visible = true; top_.position.set(x, 0.45, z); hizTop.set(rastgele(-0.1, 0.1), 0, rastgele(-0.05, 0.05)); }
function topIsle(dt) {
  if (!top_.visible) return;
  const p = top_.position, r = 0.042; hizTop.y -= 3.2 * dt; p.addScaledVector(hizTop, dt);
  if (p.y < r) { p.y = r; if (hizTop.y < -0.25) hizTop.y *= -0.45; else hizTop.y = 0; const k = Math.pow(0.35, dt); hizTop.x *= k; hizTop.z *= k; }
  const d = Math.hypot(p.x, p.z); if (d > 1.15) { p.x *= 1.15 / d; p.z *= 1.15 / d; hizTop.x *= -0.6; hizTop.z *= -0.6; }
  if (p.z < -0.18) { p.z = -0.18; hizTop.z = Math.abs(hizTop.z) * 0.6; }   // ev ve pencerenin arkasına kaçmasın
  top_.rotation.z -= hizTop.x * dt / r; top_.rotation.x += hizTop.z * dt / r;
}
async function oyna() {
  for (let i = 0; i < 4 && top_.visible; i++) {
    await gecen(0.5);
    const b = top_.position, yan = b.x > kedi.position.x ? -1 : 1, aci = -yan * Math.PI / 2;   // topun yanına, ona dönük gelir
    await yuru(b.x + yan * 0.17, b.z + 0.02); await don(aci);
    if (i === 0) { await oynat('crouch', {kesin: true}); await oynat('stalk'); await oynat('crouch', {ters: true, kesin: true}); }
    await don(aci + OTURUS); await gec('oturuyor', {cevrilme: false}); klip('swat'); await gecen(klipler.swat.duration * 0.45, true);
    if (Math.hypot(b.x - kedi.position.x, b.z - kedi.position.z) < 0.32) { hizTop.set(-yan * rastgele(0.35, 0.75), rastgele(0.05, 0.4), rastgele(-0.15, 0.3)); vurus++; document.getElementById('puan').textContent = (TR ? 'Pati vuruşu' : EN.vurus) + ': ' + vurus; }
    await gecen(klipler.swat.duration * 0.55, true); await izle(0.8);
  }
  top_.visible = false; await gec('oturuyor'); await oynat('happy');
}

// ---- dokunma ----
const isin = new THREE.Raycaster(), zeminDuzlemi = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0);
let basti = null;
renderer.domElement.addEventListener('pointerdown', e => { basti = {x: e.clientX, y: e.clientY, t: performance.now()}; fare = {x: e.clientX, y: e.clientY, t: performance.now()}; });
addEventListener('pointermove', e => { fare = {x: e.clientX, y: e.clientY, t: performance.now()}; });
renderer.domElement.addEventListener('pointerup', e => {
  if (!basti || !mixer || Math.hypot(e.clientX - basti.x, e.clientY - basti.y) > 8 || performance.now() - basti.t > 600) return;
  isin.setFromCamera(new THREE.Vector2(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2), camera);
  const kutu = (m, gx, gy, gz, y = 0) => isin.ray.intersectsBox(new THREE.Box3(new THREE.Vector3(m.x - gx / 2, m.y + y, m.z - gz / 2), new THREE.Vector3(m.x + gx / 2, m.y + y + gy, m.z + gz / 2)));
  const govde = durus === 'evde' ? kapi() : kedi.position;
  if (kutu(govde, 0.36, 0.45, 0.34)) return emret(ISLER.sev);
  if (ev.children.length && kutu(ev.position, 0.9, 0.56, 0.4)) return emret(ISLER.uyu);
  if (pencere.children.length && kutu(pencere.position, 0.56, 0.55, 0.45, YUKSEK)) return emret(ISLER.pencere);
  if (pencere.children.length && kutu(new THREE.Vector3(pencere.position.x - 0.016, 0, pencere.position.z - 0.275 + ON / 2), 0.7, YUKSEK, ON)) return emret(ISLER.isin);   // yatağın altındaki kalorifer
  const n = new THREE.Vector3(); if (isin.ray.intersectPlane(zeminDuzlemi, n) && Math.hypot(n.x, n.z) < 1.2) { topAt(n.x, Math.max(-0.15, n.z)); emret(oyna); }
});
for (const d of document.querySelectorAll('button[data-is]')) d.addEventListener('click', () => {
  if (!mixer) return;
  if (d.dataset.is === 'top') { topAt(rastgele(-0.6, 0.6), rastgele(0.0, 0.4)); emret(oyna); } else emret(ISLER[d.dataset.is]);
});
const kiyafetSec = document.getElementById('kiyafet');
kiyafetSec.addEventListener('change', async () => { kiyafetSec.disabled = true; try { await kediYukle(kiyafetSec.value); } finally { kiyafetSec.disabled = false; } });

// ---- ısınırken bir ön patisi kaloriferin üstünde: hareketin üzerine bacağın üç kemiği oraya döndürülür ----
const PATI = ['upperarm_R', 'forearm_R', 'wrist_R', 'paw_R'], YUKARI = new THREE.Vector3(0, 1, 0);
let patiMiktari = 0, patiSakli = [];
function patiGeri() { for (const [k, q] of patiSakli) k.quaternion.copy(q); patiSakli = []; }   // karıştırıcı yalnız değişeni yazar: eskisini biz geri koyarız
function patiyiKoy(dt) {
  patiMiktari += ((durus === 'isiniyor' ? 1 : 0) - patiMiktari) * Math.min(1, dt * 2.5);
  const kemik = model && PATI.map(a => model.getObjectByName(a));
  if (patiMiktari < 0.01 || !kemik || kemik.some(k => !k)) return;
  patiSakli = kemik.map(k => [k, k.quaternion.clone()]); kedi.updateWorldMatrix(true, true);
  const omuz = kemik[0].getWorldPosition(new THREE.Vector3()), hedef = new THREE.Vector3(omuz.x + 0.025, UST + 0.014, pencere.position.z - 0.275 + ON - 0.022);
  const koy = (k, dunya) => { k.quaternion.copy(k.parent.getWorldQuaternion(new THREE.Quaternion()).invert().multiply(dunya)); k.updateWorldMatrix(false, true); };
  for (let n = 0; n < 12; n++) for (const k of [kemik[2], kemik[1], kemik[0]]) {
    const yer = k.getWorldPosition(new THREE.Vector3()), uc = kemik[3].getWorldPosition(new THREE.Vector3()).sub(yer).normalize();
    koy(k, new THREE.Quaternion().setFromUnitVectors(uc, hedef.clone().sub(yer).normalize()).multiply(k.getWorldQuaternion(new THREE.Quaternion())));
  }
  if (model.userData.patiDuz) koy(kemik[3], new THREE.Quaternion().setFromAxisAngle(YUKARI, Math.PI).multiply(model.userData.patiDuz));   // pati düz, ucu duvara
  for (const [k, q] of patiSakli) { const son = k.quaternion.clone(); k.quaternion.copy(q).slerp(son, patiMiktari); }
}
function patiDuzu(m) {   // modelin bağlama pozunda (ayakta) o ön patinin duruşu
  let sonuc = null; m.traverse(o => { if (sonuc || !o.isSkinnedMesh) return; const i = o.skeleton.bones.findIndex(k => k.name === 'paw_R'); if (i >= 0) sonuc = new THREE.Quaternion().setFromRotationMatrix(new THREE.Matrix4().extractRotation(o.skeleton.boneInverses[i].clone().invert())); });
  return sonuc;
}

// ---- başla ----
let son = performance.now(), isikZamani = -1e9;
isikAyarla(simdi());
renderer.setAnimationLoop(t => {
  const dt = Math.min(0.1, Math.max(0, (t - son) / 1000)); son = t;
  if (t - isikZamani > 20000) { isikZamani = t; isikAyarla(simdi()); }
  patiGeri(); if (mixer) mixer.update(dt);
  islet(dt); topIsle(dt); patiyiKoy(dt);
  for (const d of document.querySelectorAll('button[aria-pressed]')) d.removeAttribute('aria-pressed');
  const acik = {pencerede: 'pencere', evde: 'uyu', isiniyor: 'isin'}[durus]; if (acik) document.querySelector(`button[data-is="${acik}"]`).setAttribute('aria-pressed', 'true');
  bakis.update(); renderer.render(scene, camera);
});
const cubuk = document.querySelector('#cubuk i');
try {
  await kediYukle(kiyafetSec.value, o => cubuk.style.width = Math.round(o * 100) + '%');
  document.getElementById('yukleniyor').remove();
  yasam();
  for (const [ad, grup] of [['ev', ev], ['pencere', pencere]]) yukle.load(MODELLER + ad + '.glb', g => { grup.add(golgeli(g.scene)); if (ad === 'pencere') oda.pencereHazir(); });
} catch (e) {
  console.error(e); document.querySelector('#yukleniyor span').textContent = TR ? 'Model yüklenemedi. Sayfayı yenileyip tekrar dener misin?' : EN.yuklenemedi;
}
window.dobby = {emret, ISLER, oyna, topAt, durum: () => ({durus, klip: sonKlip && sonKlip.ad, x: kedi.position.x, y: kedi.position.y, z: kedi.position.z, vurus})};   // denemeler için
