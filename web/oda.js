// Dobby'nin odası: models/ klasöründeki 3B modelle, tarayıcıda. Kurulum yok, hiçbir şey gönderilmez.
import * as THREE from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {OrbitControls} from 'three/addons/controls/OrbitControls.js';
import {odayiKur, YUKSEK, YATAK_UST, WX, DZ} from './dekor.js';
import {ortuYap} from './ortu.js';
import {pozUret} from './pozlar.js';
import {MINDER_IC, MINDER_KENAR, TOP_R, pelusTop} from './esyalar.js';

const MODELLER = window.MODELLER || '../models/';
const M = 0.40;   // modellerin ölçeği: çizimdeki 1 birim = 40 cm (cizim/model3d.py)
const HIZ = 0.32; // yürüme hızı, m/s (walk hareketinin adımı)

// ---- diller: Türkçe tarayıcıda Türkçe, diğerlerinde İngilizce (uygulamadaki gibi) ----
const EN = {baslik: "Dobby's room", ipucu: 'Tap him: pet · Tap the floor: ball · Drag the cloth', geliyor: 'Dobby is coming…', komut: 'Tricks', otur: 'Sit', bekle: 'Stay', pati: 'Paw', cak: 'High five', sev: 'Pet', odul: 'Treat', top: 'Throw a ball', pencere: 'Window', isin: 'Warm up', uyu: 'Go home', kazak: 'Colourful pullover', cizgili: 'Striped vest', haki: 'Khaki vest', orgu: 'Knitted by Mum', sade: 'No outfit', kur: 'Add to phone', kurIpucu: 'In Safari tap Share ⬆︎, then “Add to Home Screen”.', vurus: 'Paw taps', yuklenemedi: 'Could not load the model. Please reload the page.'};
const TR = navigator.language.toLowerCase().startsWith('tr');
if (!TR) { document.documentElement.lang = 'en'; document.title = EN.baslik; for (const e of document.querySelectorAll('[data-yazi]')) e.textContent = EN[e.dataset.yazi]; }

// ---- telefonda uygulama gibi: ana ekrana eklenir; Android sorar, iPhone'da Safari'nin Paylaş menüsünden ----
{
  const kur = document.getElementById('kur'), ipucu = document.getElementById('kur-ipucu');
  const kurulu = matchMedia('(display-mode: standalone)').matches || navigator.standalone;
  const iOS = /iphone|ipad|ipod/i.test(navigator.userAgent) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1);
  let istem = null;
  if (kur) {
    addEventListener('beforeinstallprompt', e => { e.preventDefault(); istem = e; kur.hidden = false; });
    addEventListener('appinstalled', () => { kur.hidden = ipucu.hidden = true; });
    if (iOS && !kurulu) kur.hidden = false;
    kur.addEventListener('click', async () => { if (istem) { istem.prompt(); await istem.userChoice; istem = null; kur.hidden = true; } else ipucu.hidden = !ipucu.hidden; });
  }
  if (kur && 'serviceWorker' in navigator && isSecureContext) navigator.serviceWorker.register('sw.js').catch(() => {});
}

// ---- sahne ----
const renderer = new THREE.WebGLRenderer({antialias: true, alpha: true});
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
document.body.prepend(renderer.domElement);
const scene = new THREE.Scene();
const camera = new THREE.PerspectiveCamera(32, 1, 0.05, 40);
const bakis = new OrbitControls(camera, renderer.domElement);
Object.assign(bakis, {enablePan: false, enableDamping: true, minDistance: 1.1, maxDistance: 9, minPolarAngle: 0.6, maxPolarAngle: 1.5});   // odanın çevresinde dönülür
const gok = new THREE.HemisphereLight(0xffffff, 0x8a7a6a, 1.9); scene.add(gok);
const gunes = new THREE.DirectionalLight(0xfff2e4, 2.3); gunes.position.set(-1, 2.2, 1.6); gunes.castShadow = true;
gunes.shadow.mapSize.set(2048, 2048); Object.assign(gunes.shadow.camera, {left: -2.4, right: 2.4, top: 2.4, bottom: -2.4, near: 0.1, far: 7}); gunes.shadow.bias = -0.0005; gunes.shadow.radius = 3; scene.add(gunes);
const oda = odayiKur(scene), ortu = ortuYap(scene);
const YUKARI = new THREE.Vector3(0, 1, 0);

// ---- peluş top ----
const top_ = pelusTop(0.046); top_.visible = false; scene.add(top_);

// ---- yerleşim: pencere ve yanında ev sol duvarda; öteki eşyalar dekor.js'te ----
const ev = new THREE.Group(), pencere = new THREE.Group(), kedi = new THREE.Group();
pencere.rotation.y = Math.PI;   // yüzü odaya (+x). π/2 olsaydı +z'ye bakardı: aşağıdaki yerel ölçüler ona göre
pencere.position.set(-WX + 0.275, 0, -0.45); oda.pencereYeri(pencere);
ev.position.set(-WX + 0.265, 0, 0.62); ev.rotation.y = Math.PI;   // evin yüzü de odaya
scene.add(ev, pencere, kedi);
const pen = (x, y, z) => new THREE.Vector3(x, y, z).applyAxisAngle(YUKARI, pencere.rotation.y - Math.PI / 2).add(pencere.position);   // pencerenin yerine göre nokta
const penKutu = (x0, x1, y0, y1, z0, z1) => new THREE.Box3().setFromPoints([pen(x0, y0, z0), pen(x1, y1, z1)]);
const ILK_ACI = 0.38;   // hafif sağdan bakar: pencere duvarı da kapı da görünsün
let kuruldu = false, evKutusu = null;
function yerles() {
  const w = innerWidth, h = innerHeight, dar = w / h < 0.9;
  renderer.setSize(w, h); camera.aspect = w / h; camera.fov = dar ? 46 : 30; camera.updateProjectionMatrix();
  const genislik = dar ? 3.3 : 4.35, egim = dar ? 0.86 : 0.48, aci = kuruldu ? bakis.getAzimuthalAngle() : ILK_ACI;
  const uzak = THREE.MathUtils.clamp(genislik / 2 / Math.tan(THREE.MathUtils.degToRad(camera.fov / 2)) / camera.aspect, 4.0, 8.4);   // yatayda oda, düşeyde ağacın tepesi sığsın
  bakis.target.set(0, dar ? 0.36 : 0.46, dar ? 0.04 : 0.02);   // uzun pencere ve tavan lambası da görünsün   // ağacın tepesindeki Dobby de görünsün
  camera.position.set(Math.sin(aci) * Math.cos(egim) * uzak, bakis.target.y + Math.sin(egim) * uzak, bakis.target.z + Math.cos(aci) * Math.cos(egim) * uzak);
  bakis.update(); kuruldu = true;
}
addEventListener('resize', yerles); yerles();

// ---- model ve hareketler ----
const yukle = new GLTFLoader();
let mixer = null, klipler = {}, aktif = null, model = null, sonKlip = null;
function golgeli(o) { o.traverse(m => { if (m.isMesh) { m.castShadow = true; m.receiveShadow = true; m.frustumCulled = false; } }); return o; }
function kediYukle(ad, ilerleme) {
  return new Promise((ok, red) => yukle.load(MODELLER + ad + '.glb', g => {
    egilSakli = []; if (model) kedi.remove(model); model = golgeli(g.scene); klipler = Object.fromEntries(g.animations.map(a => [a.name, a]));
    model.updateMatrixWorld(true); pozUret(model, klipler); kedi.add(model);   // sırtüstü, pati atma, komutlar, tırmalama (pozlar.js)
    mixer = new THREE.AnimationMixer(model); aktif = null;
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
const bakanYon = () => bakis.getAzimuthalAngle() + Math.PI / 2, izleyiciye = () => bakanYon() + rastgele(-0.2, 0.2);   // oturunca yüzü kameraya
const aciFarki = (a, b) => Math.abs(Math.atan2(Math.sin(a - b), Math.cos(a - b)));
async function gec(hedef, {cevrilme = true} = {}) {
  if (durus === 'agacta') await agactan();
  if (durus === 'kumda') await kumdan();
  if (durus === 'pencerede') await pencereden();
  if (durus === 'evde') await evden();
  if (durus === 'isiniyor') await isinmadan();
  if ((durus === 'yatiyor' || durus === 'uyuyor') && (sonKlip.ad === 'sirtustu' || sonKlip.ad === 'side')) { klip('sleep', {dongu: true, gecis: 0.8}); await gecen(0.8, true); }   // önce karnının üstüne döner
  let i = SIRA.indexOf(durus); const j = SIRA.indexOf(hedef);
  if (cevrilme && i === 0 && j > 0 && aciFarki(kedi.rotation.y, bakanYon()) > 0.7) await don(izleyiciye());
  while (i < j) { await oynat(GECIS[i], {kesin: true}); durus = SIRA[++i]; }
  while (i > j) { await oynat(GECIS[i - 1], {ters: true, kesin: true}); durus = SIRA[--i]; }
}
async function yuru(x, z, y = 0) {   // y: minder gibi hafif yüksek bir yer
  await gec('ayakta');
  if (Math.hypot(x - kedi.position.x, z - kedi.position.z) < 0.04) { kedi.position.y = y; return; }
  klip('walk', {dongu: true});
  await bekle(dt => {
    const dx = x - kedi.position.x, dz = z - kedi.position.z, l = Math.hypot(dx, dz); kedi.rotation.y = yaklas(kedi.rotation.y, acisi(dx, dz), dt * 7); kedi.position.y += (y - kedi.position.y) * Math.min(1, dt * 6);
    if (l <= HIZ * dt + 0.005) { kedi.position.set(x, y, z); return true; }
    kedi.position.x += dx / l * HIZ * dt; kedi.position.z += dz / l * HIZ * dt; return false;
  });
}
async function don(aci) { await bekle(dt => { kedi.rotation.y = yaklas(kedi.rotation.y, aci, dt * 8); return Math.abs(Math.atan2(Math.sin(aci - kedi.rotation.y), Math.cos(aci - kedi.rotation.y))) < 0.04; }, true); kedi.rotation.y = aci; }

// pencerenin altında kaloriferdeki yatak: önünde durur; wup hareketi çömelip sıçrayarak yatağa çıkar (tersi iniş)
const onu = () => pen(0, 0, 0.22);
async function yataginOnune() { const a = pen(-0.12, 0, 0.30), o = onu(); await yuru(a.x, a.z); await yuru(o.x, o.z); }
// wup tüneğin yerinden öne çömelir: başta onu() kadar öndedir, çömelirken o kadar geri alınır ki yerinde kalsın. kup: aynı
// sıçrama (hareketin ilk %62'si), sonra yan yatar
async function yatagaCik(ad, ters, sicrama = 1) {
  const o = onu(), sure = klipler[ad].duration; let t = 0; klip(ad, {ters});
  await bekle(dt => { t = Math.min(sure, t + dt); const u = Math.min(1, (ters ? sure - t : t) / sure / sicrama); kedi.position.lerpVectors(pencere.position, o, 1 - THREE.MathUtils.smoothstep(u, 0, 0.24)); return t >= sure - 0.02; }, true);
}
async function pencereye(sure) {
  if (durus !== 'pencerede') { await yataginOnune(); await don(pencere.rotation.y); durus = 'pencerede'; await yatagaCik('wup', false); }
  kalan = sure; klip('wsit', {dongu: true});
}
// serçe: dışarıya konar, Dobby başıyla takip eder
let kusZamani = 0;
async function kusIzle() {
  const sure = klipler.wkus.duration; let t = 0; klip('wkus'); kusZamani = performance.now() + 45000 + Math.random() * 60000;
  try { await bekle(dt => { t += dt; oda.serce(Math.min(1, t / sure)); return t >= sure - 0.02; }); } finally { oda.serce(null); }
  klip('wsit', {dongu: true});
}
async function pencereden() { await yatagaCik('wup', true); durus = 'ayakta'; klip('stand', {dongu: true}); await gecen(0.1, true); }
// ısınmak: kaloriferin yatağına sıçrar, yan yatıp bir patisi kaloriferde uyur
async function isinmaya(sure) {
  if (durus !== 'isiniyor') { await yataginOnune(); await don(pencere.rotation.y); durus = 'isiniyor'; await yatagaCik('kup', false, 0.62); }
  kalan = sure; klip('kuyku', {dongu: true});
}
async function isinmadan() { await yatagaCik('kup', true, 0.62); durus = 'ayakta'; klip('stand', {dongu: true}); await gecen(0.1, true); }

// ev: kapının önüne yürür, solup içeriden kapıda belirir (hin), sonra yatar
const evde = (x, z) => new THREE.Vector3(x, 0, z).applyAxisAngle(YUKARI, ev.rotation.y - Math.PI / 2).add(ev.position);   // evin önüne göre yer
const kapi = () => evde(-0.19, 0.30);
async function evine(sure) {
  if (durus !== 'evde') {
    const on = evde(-0.14, 0.42), ic = evde(-0.19, 0.27); await yuru(on.x, on.z); await yuru(ic.x, ic.z); await don(ev.rotation.y + Math.PI / 2);
    await soldur(0); kedi.position.copy(ev.position); kedi.rotation.y = ev.rotation.y; klip('hin', {gecis: 0}); durus = 'evde'; await soldur(1); await gecen(klipler.hin.duration, true); await oynat('hpeek');
  }
  kalan = sure;
}
// evde uyku: kapıdaki duruşundan içeride kıvrılır; uyanınca tersine döner
let evUyku = null;
async function evdeUyu() { if (evUyku) return; const [g, p] = secim([['hcene', 'hchin'], ['hdon', 'hside']]); await oynat(g, {kesin: true}); evUyku = g; klip(p, {dongu: true}); }
async function evdeUyan() { if (!evUyku) return; const g = evUyku; evUyku = null; await oynat(g, {ters: true, kesin: true}); }
async function evden() {
  await evdeUyan(); await oynat('hin', {ters: true, kesin: true}); await soldur(0);
  const k = evde(-0.19, 0.50); kedi.position.set(k.x, 0, k.z); kedi.rotation.y = ev.rotation.y - Math.PI / 2; klip('stand', {dongu: true, gecis: 0}); durus = 'ayakta'; await soldur(1);   // arkası kapının içinde kalmasın
}

// ---- eşyaları: mama ve su kabına eğilir, kum kabına girip kumu eşeler ----
async function zipla(x, y, z, one, sn = 0.55) {   // kavisli sıçrayış; one: yolun katların önünden geçmesi için itilen yön
  const bas = kedi.position.clone(), hedef = new THREE.Vector3(x, y, z), orta = bas.clone().add(hedef).multiplyScalar(0.5); orta.y = Math.max(bas.y, y) + 0.16; if (one) orta.add(one);
  let t = 0; klip('leap', {hiz: klipler.leap.duration / sn});
  if (Math.hypot(x - bas.x, z - bas.z) > 0.05) await don(Math.atan2(x - bas.x, z - bas.z));
  await bekle(dt => { t = Math.min(1, t + dt / sn); const a = (1 - t) ** 2, b = 2 * (1 - t) * t, c = t * t; kedi.position.set(a * bas.x + b * orta.x + c * hedef.x, a * bas.y + b * orta.y + c * hedef.y, a * bas.z + b * orta.z + c * hedef.z); return t >= 1; }, true);
  await oynat('land', {kesin: true});
}
// boynunu eğince ağzının yeri (modelden ölçüldü): 22 cm önünde, 9 cm yanında, 18 cm yukarıda; yükseltilmiş kap tam orada
const AGIZ = new THREE.Vector3(-0.092, 0, 0.223);
async function kaptan(ad) {   // kabın başına gelir, ayakta boynunu eğip yer (mama) ya da içer (su), sonra oturup ağzını yalar
  const aci = Math.PI + (ad === 'mama' ? 0.12 : -0.12), dur = oda.yer(ad).sub(AGIZ.clone().applyAxisAngle(YUKARI, aci));   // kaplar arka duvar dibinde
  await yuru(dur.x, dur.z); await don(aci); klip('stand', {dongu: true});
  egilHedef = 1.5; try { await gecen(rastgele(3.5, 5.5)); } finally { egilHedef = 0; }
  await gecen(0.5); await gec('oturuyor'); await oynat('lick');
}
// kapalı kum kabı: önündeki açıklıktan yürüyerek girer, içeride yüzü dışarı dönük oturup eşeler, çıkar
const kumYeri = z => oda.yonu('kum').multiplyScalar(z).add(oda.yer('kum'));
async function ileri(n) {   // duruşuna bakmadan n'ye yürür (kabın içi): kesilmez
  klip('walk', {dongu: true});
  await bekle(dt => { const d = n.clone().sub(kedi.position), l = d.length(); if (l <= HIZ * dt + 0.005) { kedi.position.copy(n); return true; } kedi.position.addScaledVector(d, HIZ * dt / l); return false; }, true);
}
const kumEsigi = () => kumYeri(0.30).setY(0.005);
async function kumdan() { await ileri(kumEsigi()); kuyrukHedef = 0; await ileri(kumYeri(0.64)); durus = 'ayakta'; klip('stand', {dongu: true}); }
async function kuma() {   // kemerden yürüyerek girer, döner, kuyruğunu kaldırıp çömelir, eşelenip çıkar
  if (durus === 'kumda') return;
  const on = kumYeri(0.64), aci = oda.esya.kum.rotation.y;
  await yuru(on.x, on.z); await don(aci + Math.PI); durus = 'kumda'; await ileri(kumEsigi()); kuyrukHedef = 1; await ileri(kumYeri(0.0).setY(0.03)); await don(aci);
  await oynat('crouch'); await gecen(rastgele(3, 4.5)); await oynat('stalk'); await oynat('crouch', {ters: true});
  await kumdan(); await gec('oturuyor'); await oynat('groom');
}
// eğilme: ayaktaki kedinin boynunu kaba indirir, çenesini oynatır; kum kabında kuyruğunu kaldırır. Karıştırıcı yalnız
// değişeni yazdığı için eskisi her karede geri konur
let egilme = 0, egilHedef = 0, egilSakli = [], kuyruk = 0, kuyrukHedef = 0;
function egilGeri() { for (const [k, q] of egilSakli) k.quaternion.copy(q); egilSakli = []; }
function egil(dt, t) {
  egilme += (egilHedef - egilme) * Math.min(1, dt * 3.5); kuyruk += (kuyrukHedef - kuyruk) * Math.min(1, dt * 4);
  if ((egilme < 0.01 && kuyruk < 0.01) || !model) return;
  const [b1, b2, bas, cene, ...k] = ['neck1', 'neck2', 'head', 'jaw', 'tail01', 'tail03', 'tail05', 'tail07'].map(a => model.getObjectByName(a)); if (!b1 || !b2 || !bas || !cene) return;
  egilSakli = [b1, b2, bas, cene, ...k].map(k => [k, k.quaternion.clone()]); kedi.updateWorldMatrix(true, true);
  const yan = new THREE.Vector3().crossVectors(YUKARI, new THREE.Vector3(Math.sin(kedi.rotation.y), 0, Math.cos(kedi.rotation.y)));
  const cevir = (k, a) => { const dunya = new THREE.Quaternion().setFromAxisAngle(yan, a).multiply(k.getWorldQuaternion(new THREE.Quaternion())); k.quaternion.copy(k.parent.getWorldQuaternion(new THREE.Quaternion()).invert().multiply(dunya)); k.updateWorldMatrix(false, true); };
  const yalama = Math.max(0, Math.sin(t / 1000 * 11)) * Math.min(1, egilme / 0.2);
  if (egilme >= 0.01) { cevir(b1, 0.50 * egilme); cevir(b2, 0.42 * egilme); cevir(bas, 0.20 * egilme + 0.03 * yalama); cevir(cene, 0.14 * yalama); }
  if (kuyruk >= 0.01) { cevir(k[0], 0.75 * kuyruk); cevir(k[1], 0.40 * kuyruk); cevir(k[2], 0.30 * kuyruk); cevir(k[3], 0.25 * kuyruk); }   // kuyruk yukarı
}

// ---- kedi ağacı: kat kat sıçrayıp en üstteki yatağa çıkar; orada oturur, yatar, uyur ----
let agacPoz = 0;   // 0 ayakta, 1 oturuyor, 2 yatıyor, 3 uyuyor
async function agacPozu(j) { while (agacPoz < j) { await oynat(GECIS[agacPoz], {kesin: true}); agacPoz++; } while (agacPoz > j) { agacPoz--; await oynat(GECIS[agacPoz], {ters: true, kesin: true}); } }
const agacOnu = () => oda.esya.agac.localToWorld(new THREE.Vector3(-0.08, 0, 0.50));
const agacOne = (m = 0.55) => new THREE.Vector3(0, 0, m).applyAxisAngle(YUKARI, oda.esya.agac.rotation.y);
async function agaca(sure) {
  if (durus !== 'agacta') {
    const [k1, k2, tepe] = oda.agacKatlari(), on = agacOnu();
    await yuru(on.x, on.z); durus = 'agacta'; agacPoz = 0;
    await zipla(k1.x, k1.y, k1.z, agacOne(0.42)); await zipla(k2.x, k2.y, k2.z, agacOne()); await zipla(tepe.x, tepe.y, tepe.z, agacOne());
    await don(pencereyeBak()); await agacPozu(1);
  }
  kalan = sure;
}
const pencereyeBak = () => { const c = pen(0, 0, -0.2); return Math.atan2(c.x - kedi.position.x, c.z - kedi.position.z); };   // tepeden dışarıya
async function agactaSeyret() {   // oturup dışarıyı izler; gündüz bazen serçe gelir
  await agacPozu(1); await don(pencereyeBak());
  if (oda.gunduz() && Math.random() < 0.6) { let t = 0; try { await bekle(dt => { t += dt; oda.serce(Math.min(1, t / 6)); return t >= 6; }); } finally { oda.serce(null); } } else await gecen(rastgele(4, 7));
}
async function agactan() {
  const [k1, k2] = oda.agacKatlari(), on = agacOnu(); await agacPozu(0);
  await zipla(k2.x, k2.y, k2.z, agacOne()); await zipla(k1.x, k1.y, k1.z, agacOne()); await zipla(on.x, 0, on.z, agacOne(0.30)); durus = 'ayakta';
}
// direkte tırnak törpüler: arka patileri yerde şahlanır (pozlar.js: tirmik)
async function tirmala() {
  const p = oda.direk(), aci = oda.esya.agac.rotation.y + Math.PI, pati = klipler.tirmik.userData.pati;
  const dur = p.clone().sub(new THREE.Vector3(pati.x, 0, pati.z + 0.045).applyAxisAngle(YUKARI, aci)).setY(0), on = dur.clone().add(agacOne(0.18));
  await yuru(on.x, on.z); await yuru(dur.x, dur.z); await don(aci);
  klip('tirmik', {dongu: true, gecis: 0.35}); await gecen(rastgele(3, 5)); klip('stand', {dongu: true, gecis: 0.35}); await gecen(0.45, true);
  await gec('oturuyor'); await oynat('groom');
}

// ---- minder: sevdiği biçimlerde yatar (karnının üstünde, yan, sırtüstü, başı dik); başı odanın ortasına döner ----
const YATIS = ['sleep', 'sleep', 'side', 'sirtustu', 'sirtustu', 'loaf'];
const mindersin = () => { const m = oda.yer('minder'); return Math.hypot(kedi.position.x - m.x, kedi.position.z - m.z) < 0.12; };
async function mindere(sure, poz = secim(YATIS)) {
  if (!(mindersin() && (durus === 'yatiyor' || durus === 'uyuyor'))) {
    const m = oda.yer('minder'), k = klipler[poz].userData, aci = Math.atan2(-m.x, -m.z) - k.bas, yeri = m.clone().sub(k.orta.clone().applyAxisAngle(YUKARI, aci));
    await yuru(yeri.x, yeri.z, MINDER_IC); await don(aci); await gec('yatiyor', {cevrilme: false});
    if (poz === 'sleep') await gec('uyuyor'); else if (poz !== 'loaf') { durus = 'uyuyor'; klip(poz, {dongu: true, gecis: 1.1}); await gecen(1.1, true); }
  }
  kalan = sure; if (durus === 'yatiyor') await oynat('loaf');
}

// ---- oyuncaklar: iplik balık ve kendi kendine giden top ----
let balikHedef = null;
function puanYaz(metin, sure) { const e = document.getElementById('puan'); e.textContent = metin; if (sure) setTimeout(() => { if (e.textContent === metin) e.textContent = ''; }, sure * 1000); }
function vurdu() { vurus++; puanYaz((TR ? 'Pati vuruşu' : EN.vurus) + ': ' + vurus); }
function balikDurt(yon) {
  const f = oda.esya.balik;
  balikHedef = {x: THREE.MathUtils.clamp(f.position.x + yon * rastgele(0.05, 0.12), -0.6, 0.6), z: THREE.MathUtils.clamp(f.position.z + rastgele(-0.07, 0.07), -0.4, 0.45), don: f.rotation.y + rastgele(-1.6, 1.6), t: 0}; vurdu();
}
function balikIsle(dt) {
  const f = oda.esya.balik, h = balikHedef; if (!h) return;
  h.t += dt; const k = Math.min(1, dt * 7);
  f.position.x += (h.x - f.position.x) * k; f.position.z += (h.z - f.position.z) * k; f.rotation.y += (h.don - f.rotation.y) * k; f.position.y = h.t < 0.3 ? 0.04 * Math.sin(Math.PI * h.t / 0.3) : 0;
  if (h.t > 1) { f.position.y = 0; balikHedef = null; }
}
async function balikOyna() {
  const f = oda.esya.balik.position, yan = f.x > kedi.position.x ? -1 : 1, aci = -yan * Math.PI / 2;
  await yuru(f.x + yan * 0.23, f.z); await don(aci);
  await oynat('crouch', {kesin: true}); await oynat('stalk'); await patiAt(aci, () => balikDurt(-yan)); await oynat('crouch', {ters: true, kesin: true});
  await oynat('sniff'); await izle(1.5);
}
// çömelmişken sağ patisiyle savurur; savurduğu an vur() çağrılır
async function patiAt(aci, vur) { klip('patlat', {gecis: 0.1}); await gecen(0.2, true); vur(new THREE.Vector3(Math.cos(aci), 0, -Math.sin(aci)), new THREE.Vector3(Math.sin(aci), 0, Math.cos(aci))); await gecen(klipler.patlat.duration - 0.2, true); }
const akilli = {kalan: 0, sonra: 0, hiz: new THREE.Vector3()};
function akilliIsle(dt, t) {
  const top = oda.esya.akilli, p = top.position; top.userData.yak(t, akilli.kalan > 0);
  if (akilli.kalan > 0) {
    akilli.kalan -= dt;
    if ((akilli.sonra -= dt) <= 0) { akilli.sonra = rastgele(0.5, 1.6); if (Math.random() < 0.15) akilli.hiz.set(0, 0, 0); else { const a = rastgele(0, Math.PI * 2), v = rastgele(0.18, 0.40); akilli.hiz.set(Math.cos(a) * v, 0, Math.sin(a) * v); } }
  } else akilli.hiz.multiplyScalar(Math.pow(0.05, dt));
  p.addScaledVector(akilli.hiz, dt);
  if (p.x < -0.80 || p.x > 0.75) { p.x = THREE.MathUtils.clamp(p.x, -0.80, 0.75); akilli.hiz.x *= -1; }
  if (p.z < -0.60 || p.z > 0.55) { p.z = THREE.MathUtils.clamp(p.z, -0.60, 0.55); akilli.hiz.z *= -1; }
  const v = akilli.hiz.length(); if (v > 0.01) top.userData.ic.rotateOnWorldAxis(new THREE.Vector3(akilli.hiz.z, 0, -akilli.hiz.x).normalize(), v * dt / TOP_R);
}
async function akilliOyna() {
  akilli.kalan = 25; akilli.sonra = 0.3; await gec('ayakta');
  const top = oda.esya.akilli.position;
  while (akilli.kalan > 0) {
    klip('walk', {dongu: true, hiz: 1.5});
    await bekle(dt => {
      const yan = kedi.position.x < top.x ? -1 : 1, dx = top.x + yan * 0.23 - kedi.position.x, dz = top.z - kedi.position.z, l = Math.hypot(dx, dz); if (l < 0.035 || akilli.kalan <= 0) return true;
      kedi.rotation.y = yaklas(kedi.rotation.y, acisi(dx, dz), dt * 8); const a = Math.min(l, HIZ * 1.5 * dt); kedi.position.x += dx / l * a; kedi.position.z += dz / l * a; kedi.position.y *= 0.8; return false;
    });
    if (akilli.kalan <= 0) break;
    const yan = kedi.position.x < top.x ? -1 : 1, aci = -yan * Math.PI / 2; await don(aci);
    await patiAt(aci, (yana, ileriY) => { if (Math.hypot(top.x - kedi.position.x, top.z - kedi.position.z) < 0.34) { akilli.hiz.copy(yana).multiplyScalar(rastgele(0.2, 0.35)).addScaledVector(ileriY, rastgele(0.2, 0.3)); akilli.sonra = rastgele(0.8, 1.4); vurdu(); } });
  }
  await gec('oturuyor'); await oynat('happy');
}

// ---- örtü: sürüklenip mindere ya da yatağa serilir; yatarken üstüne bırakılınca örtülür ----
const yatakOrta = () => pen(-0.03, YATAK_UST, -0.09);
const yatakKutusu = () => penKutu(-0.32, 0.26, YATAK_UST - 0.03, YATAK_UST + 0.26, -0.22, 0.05);
function yattigiYer() {   // 'yatak', 'minder', 'agac', 'yer'; yatmıyorsa ya da kalkıyorsa null
  const k = sonKlip || {}; if (k.ters && (k.ad === 'liedown' || k.ad === 'kup')) return null;
  if (durus === 'isiniyor') return k.ad === 'kuyku' || k.ad === 'kbak' ? 'yatak' : null;
  if (durus === 'agacta') return agacPoz >= 2 ? 'agac' : null;
  if (durus === 'yatiyor' || durus === 'uyuyor') return mindersin() ? 'minder' : 'yer';
  return null;
}
const ortuluNokta = new THREE.Vector3(); let ortuYasi = 0;
const ortulu = () => ortu.tur() === 'ortulu' && ortuYasi < 120;   // örtülüyken kalkmaz; iki dakika sonra canı isterse kalkar
function orteDobby(yer) {
  const y = kedi.position.y, yuzey = yer === 'yatak' ? () => YATAK_UST : yer === 'minder' ? minderYuzeyi : () => y;
  const kollar = ['sirtustu', 'side', 'loaf'].includes(sonKlip.ad);   // sevdiği gibi kolları dışarıda
  ortu.ort(model, yuzey, yer, {kollar, sinir: yer === 'yatak' ? yatakSiniri : null}); ortuluNokta.copy(kedi.position); ortuYasi = 0; kalan = Math.max(kalan, 60);
  puanYaz(TR ? 'Üstünü örttün 🤍' : 'You tucked him in 🤍', 4);
}
// minderin kendi ölçüsünde (u en, w boy) yüzey: içi alçak, kenarı kabarık, dışı yer
function minderKesiti(u, w) { const d = Math.max(Math.abs(u) - 0.150, Math.abs(w) - 0.095, 0); return d <= 0 ? MINDER_IC : d < 0.035 ? MINDER_IC + (MINDER_KENAR + 0.006 - MINDER_IC) * d / 0.035 : d < 0.085 ? MINDER_KENAR + 0.006 : Math.max(0, MINDER_KENAR + 0.006 - (d - 0.085) * 2.5); }
function minderYuzeyi(x, z) { const m = oda.yer('minder'), a = oda.esya.minder.rotation.y, dx = x - m.x, dz = z - m.z; return minderKesiti(Math.cos(a) * dx - Math.sin(a) * dz, Math.sin(a) * dx + Math.cos(a) * dz); }
const minderSer = () => ortu.ser('minder', oda.yer('minder'), -oda.esya.minder.rotation.y, 0.47, 0.35, (u, w) => minderKesiti(u, w) + 0.008);
function yatakSiniri(x, z) {   // örtü yatağın tahtalarının arasında kalır
  const don_ = pencere.rotation.y - Math.PI / 2, d = new THREE.Vector3(x, 0, z).sub(pencere.position).applyAxisAngle(YUKARI, -don_);
  d.x = THREE.MathUtils.clamp(d.x, -0.29, 0.22); d.z = THREE.MathUtils.clamp(d.z, -0.20, 0.035); d.applyAxisAngle(YUKARI, don_).add(pencere.position); return [d.x, d.z];
}
const yatakSer = () => ortu.ser('yatak', yatakOrta(), -(pencere.rotation.y - Math.PI / 2), 0.34, 0.22, () => YATAK_UST + 0.008);
function ortuBirak() {   // kalkınca örtü kaldığı yerde durur
  if (ortu.yer() === 'minder') minderSer(); else if (ortu.yer() === 'yatak') yatakSer(); else ortu.katla(new THREE.Vector3(THREE.MathUtils.clamp(ortuluNokta.x + 0.16, -1.3, 1.3), 0, THREE.MathUtils.clamp(ortuluNokta.z + 0.2, -0.95, 0.95)));
}
function ortuIsle(dt) {
  if (ortu.tur() !== 'ortulu') return;
  ortuYasi += dt; if (yattigiYer() !== ortu.yer() || kedi.position.distanceTo(ortuluNokta) > 0.08) return ortuBirak();
  ortu.guncelle(dt);
}
ortu.katla(new THREE.Vector3(1.27, 0, -0.13), 0.3);   // katlı, minderin yanında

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
// ---- gece ve gündüz: saate göre kendiliğinden; düğmelerle elle de. Lamba geceleri kendiliğinden yanar ----
const DENEME_SAATI = new URLSearchParams(location.search).get('saat');   // ?saat=21: akşamı denemek için
const simdi = () => { const d = new Date(); if (DENEME_SAATI !== null) d.setHours(+DENEME_SAATI, 0); return d; };
let geceElle = null, lambaElle = null;   // null: kendiliğinden
function saatteGece() { const d = simdi(), s = d.getHours() + d.getMinutes() / 60; return s >= 19.5 || s < 6 ? 1 : s >= 18 ? (s - 18) / 1.5 : s < 7.5 ? (7.5 - s) / 1.5 : 0; }
const hedefGece = () => geceElle ?? saatteGece(), geceMi = () => hedefGece() > 0.5, lambaAcik = () => lambaElle ?? geceMi();
let geceG = hedefGece(), lambaG = lambaAcik() ? 1 : 0;
const GECE_GOK = new THREE.Color(0xa9b8e8), GECE_AY = new THREE.Color(0x9db4ff), LAMBA_GOK = new THREE.Color(0xffe0bd), metaRenk = document.querySelector('meta[name="theme-color"]');
function isikUygula() {
  const g = geceG, l = lambaG, los = g * (1 - l);   // los: gece, lamba sönük
  gok.intensity = 1.9 - 1.30 * g + 0.04 * los; gok.color.set(0xffffff).lerp(GECE_GOK, g).lerp(LAMBA_GOK, 0.6 * g * l); gunes.intensity = 2.3 - 2.05 * g + 0.22 * los; gunes.color.set(0xfff2e4).lerp(GECE_AY, g);   // gece: ay ışığı gölge yapar, sıcak ışık lambadan
  oda.aksam(g, l); document.body.classList.toggle('gece', g > 0.5); if (metaRenk) metaRenk.content = g > 0.5 ? '#2a2430' : '#efe6dc';   // telefonun üst çubuğu da
}
function isikAdim(dt) {   // yumuşak geçiş
  const hg = hedefGece(), hl = lambaAcik() ? 1 : 0; if (Math.abs(hg - geceG) < 0.001 && Math.abs(hl - lambaG) < 0.001) return;
  geceG += (hg - geceG) * Math.min(1, dt * 2.5); lambaG += (hl - lambaG) * Math.min(1, dt * 8); isikUygula();
}
const gunD = document.getElementById('gun'), lambaD = document.getElementById('lamba');
function dugmeYazilari() {
  gunD.textContent = geceMi() ? (TR ? '☀️ Gündüz' : '☀️ Day') : (TR ? '🌙 Gece' : '🌙 Night');
  lambaD.textContent = lambaAcik() ? (TR ? '💡 Işığı kapat' : '💡 Light off') : (TR ? '💡 Işığı aç' : '💡 Light on');
}
function lambaBas() {   // geceleyin ışığı kapatınca uykuya gider, açınca uyanır
  lambaElle = !lambaAcik(); dugmeYazilari();
  if (!mixer || !geceMi()) return;
  if (!lambaAcik()) emret(ISLER.uykuVakti); else if (durus === 'evde' || durus === 'uyuyor') emret(ISLER.uyan);
}
gunD.addEventListener('click', () => { geceElle = geceMi() ? 0 : 1; lambaElle = null; dugmeYazilari(); if (mixer && !geceMi() && (durus === 'evde' || durus === 'uyuyor')) emret(ISLER.uyan); });
lambaD.addEventListener('click', lambaBas);
dugmeYazilari();

const bosYer = () => new THREE.Vector3(rastgele(-0.75, 0.65), 0, rastgele(-0.50, 0.52));   // ortadaki oyun alanı
async function serbest() {
  if (durus === 'pencerede') { if (kalan <= 0) return gec('oturuyor'); if (oda.gunduz() && performance.now() > kusZamani && Math.random() < 0.3) { kalan -= 5; return kusIzle(); } const k = secim(['wsit', 'wsit', 'wlook', 'wback']); await oynat(k); klip('wsit', {dongu: true}); await gecen(rastgele(1.5, 4)); kalan -= 4; return; }
  if (durus === 'evde') { if (geceMi()) { await evdeUyu(); await gecen(rastgele(4, 8)); return; } await evdeUyan(); if (kalan <= 0) { await gec('oturuyor'); return; } const [g, p] = secim([['hcene', 'hchin'], ['hyan', 'harm'], ['hdon', 'hside']]); await oynat(g, {kesin: true}); await oynat(p, {kez: 2 + Math.floor(rastgele(0, 3))}); await oynat(g, {ters: true, kesin: true}); await oynat('hpeek'); kalan -= 8; return; }
  if (durus === 'isiniyor') { if (kalan <= 0 && !ortulu()) { await gec('oturuyor'); return; } if (Math.random() < 0.15) await oynat('kbak'); else await oynat('kuyku', {kez: 2}); klip('kuyku', {dongu: true}); kalan -= 6; return; }
  if (durus === 'agacta') {
    if (kalan <= 0 && !ortulu()) { await gec('oturuyor'); return; }
    const r = Math.random(); if (ortulu() || r > 0.7) { await agacPozu(3); await oynat('sleep', {kez: 3}); } else if (r > 0.5) { await agacPozu(2); await oynat('loaf', {kez: 3}); } else await agactaSeyret();
    kalan -= 8; return;
  }
  if ((durus === 'yatiyor' || durus === 'uyuyor') && (ortulu() || (mindersin() && kalan > 0))) { if (sonKlip.ad === 'sirtustu' || sonKlip.ad === 'side') await gecen(5); else await oynat(durus === 'uyuyor' ? 'sleep' : 'loaf', {kez: 2}); kalan -= 8; return; }
  if (pencere.children.length && Math.random() < 0.05) return ISLER.isin();   // kendi de gider ısınır
  if (geceMi() && durus !== 'uyuyor' && Math.random() < (lambaAcik() ? 0.2 : 0.6)) {   // gece uykusu: evi, minderi ya da ağacın tepesi
    const r = Math.random(); if (ev.children.length && r < 0.4) return evine(600); if (r < 0.7) return mindere(rastgele(60, 120), secim(['sleep', 'side', 'sirtustu'])); if (r < 0.85) return agaca(rastgele(30, 60)); await gec('uyuyor'); await oynat('sleep', {kez: 6}); return;
  }
  if (!geceMi() && Math.random() < 0.07) return ISLER[secim(['mama', 'su', 'su', 'kum'])]();   // karnı acıkır, susar
  if (durus === 'oturuyor' || durus === 'ayakta') {   // eşyalarıyla
    const e = Math.random(); if (e < 0.06) return agaca(rastgele(20, 40)); if (e < 0.10) return mindere(rastgele(15, 35)); if (e < 0.13) return balikOyna(); if (e < 0.15 && !geceMi()) return akilliOyna(); if (e < 0.19 && !geceMi()) return tirmala();
  }
  const r = Math.random();
  if (durus !== 'oturuyor' && durus !== 'ayakta' && r < 0.6) { await oynat(durus === 'uyuyor' ? 'sleep' : 'loaf', {kez: 3}); return; }
  if (r < 0.34) { await gec('oturuyor'); await izle(rastgele(2.5, 6)); }
  else if (r < 0.66) { await gec('oturuyor'); await oynat(secim(['lick', 'sniff', 'groom', 'slowblink', 'yawn', 'paw', 'knead'])); }
  else if (r < 0.82) { const y = bosYer(); await yuru(y.x, y.z); await don(secim([0, Math.PI / 2, -Math.PI / 2])); }
  else if (r < 0.87) { await gec('ayakta'); await oynat('stretch'); }
  else if (r < 0.91) { if (durus === 'oturuyor') await oynat('knead'); await gec('yatiyor'); await oynat('loaf', {kez: 3}); }   // yatmadan önce yerini yoğurur
  else if (r < 0.93) { await gec('uyuyor'); await oynat('sleep', {kez: 5}); }
  else if (r < 0.97 && model && pencere.children.length) await pencereye(rastgele(12, 25));
  else if (ev.children.length) await evine(rastgele(14, 30));
}
async function selamla() { kedi.position.set(0.68, 0, -0.95); kedi.rotation.y = 0; await yuru(0, 0.10); await gec('oturuyor'); await oynat('happy', {kez: 2}); }   // kapıdan gelir
async function yasam() {
  let ilk = selamla;
  for (;;) {
    const s = ilk || istek || serbest; ilk = null; istek = null; kesilecek = false;
    try { await s(); } catch (e) { if (e !== KESILDI) { console.error(e); await gecen(1, true); } }
  }
}
function emret(is) { istek = is; kesilecek = true; }

// ---- istekler ----
async function karsiOtur() { await gec('ayakta'); await don(bakis.getAzimuthalAngle() - klipler.sit.userData.yuz); await gec('oturuyor', {cevrilme: false}); }
const ISLER = {
  async sev() {
    if (durus === 'pencerede') { await oynat('wback'); klip('wsit', {dongu: true}); return; }
    if (durus === 'evde') { await evdeUyan(); await oynat('hpeek'); return; }
    if (durus === 'isiniyor') { await oynat('kbak'); klip('kuyku', {dongu: true}); return; }   // başını kaldırıp bakar
    if (durus === 'agacta') { if (agacPoz >= 2) { await agacPozu(2); await oynat('loaf'); } else await oynat('slowblink'); return; }
    if (durus === 'yatiyor' || durus === 'uyuyor') { await gec('yatiyor'); await oynat('loaf'); return; }
    await gec('oturuyor'); await oynat(secim(['happy', 'rub', 'knead'])); await izle(2);
  },
  async uykuVakti() { if (ev.children.length && Math.random() < 0.5) { await evine(600); await evdeUyu(); } else await mindere(180, secim(['sleep', 'side', 'sirtustu'])); },
  async tirmik() { await tirmala(); },
  async hava() { const u = oda.esya.hava.userData; u.degis(); puanYaz(u.acik ? (TR ? 'Hava temizleyici açık' : 'Air purifier on') : (TR ? 'Hava temizleyici kapalı' : 'Air purifier off'), 3); },
  // komutlar: önce karşısına geçip oturur
  async otur() { await karsiOtur(); klip('sit', {dongu: true}); await gecen(8); },
  async bekle() { await karsiOtur(); puanYaz(TR ? 'Bekliyor…' : 'Staying…'); try { for (let i = 0; i < 12; i++) await izle(3); } finally { puanYaz(''); } puanYaz(TR ? 'Aferin! 🤍' : 'Good boy! 🤍', 4); await oynat('happy'); },
  async pati() { await karsiOtur(); await oynat('pativer'); klip('sit', {dongu: true}); await gecen(2); },
  async cak() { await karsiOtur(); await oynat('cak'); await oynat('happy'); },
  async uyan() { await gec('oturuyor'); await gec('ayakta'); await oynat('stretch'); await gec('oturuyor'); },
  async mama() { await kaptan('mama'); },
  async su() { await kaptan('su'); },
  async kum() { await kuma(); },
  async agac() { if (durus === 'agacta') await gec('oturuyor'); else await agaca(45); },
  async minder() { await mindere(45); },
  async balik() { await balikOyna(); },
  async akilli() { await akilliOyna(); },
  async odul() { await gec('oturuyor'); if (aciFarki(kedi.rotation.y, bakanYon()) > 0.35) { await gec('ayakta'); await don(bakanYon()); await gec('oturuyor', {cevrilme: false}); } await oynat('treat', {kez: 5}); await oynat('happy'); },   // tüp bu açıdan ağzında görünür
  async pencere() { if (pencere.children.length) { if (durus === 'pencerede') await gec('oturuyor'); else await pencereye(40); } },
  async uyu() { if (ev.children.length) { if (durus === 'evde') await gec('oturuyor'); else { await evine(geceMi() ? 600 : 60); if (geceMi()) await evdeUyu(); } } },
  async isin() { if (pencere.children.length) { if (durus === 'isiniyor') await gec('oturuyor'); else await isinmaya(40); } },
};

// ---- top ----
const hizTop = new THREE.Vector3(); let vurus = 0;
function topAt(x, z) { top_.visible = true; top_.position.set(x, 0.45, z); hizTop.set(rastgele(-0.1, 0.1), 0, rastgele(-0.05, 0.05)); }
function topIsle(dt) {
  if (!top_.visible) return;
  const p = top_.position, r = 0.042; hizTop.y -= 3.2 * dt; p.addScaledVector(hizTop, dt);
  if (p.y < r) { p.y = r; if (hizTop.y < -0.25) hizTop.y *= -0.45; else hizTop.y = 0; const k = Math.pow(0.35, dt); hizTop.x *= k; hizTop.z *= k; }
  if (p.x < -0.90 || p.x > 0.80) { p.x = THREE.MathUtils.clamp(p.x, -0.90, 0.80); hizTop.x *= -0.6; }   // eşyaların altına kaçmasın
  if (p.z < -0.70 || p.z > 0.60) { p.z = THREE.MathUtils.clamp(p.z, -0.70, 0.60); hizTop.z *= -0.6; }
  top_.rotation.z -= hizTop.x * dt / r; top_.rotation.x += hizTop.z * dt / r;
}
async function oyna() {
  for (let i = 0; i < 4 && top_.visible; i++) {
    await gecen(0.4);
    const b = top_.position, yan = b.x > kedi.position.x ? -1 : 1, aci = -yan * Math.PI / 2;   // topun yanına, ona dönük gelir
    await yuru(b.x + yan * 0.23, b.z); await don(aci);
    await oynat('crouch', {kesin: true}); if (i === 0) await oynat('stalk');
    await patiAt(aci, (yana, ileriY) => { if (Math.hypot(b.x - kedi.position.x, b.z - kedi.position.z) < 0.36) { hizTop.copy(yana).multiplyScalar(rastgele(0.35, 0.6)).addScaledVector(ileriY, rastgele(0.15, 0.4)).setY(rastgele(0.15, 0.45)); vurdu(); } });
    await oynat('crouch', {ters: true, kesin: true}); await izle(0.6);
  }
  top_.visible = false; await gec('oturuyor'); await oynat('happy');
}

// ---- dokunma ve sürükle bırak ----
const isin = new THREE.Raycaster(), zeminDuzlemi = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0), havaDuzlemi = new THREE.Plane(new THREE.Vector3(0, 1, 0), -0.28);
let basti = null, surukle = null;
const isinKur = e => isin.setFromCamera(new THREE.Vector2(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2), camera);
const kutu = (m, gx, gy, gz, y = 0) => new THREE.Box3(new THREE.Vector3(m.x - gx / 2, m.y + y, m.z - gz / 2), new THREE.Vector3(m.x + gx / 2, m.y + y + gy, m.z + gz / 2));
const kediKutusu = () => (durus === 'isiniyor' || durus === 'pencerede' ? yatakKutusu() : kutu(durus === 'evde' ? kapi() : kedi.position, 0.36, durus === 'yatiyor' || durus === 'uyuyor' ? 0.26 : 0.42, 0.34));
// örtüye basıldıysa sürüklenir; kamera o sırada dönmez (bu dinleyici OrbitControls'tan önce çalışır)
renderer.domElement.addEventListener('pointerdown', e => {
  basti = {x: e.clientX, y: e.clientY, t: performance.now()}; fare = {x: e.clientX, y: e.clientY, t: performance.now()};
  if (!mixer || surukle) return; isinKur(e);
  if (!ortu.vurdu(isin)) return;
  surukle = {id: e.pointerId, x: e.clientX, y: e.clientY, tasindi: false, tur: ortu.tur(), yer: ortu.yer(), nokta: ortu.nerede()}; bakis.enabled = false;
}, true);
addEventListener('pointermove', e => {
  fare = {x: e.clientX, y: e.clientY, t: performance.now()};
  if (!surukle || e.pointerId !== surukle.id) return;
  if (!surukle.tasindi && Math.hypot(e.clientX - surukle.x, e.clientY - surukle.y) > 6) surukle.tasindi = true;
  if (!surukle.tasindi) return;
  isinKur(e); const p = new THREE.Vector3(); if (isin.ray.intersectPlane(havaDuzlemi, p)) { p.x = THREE.MathUtils.clamp(p.x, -WX + 0.1, WX - 0.1); p.z = THREE.MathUtils.clamp(p.z, -DZ + 0.1, DZ - 0.1); ortu.tasi(p); }
});
function geriKoy(s) { if (s.tur === 'ortulu' && yattigiYer() === s.yer) orteDobby(s.yer); else if (s.tur === 'serili') (s.yer === 'minder' ? minderSer : yatakSer)(); else ortu.katla(s.nokta.setY(0)); }
function ortuBirakildi(e, s) {
  isinKur(e); const yer = yattigiYer(), kediye = isin.ray.intersectsBox(kediKutusu());
  if (yer && kediye) return orteDobby(yer);
  if (isin.ray.intersectsBox(oda.kutu('minder'))) return yer === 'minder' ? orteDobby(yer) : minderSer();
  if (pencere.children.length && isin.ray.intersectsBox(yatakKutusu())) return yer === 'yatak' ? orteDobby(yer) : yatakSer();
  const p = new THREE.Vector3(); if (!isin.ray.intersectPlane(zeminDuzlemi, p) || Math.abs(p.x) > WX - 0.1 || Math.abs(p.z) > DZ - 0.1) return geriKoy(s);
  ortu.katla(p); if (kediye) emret(async () => { await gec('oturuyor'); await oynat('sniff'); });   // ayaktayken: koklar
}
function surukleBitti(e, iptal) {
  const s = surukle; if (!s || e.pointerId !== s.id) return; surukle = null; bakis.enabled = true; basti = null;
  if (s.tasindi) { if (iptal) geriKoy(s); else ortuBirakildi(e, s); return; }
  if (s.tur === 'ortulu') emret(ISLER.sev); else puanYaz(TR ? 'Örtüyü sürükleyip mindere ya da yatan Dobby\'nin üstüne bırak' : 'Drag the cloth onto the cushion or onto Dobby while he lies', 4);
}
addEventListener('pointercancel', e => surukleBitti(e, true));
addEventListener('pointerup', e => surukleBitti(e, false));
renderer.domElement.addEventListener('pointerup', e => {
  if (surukle || !basti || !mixer || Math.hypot(e.clientX - basti.x, e.clientY - basti.y) > 8 || performance.now() - basti.t > 600) return;
  isinKur(e);
  if (isin.ray.intersectsBox(kediKutusu())) return emret(ISLER.sev);
  if (isin.ray.intersectsBox(kutu(oda.direk(), 0.11, 0.60, 0.11))) return emret(ISLER.tirmik);
  // birkaç şey üst üste gelirse en öndeki seçilir
  const adaylar = [[oda.lambaKutusu(), lambaBas]];
  if (ev.children.length) adaylar.push([evKutusu, () => emret(ISLER.uyu)]);
  if (pencere.children.length) adaylar.push([penKutu(-0.50, 0.44, YUKSEK, 1.42, -0.275, 0.0), () => emret(ISLER.pencere)], [penKutu(-0.52, 0.48, 0.0, YUKSEK, -0.275, -0.17), () => emret(ISLER.isin)]);   // pencere ve yatak; altındaki kalorifer
  for (const ad of oda.adlar) adaylar.push([oda.kutu(ad), () => emret(ISLER[ad])]);
  let sec = null, yakin = Infinity; const v = new THREE.Vector3();
  for (const [b, is] of adaylar) if (isin.ray.intersectBox(b, v) && v.distanceTo(isin.ray.origin) < yakin) { yakin = v.distanceTo(isin.ray.origin); sec = is; }
  if (sec) return sec();
  if (isin.ray.intersectPlane(zeminDuzlemi, v) && Math.abs(v.x) < WX - 0.05 && Math.abs(v.z) < DZ - 0.05) { topAt(THREE.MathUtils.clamp(v.x, -0.85, 0.75), THREE.MathUtils.clamp(v.z, -0.65, 0.55)); emret(oyna); }
});
const komutlar = document.getElementById('komutlar'), komutD = document.getElementById('komut');
komutD.addEventListener('click', () => { komutlar.hidden = !komutlar.hidden; komutD.setAttribute('aria-expanded', !komutlar.hidden); });
for (const d of document.querySelectorAll('button[data-is]')) d.addEventListener('click', () => {
  if (!mixer) return;
  if (d.dataset.is === 'top') { topAt(rastgele(-0.7, 0.6), rastgele(-0.3, 0.45)); emret(oyna); } else emret(ISLER[d.dataset.is]);
});
const kiyafetSec = document.getElementById('kiyafet');
kiyafetSec.addEventListener('change', async () => { kiyafetSec.disabled = true; try { await kediYukle(kiyafetSec.value); } finally { kiyafetSec.disabled = false; } });

// ---- başla ----
let son = performance.now(), isikZamani = 0;
isikUygula();
renderer.setAnimationLoop(t => {
  const dt = Math.min(0.1, Math.max(0, (t - son) / 1000)); son = t;
  if (t - isikZamani > 20000) { isikZamani = t; dugmeYazilari(); }
  isikAdim(dt);
  egilGeri(); if (mixer) mixer.update(dt);
  islet(dt); topIsle(dt); akilliIsle(dt, t); balikIsle(dt); egil(dt, t); ortuIsle(dt);
  pencere.visible = oda.onu(camera);
  for (const d of document.querySelectorAll('button[aria-pressed]')) d.removeAttribute('aria-pressed');
  const acik = {pencerede: 'pencere', evde: 'uyu', isiniyor: 'isin'}[durus]; if (acik) document.querySelector(`button[data-is="${acik}"]`).setAttribute('aria-pressed', 'true');
  bakis.update(); renderer.render(scene, camera);
});
const cubuk = document.querySelector('#cubuk i');
try {
  await kediYukle(kiyafetSec.value, o => cubuk.style.width = Math.round(o * 100) + '%');
  document.getElementById('yukleniyor').remove();
  yasam();
  for (const [ad, grup] of [['ev', ev], ['pencere', pencere]]) yukle.load(MODELLER + ad + '.glb', g => { grup.add(golgeli(g.scene)); if (ad === 'pencere') oda.pencereHazir(); else { grup.updateMatrixWorld(true); evKutusu = new THREE.Box3().setFromObject(grup); } });
} catch (e) {
  console.error(e); document.querySelector('#yukleniyor span').textContent = TR ? 'Model yüklenemedi. Sayfayı yenileyip tekrar dener misin?' : EN.yuklenemedi;
}
window.dobby = {emret, ISLER, oyna, topAt, kusIzle, lambaBas, camera, bakis, ekranda, oda, ortu, ev, kapi, kedi, yatakOrta, akilli, mindere, top: top_, yogur: async () => { await gec('oturuyor'); await oynat('knead'); }, durum: () => ({durus, klip: sonKlip && sonKlip.ad, x: kedi.position.x, y: kedi.position.y, z: kedi.position.z, vurus})};   // denemeler için
