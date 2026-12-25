// Oda: parke, dört duvar, kapalı kapı, tavandan sarkan lamba, pencerenin gece manzarası ve eşyaların yeri. Pencere,
// altındaki kalorifer ve ona asılı yatak models/pencere.glb'den gelir. Buradakiler şekillerle çizilir, fotoğraf kullanılmaz.
// Duvarlar tek yüzlü: kamera dışarıdayken aradaki duvar çizilmez, oda bebek evi gibi her yandan görünür.
import * as THREE from 'three';
import {rast, std, tuval} from './arac.js';
import {kumKosesi, mamaKabi, suKabi, kucukHali, kediAgaci, AGAC_KATLARI, DIREK, minderYap, iplikBalik, akilliTopYap, havaTemizleyici, TOP_R} from './esyalar.js';

// models/pencere.glb'nin ölçüleri (m): yatağın yerden yüksekliği, kaloriferin üstü ve ön yüzünün duvara uzaklığı
export const YUKSEK = 0.18, UST = YUKSEK + 0.176, ON = 0.095, YATAK_UST = YUKSEK + 0.028;
// web penceresi büyük ve yukarıda (cizim/pencere.h, WEB_ODA): pencere koordinatındaki nokta nereye gider
const PEN_OLCU = 1.65, PEN_YUK = 0.12;   // PEN_ORTA'nın üstü ayrıca uzuyor: cam 0,47 m'den 1,37 m'ye
const buyuk = (x, y) => [(x + 0.04) * PEN_OLCU - 0.04, (y - 0.468) * PEN_OLCU + 0.468 + PEN_YUK];

function parke() {   // 2 x 2 m'lik bir parça: 9 cm'lik tahtalar, her biri biraz farklı
  const t = tuval(1024, 1024, (g, W) => {
    const en = W * 0.09 / 2;
    for (let s = 0; s * en < W; s++) for (let y = -rast() * 400; y < W; ) {
      const boy = 260 + rast() * 320, l = 52 + rast() * 9;
      g.fillStyle = `hsl(${28 + rast() * 6} ${38 + rast() * 8}% ${l}%)`; g.fillRect(s * en, y, en, boy);
      g.strokeStyle = `hsla(25 40% ${l - 14}% / .35)`; g.lineWidth = 1;
      for (let k = 0; k < 5; k++) { const x = s * en + 3 + rast() * (en - 6); g.beginPath(); g.moveTo(x, y); g.bezierCurveTo(x + rast() * 8 - 4, y + boy / 3, x + rast() * 8 - 4, y + boy * 2 / 3, x + rast() * 6 - 3, y + boy); g.stroke(); }
      g.fillStyle = 'rgba(60,35,20,.35)'; g.fillRect(s * en, y, en, 2); g.fillRect(s * en, y, 1.5, boy); y += boy;
    }
  });
  t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(3, 2); return t;
}
function duvarDokusu() { const t = tuval(512, 512, (g, W) => { g.fillStyle = '#ece3d8'; g.fillRect(0, 0, W, W); for (let i = 0; i < 9000; i++) { g.fillStyle = rast() < 0.5 ? 'rgba(255,255,255,.05)' : 'rgba(120,100,80,.035)'; g.fillRect(rast() * W, rast() * W, 2, 2); } }); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(4, 2); return t; }
function geceManzarasi() {   // pencerenin dışı akşam: demirlerin arkasına, manzaranın önüne konur
  const t = tuval(512, 614, (g, W, H) => {
    const gok = g.createLinearGradient(0, 0, 0, H); gok.addColorStop(0, '#0f1630'); gok.addColorStop(1, '#2b3158'); g.fillStyle = gok; g.fillRect(0, 0, W, H);
    for (let i = 0; i < 70; i++) { g.fillStyle = `rgba(255,255,240,${0.3 + rast() * 0.6})`; g.fillRect(rast() * W, rast() * H * 0.55, 2, 2); }
    g.fillStyle = '#f3edd2'; g.beginPath(); g.arc(W * 0.78, H * 0.2, 24, 0, 7); g.fill(); g.fillStyle = '#141b37'; g.beginPath(); g.arc(W * 0.755, H * 0.187, 22, 0, 7); g.fill();
    // gündüzkü dağların (cizim/pencere.h) gece gölgesi
    const sirt = (x, z) => z.reduce((h, [m, en, b]) => { const t = 1 - Math.abs(x - m) / en; return t > 0 ? Math.max(h, b * t * (2 - t) * 0.55 + b * t * 0.45) : h; }, 0);
    for (const [renk, yuk] of [['#1d2a48', x => 1.05 + sirt(x, [[-0.30, 0.42, 0.40], [0.24, 0.36, 0.28], [0.55, 0.25, 0.18]])], ['#142036', x => 0.82 + sirt(x, [[0.03, 0.46, 0.34], [-0.58, 0.34, 0.22], [0.52, 0.36, 0.24]])], ['#0c1424', x => 0.72 + 0.055 * Math.sin(x * 6.3 + 1.2)]]) {
      g.fillStyle = renk; g.beginPath(); g.moveTo(0, H); for (let px = 0; px <= W; px += 4) g.lineTo(px, H - (yuk(-0.62 + px / W * 1.16) - 0.55 + 0.004 * Math.sin(px * 0.21)) / 1.40 * H); g.lineTo(W, H); g.fill();
    }
    // önünde evler: ışıklı pencereleriyle
    for (let x = 0; x < W; ) { const w = 44 + rast() * 60, h = H * (0.16 + rast() * 0.20); g.fillStyle = '#10142a'; g.fillRect(x, H - h, w - 4, h); for (let y = H - h + 10; y < H - 8; y += 18) for (let px = x + 7; px < x + w - 14; px += 15) if (rast() < 0.35) { g.fillStyle = '#ffd47a'; g.fillRect(px, y, 6, 8); } x += w; }
  });
  return new THREE.Mesh(new THREE.PlaneGeometry(0.766, 0.92), new THREE.MeshBasicMaterial({map: t, toneMapped: false}));
}

// ---- serçe: pencerenin dışında demire konar. Yeri ve zamanı çizimdekiyle aynı (cizim/poses.h: serce), Dobby'nin wkus hareketi de ---
function serceYap() {
  const g = new THREE.Group(), ic = new THREE.Group(); g.add(ic); const boya = r => new THREE.MeshStandardMaterial({color: r, roughness: 0.8});
  const top = (rx, ry, rz, r, x, y, z) => { const m = new THREE.Mesh(new THREE.SphereGeometry(1, 16, 12), boya(r)); m.scale.set(rx, ry, rz); m.position.set(x, y, z); ic.add(m); return m; };
  top(0.086, 0.062, 0.056, 0x86603f, 0, 0, 0).rotation.z = 0.40; top(0.070, 0.045, 0.050, 0xd3c4ad, 0.012, -0.018, 0.010).rotation.z = 0.40;   // gövde, açık renk karın
  const bas = new THREE.Group(); ic.add(bas); const bb = (r, x, y, z, s) => { const m = new THREE.Mesh(new THREE.SphereGeometry(s, 16, 12), boya(r)); m.position.set(x, y, z); bas.add(m); };
  bb(0x5a3a28, 0, 0, 0, 0.043); bb(0xd9cfbf, 0.010, -0.012, 0.012, 0.034); bb(0x0e0908, 0.022, 0.010, 0.036, 0.0095);
  const gaga = new THREE.Mesh(new THREE.ConeGeometry(0.014, 0.040, 10), boya(0x3b302a)); gaga.rotation.z = -Math.PI / 2 - 0.18; gaga.position.set(0.055, -0.006, 0); bas.add(gaga);
  const kuyruk = new THREE.Mesh(new THREE.BoxGeometry(0.095, 0.022, 0.028), boya(0x4e3626)); kuyruk.position.set(-0.11, 0.014, 0); kuyruk.rotation.z = -0.30; ic.add(kuyruk);
  const kanatlar = [-1, 1].map(s => { const kok = new THREE.Group(); kok.position.set(-0.005, 0.014, s * 0.040); const k = new THREE.Mesh(new THREE.SphereGeometry(1, 14, 10), boya(0x5b3c26)); kok.add(k); ic.add(kok); return {kok, k, s}; });
  const ayaklar = [-1, 1].map(s => { const m = new THREE.Mesh(new THREE.CylinderGeometry(0.006, 0.006, 0.055, 6), boya(0x8a6a55)); m.position.set(0.012, -0.066, s * 0.021); ic.add(m); return m; });
  g.traverse(m => { if (m.isMesh) m.castShadow = true; });
  const t3 = (a, b, s) => [a[0] + (b[0] - a[0]) * s, a[1] + (b[1] - a[1]) * s], yumusak = (u, a, b) => THREE.MathUtils.smoothstep(u, a, b), cani = (u, a, b, c, d) => yumusak(u, a, b) * (1 - yumusak(u, c, d));
  const demir = [-0.485, 0.870], yan = [-0.400, 0.870], dis = [-0.700, 1.280];
  g.userData.koy = u => {   // u: 0..1, wkus hareketinin neresi. Döndürdüğü: kuşun yeri (çizim birimi)
    let yer, egik = 0, ucuyor = false, sol = false, kanat = 0;
    if (u < 0.17) { const s = yumusak(u, 0, 0.17); yer = t3(dis, demir, s); yer[1] += 0.06 * Math.sin(Math.PI * s); ucuyor = s < 0.92; kanat = 1.1 * Math.sin(2 * Math.PI * 9 * u / 0.17 * 0.5); }
    else if (u < 0.34) { yer = [demir[0], demir[1] - 0.010 * cani(u, 0.17, 0.19, 0.20, 0.23)]; egik = cani(u, 0.26, 0.28, 0.30, 0.32); }
    else if (u < 0.42) { const s = yumusak(u, 0.34, 0.42); yer = t3(demir, yan, s); yer[1] += 0.075 * Math.sin(Math.PI * s); }
    else if (u < 0.66) { yer = yan.slice(); egik = cani(u, 0.46, 0.49, 0.50, 0.53) + cani(u, 0.55, 0.58, 0.59, 0.62); }
    else if (u < 0.78) { yer = [yan[0], yan[1] + 0.012 * cani(u, 0.68, 0.70, 0.72, 0.74)]; }
    else { const s = yumusak(u, 0.78, 1); sol = true; yer = t3(yan, dis, s); yer[1] += 0.05 * Math.sin(Math.PI * s); ucuyor = true; kanat = 1.1 * Math.sin(2 * Math.PI * 9 * (u - 0.78) / 0.22 * 0.5); }
    ic.rotation.y = sol ? Math.PI : 0; bas.position.set(0.062 + 0.022 * egik, 0.058 - 0.072 * egik, 0);
    for (const {kok, k, s} of kanatlar) {
      if (ucuyor) { k.scale.set(0.030, 0.008, 0.062); k.position.set(-0.015, 0, s * 0.055); kok.rotation.x = -s * kanat; }
      else { k.scale.set(0.062, 0.030, 0.016); k.position.set(-0.040, -0.008, s * 0.006); kok.rotation.x = 0; }
    }
    for (const a of ayaklar) a.visible = !ucuyor;
    g.visible = Math.abs(yer[0] + 0.040) < 0.55 && Math.abs(yer[1] - 0.895) < 0.33;   // yalnız camın içinde görünür
    return yer;
  };
  g.scale.setScalar(0.4); return g;
}

// tavandan sarkan lamba: kordon, kumaş abajur ve ampul
function lambaYap() {   // tavana sıfır dikdörtgen lamba: opal gövde, ortasında pirinç tutturma plakası
  const g = new THREE.Group();
  const cam = new THREE.MeshStandardMaterial({color: 0xf4efe4, roughness: 0.3, emissive: 0xffd39a, emissiveIntensity: 0});
  const govde = new THREE.Mesh(new THREE.BoxGeometry(0.56, 0.042, 0.32), cam); g.add(govde);
  const plaka = new THREE.Mesh(new THREE.BoxGeometry(0.30, 0.012, 0.16), std(0xbd9a5e, {metalness: 0.65, roughness: 0.4})); plaka.position.y = 0.027; g.add(plaka);
  const kenar = new THREE.LineSegments(new THREE.EdgesGeometry(govde.geometry), new THREE.LineBasicMaterial({color: 0x8d7a58})); g.add(kenar);
  g.userData.yak = (l, gece) => { cam.emissiveIntensity = l * (0.45 + 0.75 * gece); };
  return g;
}

function kapiYap() {   // kapalı ahşap kapı: pervaz, iki kabartma, kol
  const ahsap = tuval(256, 512, (x, W, H) => {   // parkeyle aynı renk ailesi, dikey tahtalar
    for (let s = 0; s < 6; s++) { const l = 53 + rast() * 8, px = s * W / 6; x.fillStyle = `hsl(${28 + rast() * 6} ${38 + rast() * 8}% ${l}%)`; x.fillRect(px, 0, W / 6 + 1, H); x.strokeStyle = `hsla(25 40% ${l - 14}% / .35)`; x.lineWidth = 1; for (let k = 0; k < 6; k++) { const q = px + 3 + rast() * (W / 6 - 6); x.beginPath(); x.moveTo(q, 0); x.bezierCurveTo(q + rast() * 8 - 4, H / 3, q + rast() * 8 - 4, H * 2 / 3, q + rast() * 6 - 3, H); x.stroke(); } x.fillStyle = 'rgba(60,35,20,.25)'; x.fillRect(px, 0, 1.5, H); }
  });
  const g = new THREE.Group(), kanat = std(0xffffff, {map: ahsap, roughness: 0.55}), pervaz = std(0xf5f1ea, {roughness: 0.5}), metal = std(0xcfae6a, {metalness: 0.75, roughness: 0.32});
  const kutu = (gx, gy, gz, x, y, z, mat) => { const m = new THREE.Mesh(new THREE.BoxGeometry(gx, gy, gz), mat); m.position.set(x, y, z); m.receiveShadow = true; g.add(m); return m; };
  kutu(0.62, 1.36, 0.022, 0, 0.68, 0.006, kanat);
  for (const [y, boy] of [[1.02, 0.52], [0.36, 0.52]]) { kutu(0.44, boy, 0.010, 0, y, 0.020, kanat); kutu(0.38, boy - 0.06, 0.010, 0, y, 0.026, kanat); }
  kutu(0.055, 1.40, 0.034, -0.337, 0.70, 0.010, pervaz); kutu(0.055, 1.40, 0.034, 0.337, 0.70, 0.010, pervaz); kutu(0.73, 0.055, 0.034, 0, 1.40, 0.010, pervaz);
  const gul = new THREE.Mesh(new THREE.CylinderGeometry(0.026, 0.026, 0.012, 24), metal); gul.rotation.x = Math.PI / 2; gul.position.set(0.235, 0.68, 0.036);
  const kol = new THREE.Mesh(new THREE.CapsuleGeometry(0.011, 0.075, 4, 12), metal); kol.rotation.z = Math.PI / 2; kol.position.set(0.198, 0.68, 0.058);
  const delik = new THREE.Mesh(new THREE.CircleGeometry(0.007, 16), std(0x2a2118)); delik.position.set(0.235, 0.60, 0.033); g.add(gul, kol, delik);
  return g;
}

// ön duvar boydan boya sürgülü cam kapı: pencerenin ahşabından çerçeve, dışında hep kapalı panjur. Panjurun iç yüzü
// oda içinden görünür; kamera ön duvarın gerisindeyken yalnız silik bir iz, oda camın ardından izlenir
function surguluKapi(en, boy) {
  const panjur = tuval(64, 256, (x, W, H) => { x.fillStyle = '#c9c6bd'; x.fillRect(0, 0, W, H); for (let y = 0; y < H; y += 16) { x.fillStyle = 'rgba(70,64,52,.55)'; x.fillRect(0, y, W, 2); x.fillStyle = 'rgba(255,255,255,.55)'; x.fillRect(0, y + 3, W, 3); x.fillStyle = 'rgba(90,84,70,.16)'; x.fillRect(0, y + 9, W, 7); } });
  panjur.wrapS = panjur.wrapT = THREE.RepeatWrapping; panjur.repeat.set(1, boy / 0.62);
  const g = new THREE.Group(), ahsap = std(0x452616, {roughness: 0.45, metalness: 0.05}), metal = std(0xbd9a5e, {metalness: 0.7, roughness: 0.35});
  const kutu = (gx, gy, gz, x, y, z, mat) => { const m = new THREE.Mesh(new THREE.BoxGeometry(gx, gy, gz), mat); m.position.set(x, y, z); m.receiveShadow = true; g.add(m); return m; };
  const ic = new THREE.Mesh(new THREE.PlaneGeometry(en, boy), std(0xffffff, {map: panjur, roughness: 0.8})); ic.rotation.y = Math.PI; ic.position.set(0, boy / 2, 0.012); ic.receiveShadow = true;   // içeri bakar
  const dis = new THREE.Mesh(new THREE.PlaneGeometry(en, boy), new THREE.MeshBasicMaterial({map: panjur, transparent: true, opacity: 0.055, depthWrite: false})); dis.position.set(0, boy / 2, 0.013); dis.renderOrder = 2;
  const cam = new THREE.Mesh(new THREE.PlaneGeometry(en, boy), new THREE.MeshStandardMaterial({color: 0xbcd4e0, roughness: 0.08, metalness: 0.3, transparent: true, opacity: 0.09, depthWrite: false, side: THREE.DoubleSide})); cam.position.set(0, boy / 2, 0); cam.renderOrder = 3;
  g.add(ic, dis, cam);
  const kanat = en / 4;   // dört sürgü kanadı: ortadaki ikisi öne, kulplar ortada
  for (let i = 0; i < 4; i++) {
    const x = -en / 2 + kanat * (i + 0.5), z = i === 1 || i === 2 ? -0.018 : -0.006;
    for (const s of [-1, 1]) kutu(0.020, boy, 0.014, x + s * (kanat / 2 - 0.010), boy / 2, z, ahsap);
    for (const y of [0.022, boy - 0.012]) kutu(kanat, y < 0.1 ? 0.044 : 0.024, 0.014, x, y, z, ahsap);
  }
  for (const s of [-1, 1]) kutu(0.012, 0.15, 0.012, s * 0.040, 0.66, -0.032, metal);
  for (const s of [-1, 1]) kutu(0.030, boy + 0.03, 0.040, s * (en / 2 + 0.012), (boy + 0.03) / 2, -0.006, ahsap);   // kasa
  kutu(en + 0.054, 0.032, 0.040, 0, boy + 0.014, -0.006, ahsap); kutu(en + 0.054, 0.012, 0.050, 0, 0.005, -0.010, ahsap);
  return g;
}

export const WX = 1.60, DZ = 1.20, TAVAN = 1.56, SURGU = 2 * WX - 0.06;   // odanın yarı eni, yarı derinliği ve yüksekliği (m): enine dikdörtgen
export function odayiKur(scene) {
  const oda = new THREE.Group(); scene.add(oda);
  const dosemelik = parke(); dosemelik.repeat.set(WX, DZ);
  const yer = new THREE.Mesh(new THREE.PlaneGeometry(2 * WX, 2 * DZ), std(0xffffff, {map: dosemelik, roughness: 0.55})); yer.rotation.x = -Math.PI / 2; yer.position.y = -0.003; yer.receiveShadow = true; oda.add(yer);
  const doku = duvarDokusu(); doku.repeat.set(2, 1.5);
  const boya = std(0xffffff, {map: doku, roughness: 0.95}), supurgelik = std(0xf7f3ec, {roughness: 0.5});
  for (const [x, z, don, en] of [[0, -DZ, 0, 2 * WX], [0, DZ, Math.PI, 2 * WX], [-WX, 0, Math.PI / 2, 2 * DZ], [WX, 0, -Math.PI / 2, 2 * DZ]]) {   // arka, ön, sol, sağ
    const m = new THREE.Mesh(new THREE.PlaneGeometry(en, TAVAN), boya); m.position.y = TAVAN / 2; m.receiveShadow = true;
    const s = new THREE.Mesh(new THREE.BoxGeometry(en, 0.07, 0.014), supurgelik); s.position.set(0, 0.035, 0.007); s.receiveShadow = true;
    const g = new THREE.Group(); g.add(m); if (z <= 0) g.add(s); g.position.set(x, 0, z); g.rotation.y = don; oda.add(g);   // ön duvarda kapı yere iner: süpürgelik yok
  }

  const kapi = kapiYap(); kapi.position.set(0.68, 0, -DZ + 0.001); oda.add(kapi);
  const surgu = surguluKapi(SURGU, 1.40); surgu.position.set(0, 0, DZ - 0.022); oda.add(surgu);
  const isik = new THREE.PointLight(0xffc07a, 0, 3.6, 1.5), lamba = lambaYap(), gece = geceManzarasi(), serce = serceYap(); gece.visible = serce.visible = false; oda.add(isik, lamba);
  const cerceve = new THREE.Group(); cerceve.add(gece, serce); oda.add(cerceve);   // pencerenin önü +z sayılan yerel yeri
  gece.position.set(-0.016, 0.918, -0.2555); serce.scale.setScalar(PEN_OLCU);
  gece.material.transparent = true;
  lamba.position.set(0, TAVAN - 0.035, -0.35); isik.position.set(0, TAVAN - 0.20, -0.30);
  // lambanın gölge düşüren ışığı aşağı bakar; pencereden de soluk mavi ay ışığı girer
  const spot = new THREE.SpotLight(0xffc27c, 0, 6, 1.40, 0.45, 1.0); spot.position.set(0, TAVAN - 0.09, -0.35); spot.target.position.set(-0.05, 0, 0.12);
  spot.castShadow = true; spot.shadow.mapSize.set(1024, 1024); spot.shadow.bias = -0.0006; spot.shadow.radius = 4; spot.shadow.camera.near = 0.2; spot.shadow.camera.far = 4;
  const ay = new THREE.PointLight(0x8fa9ff, 0, 2.6, 1.4); ay.position.set(-WX + 0.35, 1.05, -0.45); oda.add(spot, spot.target, ay);

  // eşyalar: arka duvarda ağaç, kaplar ve kapı; ön duvarda sürgülü cam kapı, dibinde kum kabı (girişi cama bakar); solda pencere ve ev (oda.js'te)
  const esya = {agac: kediAgaci(), hava: havaTemizleyici(), minder: minderYap(), kum: kumKosesi(), mama: mamaKabi(), su: suKabi(), balik: iplikBalik(), akilli: akilliTopYap()};
  const yerlesim = {agac: [-0.80, 0, -0.93, 0], hava: [-1.40, 0, -1.04, 0], minder: [1.28, 0, -0.52, 0.10], kum: [1.29, 0, 0.89, -Math.PI / 2], mama: [-0.18, 0, -1.03, 0], su: [0.10, 0, -1.03, 0], balik: [0.24, 0, 0.10, 0.7], akilli: [-0.28, TOP_R, 0.18, 0]};
  for (const [ad, [x, y, z, don]] of Object.entries(yerlesim)) { esya[ad].position.set(x, y, z); esya[ad].rotation.y = don; oda.add(esya[ad]); }
  const hali = kucukHali(); hali.position.set(0, 0, 0.02); hali.rotation.y = 0.05; oda.add(hali);
  oda.updateMatrixWorld(true);

  // dokununca seçilsin diye her eşyanın kutusu: genişlik, yükseklik, derinlik
  const OLCU = {agac: [0.52, 1.12, 0.46], hava: [0.23, 0.38, 0.23], minder: [0.50, 0.10, 0.38], kum: [0.62, 0.53, 0.58], mama: [0.22, 0.19, 0.14], su: [0.22, 0.19, 0.14], balik: [0.22, 0.08, 0.20], akilli: [0.11, 0.10, 0.11]};
  const kutu = ad => { const p = esya[ad].position, [gx, gy, gz] = OLCU[ad], taban = ad === 'akilli' ? p.y - gy / 2 : p.y; return new THREE.Box3(new THREE.Vector3(p.x - gx / 2, taban, p.z - gz / 2), new THREE.Vector3(p.x + gx / 2, taban + gy, p.z + gz / 2)); };

  let geceMiktari = 0, lambaMiktari = 0, pencereVar = false;   // gece: 0 gündüz .. 1 gece; lamba: 0 sönük .. 1 yanık
  function aksam(g, l = lambaMiktari) { geceMiktari = g; lambaMiktari = l; spot.intensity = l * (0.3 + 3.9 * g); isik.intensity = l * (0.10 + 0.55 * g); ay.intensity = g * (0.60 - 0.30 * l); lamba.userData.yak(l, g); gece.material.opacity = g; gece.visible = pencereVar && g > 0.02; }
  return {
    esya,
    pencereYeri(p) { cerceve.position.copy(p.position); cerceve.rotation.y = p.rotation.y - Math.PI / 2; },
    // serçe: u 0..1; null ise gider
    serce(u) { if (u === null) { serce.visible = false; return; } const [x, y] = buyuk(...serce.userData.koy(u)); serce.position.set(x * 0.4, (y + 0.45) * 0.4, -0.645 * 0.4); },
    gunduz: () => geceMiktari < 0.5,
    pencereHazir() { pencereVar = true; aksam(geceMiktari); },
    aksam,
    yer: ad => esya[ad].position.clone(),
    yonu: ad => new THREE.Vector3(0, 0, 1).applyAxisAngle(new THREE.Vector3(0, 1, 0), esya[ad].rotation.y),
    agacKatlari: () => AGAC_KATLARI.map(p => esya.agac.localToWorld(p.clone())),
    direk: () => esya.agac.localToWorld(DIREK.clone()),   // tırmalama direği
    kutu, adlar: Object.keys(yerlesim),
    lambaKutusu: () => new THREE.Box3().setFromCenterAndSize(lamba.position, new THREE.Vector3(0.58, 0.09, 0.34)),
    // kamera bir duvarın arkasına geçince o duvardaki kapı ya da pencere araya girmesin; döndürdüğü: pencere görünsün mü
    onu(kamera) { kapi.visible = kamera.position.z > -DZ + 0.05; cerceve.visible = kamera.position.x > -WX + 0.05; return cerceve.visible; },
  };
}
