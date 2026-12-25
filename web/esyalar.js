// Onun eşyaları: kedi ağacı, minder, kum kabı ve paspası, mama ve su kabı, halı, oyuncaklar.
// Hepsi şekillerle çizilir; fotoğraf kullanılmaz.
import * as THREE from 'three';
import {rast, std, tuval} from './arac.js';

// ---- onun eşyaları: kapağı açık kum kabı (silika kumlu) ve altındaki paspas, el yapımı uzunca mama ve su kabı, ufak halı ----
export function yuvarlak(en, boy, r) {   // köşeleri yuvarlak dikdörtgen
  const s = new THREE.Shape(), x = en / 2, y = boy / 2;
  s.moveTo(-x + r, -y); s.lineTo(x - r, -y); s.quadraticCurveTo(x, -y, x, -y + r); s.lineTo(x, y - r); s.quadraticCurveTo(x, y, x - r, y);
  s.lineTo(-x + r, y); s.quadraticCurveTo(-x, y, -x, y - r); s.lineTo(-x, -y + r); s.quadraticCurveTo(-x, -y, -x + r, -y); return s;
}
export function tabaka(sekil, kalin, mat) {   // yerde duran, kalinliği yukarı doğru
  const g = new THREE.ExtrudeGeometry(sekil, {depth: kalin, bevelEnabled: true, bevelThickness: 0.004, bevelSize: 0.004, bevelSegments: 2, curveSegments: 10}); g.rotateX(-Math.PI / 2);
  const m = new THREE.Mesh(g, mat); m.castShadow = m.receiveShadow = true; return m;
}
export function duvarcik(en, boy, r, kalin, yuk, mat) { const s = yuvarlak(en, boy, r); s.holes.push(yuvarlak(en - 2 * kalin, boy - 2 * kalin, r - kalin / 2)); return tabaka(s, yuk, mat); }
function serpinti(n, yer, boyut, renkler, puruz) {   // taneler: kum, mama
  const m = new THREE.InstancedMesh(new THREE.IcosahedronGeometry(1, 0), std(0xffffff, {roughness: puruz}), n), k = new THREE.Object3D(), c = new THREE.Color();
  for (let i = 0; i < n; i++) { k.position.set(...yer()); k.rotation.set(rast() * 3, rast() * 3, rast() * 3); k.scale.setScalar(boyut * (0.7 + rast() * 0.6)); k.updateMatrix(); m.setMatrixAt(i, k.matrix); m.setColorAt(i, c.setHex(renkler[Math.floor(rast() * renkler.length)])); }
  m.receiveShadow = true; return m;
}
const SILIKA = [0xffffff, 0xf3f6f7, 0xe2e9ec, 0xeef2f4, 0xf8fafa, 0xa9cbe6];
// önü (ortadaki ±a) açık U biçimi duvar; tabaka() yukarı doğru uzatır, şeklin −y yönü öne (+z) gelir
function uSekil(en, boy, r, k, a) {
  const s = new THREE.Shape(), x = en / 2, y = boy / 2;
  s.moveTo(a, -y); s.lineTo(x - r, -y); s.quadraticCurveTo(x, -y, x, -y + r); s.lineTo(x, y - r); s.quadraticCurveTo(x, y, x - r, y); s.lineTo(-x + r, y); s.quadraticCurveTo(-x, y, -x, y - r); s.lineTo(-x, -y + r); s.quadraticCurveTo(-x, -y, -x + r, -y); s.lineTo(-a, -y);
  s.lineTo(-a, -y + k); s.lineTo(-x + r, -y + k); s.quadraticCurveTo(-x + k, -y + k, -x + k, -y + r); s.lineTo(-x + k, y - r); s.quadraticCurveTo(-x + k, y - k, -x + r, y - k); s.lineTo(x - r, y - k); s.quadraticCurveTo(x - k, y - k, x - k, y - r); s.lineTo(x - k, -y + r); s.quadraticCurveTo(x - k, -y + k, x - r, -y + k); s.lineTo(a, -y + k); s.closePath();
  return s;
}
// kapalı kum kabı (tuvalet): giriş kapağı çıkarılmış, önü açık; içinde silika kum, altında kumu toplayan paspas
export function kumKosesi() {
  const g = new THREE.Group(), EN = 0.50, BOY = 0.52, A = 0.125, plastik = std(0xe9e3d9, {roughness: 0.45}), ust = std(0x97adb3, {roughness: 0.45}), ic = std(0x6d7a80, {roughness: 0.85});
  const petek = tuval(512, 512, (x, W) => { x.fillStyle = '#8c8f93'; x.fillRect(0, 0, W, W); const r = 18; for (let s = 0; s * r * 1.5 < W + r; s++) for (let q = 0; q * r * 1.732 < W + r; q++) { const px = s * r * 1.5, py = q * r * 1.732 + (s % 2) * r * 0.866; x.beginPath(); for (let i = 0; i < 6; i++) { const a = i * Math.PI / 3; x[i ? 'lineTo' : 'moveTo'](px + Math.cos(a) * r * 0.74, py + Math.sin(a) * r * 0.74); } x.closePath(); x.fillStyle = '#5c5f64'; x.fill(); } });
  petek.wrapS = petek.wrapT = THREE.RepeatWrapping; petek.repeat.set(1 / 0.56, 1 / 0.80); petek.offset.set(0.5, 0.5);
  const paspas = tabaka(yuvarlak(0.56, 0.80, 0.07), 0.005, [std(0xffffff, {map: petek, roughness: 0.95}), std(0x76797d)]); paspas.position.set(-0.035, 0, 0.135); g.add(paspas);   // köşeye sığar
  g.add(serpinti(110, () => [(rast() - 0.5) * 0.30, 0.012, BOY / 2 + 0.02 + rast() * rast() * 0.17], 0.004, SILIKA, 0.3));   // paspasın topladığı kumlar
  const taban = tabaka(yuvarlak(EN - 0.02, BOY - 0.02, 0.07), 0.008, plastik); taban.position.y = 0.006; g.add(taban);
  const alt = tabaka(uSekil(EN, BOY, 0.08, 0.016, A), 0.115, plastik); alt.position.y = 0.006; g.add(alt);
  const kapak = tabaka(uSekil(EN, BOY, 0.08, 0.016, A), 0.245, ust); kapak.position.y = 0.121; g.add(kapak);
  const astar = tabaka(uSekil(EN - 0.034, BOY - 0.034, 0.064, 0.004, A), 0.345, ic); astar.position.y = 0.012; g.add(astar);
  const kemer = new THREE.Shape(); kemer.moveTo(-A, 0); kemer.lineTo(-A, 0.166); kemer.lineTo(A, 0.166); kemer.lineTo(A, 0); kemer.absarc(0, 0, A, 0, Math.PI, false);   // girişin üstü: kemer
  const alin = new THREE.Mesh(new THREE.ExtrudeGeometry(kemer, {depth: 0.018, bevelEnabled: false, curveSegments: 24}), ust); alin.position.set(0, 0.20, BOY / 2 - 0.018); alin.castShadow = alin.receiveShadow = true; g.add(alin);
  const esik = new THREE.Mesh(new THREE.BoxGeometry(2 * A, 0.045, 0.018), plastik); esik.position.set(0, 0.026, BOY / 2 - 0.009); g.add(esik);
  const cerceve = new THREE.Mesh(new THREE.TorusGeometry(A, 0.010, 10, 40, Math.PI), ust); cerceve.position.set(0, 0.20, BOY / 2 + 0.002); g.add(cerceve);
  for (const x of [-A, A]) { const yan = new THREE.Mesh(new THREE.CylinderGeometry(0.010, 0.010, 0.155, 12), ust); yan.position.set(x, 0.123, BOY / 2 + 0.002); g.add(yan); }
  const tepe = tabaka(yuvarlak(EN + 0.006, BOY + 0.006, 0.085), 0.030, ust); tepe.position.y = 0.366; g.add(tepe);
  const kubbe = tabaka(yuvarlak(EN - 0.12, BOY - 0.12, 0.07), 0.016, ust); kubbe.position.y = 0.398; g.add(kubbe);
  const sap = new THREE.Mesh(new THREE.TorusGeometry(0.052, 0.010, 10, 24, Math.PI), std(0x66797f)); sap.position.set(0, 0.416, 0); g.add(sap);
  const kum = new THREE.Mesh(new THREE.ShapeGeometry(yuvarlak(EN - 0.04, BOY - 0.04, 0.06)), std(0xe9edee, {roughness: 0.7})); kum.rotation.x = -Math.PI / 2; kum.position.y = 0.040; kum.receiveShadow = true; g.add(kum);
  g.add(serpinti(1100, () => [(rast() - 0.5) * (EN - 0.07), 0.041 + rast() * 0.006, (rast() - 0.5) * (BOY - 0.07)], 0.0050, SILIKA, 0.2));
  return g;
}

// el yapımı seramik kap: hafif uzun, sırlı krem, elle boyanmış yaprak ve noktalar; mamada kiremit, suda mavi desen
function kap(desen, koyu) {
  const doku = tuval(1024, 256, (x, W, H) => {
    x.fillStyle = '#f1e8d6'; x.fillRect(0, 0, W, H); for (let i = 0; i < 1400; i++) { x.fillStyle = rast() < 0.5 ? 'rgba(120,90,60,.18)' : 'rgba(255,255,255,.35)'; x.fillRect(rast() * W, rast() * H, 2, 2); }
    x.strokeStyle = koyu; x.lineWidth = 7; x.beginPath(); for (let i = 0; i <= W; i += 8) x[i ? 'lineTo' : 'moveTo'](i, H * 0.47 + Math.sin(i / 23) * 3); x.stroke();   // ağız kenarında ince çizgi
    for (let i = 0; i < 16; i++) { const px = (i + 0.5) * W / 16 + (rast() - 0.5) * 10, py = H * 0.70 + (rast() - 0.5) * 10;
      x.fillStyle = desen; for (const s of [-1, 1]) { x.save(); x.translate(px + s * 11, py - 4); x.rotate(s * 0.7); x.beginPath(); x.ellipse(0, 0, 7, 17, 0, 0, 7); x.fill(); x.restore(); }
      x.fillStyle = koyu; x.beginPath(); x.arc(px, py + 16, 5, 0, 7); x.fill(); x.beginPath(); x.arc(px + W / 32, py - 6, 4, 0, 7); x.fill(); }
  });
  const nokta = [[0, 0.004], [0.036, 0.004], [0.050, 0.012], [0.057, 0.030], [0.058, 0.044], [0.055, 0.049], [0.051, 0.047], [0.048, 0.030], [0.040, 0.017], [0, 0.014]].map(([r, y]) => new THREE.Vector2(r, y));
  const geo = new THREE.LatheGeometry(nokta, 56), P = geo.attributes.position;
  for (let i = 0; i < P.count; i++) { const x = P.getX(i), z = P.getZ(i), a = Math.atan2(z, x), k = 1 + 0.022 * Math.sin(3 * a + 1) + 0.012 * Math.sin(7 * a); P.setXYZ(i, x * 1.42 * k, P.getY(i) * (1 + 0.04 * Math.sin(5 * a)), z * k); }   // elle yapılmış: biraz eğri büğrü, uzunca
  geo.computeVertexNormals();
  const g = new THREE.Group(), m = new THREE.Mesh(geo, std(0xffffff, {map: doku, roughness: 0.22, metalness: 0.04, side: THREE.DoubleSide})); m.castShadow = m.receiveShadow = true; g.add(m); return g;
}
// altında boyun gibi uzanan ayak: kap yükseltilmiş
function ayakli(kase, renk) {
  const g = new THREE.Group(), sir = std(0xf1e8d6, {roughness: 0.22, metalness: 0.04});
  const profil = [[0, 0], [0.060, 0], [0.061, 0.009], [0.036, 0.020], [0.022, 0.046], [0.021, 0.084], [0.025, 0.104], [0.038, 0.116], [0.042, 0.124], [0, 0.124]].map(([r, y]) => new THREE.Vector2(r, y));
  const ayak = new THREE.Mesh(new THREE.LatheGeometry(profil, 48), sir); ayak.scale.x = 1.3; ayak.castShadow = ayak.receiveShadow = true;
  const bilezik = new THREE.Mesh(new THREE.TorusGeometry(0.0215, 0.0035, 8, 36), std(renk, {roughness: 0.25})); bilezik.rotation.x = Math.PI / 2; bilezik.position.y = 0.070; bilezik.scale.x = 1.3;
  kase.position.y = KAP_AYAK; g.add(ayak, bilezik, kase); return g;
}
export const KAP_AYAK = 0.120;   // boyun gibi uzun ayak: ayakta, boynunu eğip yer
export function mamaKabi() { const g = kap('#b5654a', '#6e3f2e'); g.add(serpinti(120, () => { const a = rast() * 7, r = Math.sqrt(rast()) * 0.036; return [Math.cos(a) * r * 1.42, 0.018 + (1 - r / 0.04) * 0.012 * rast(), Math.sin(a) * r]; }, 0.0062, [0x8a5a34, 0x9c6b40, 0x76492a, 0xa9784a], 0.8)); return ayakli(g, 0xb5654a); }
export function suKabi() { const g = kap('#4f7ea8', '#2f4f73'), su = new THREE.Mesh(new THREE.CircleGeometry(0.047, 48), new THREE.MeshStandardMaterial({color: 0xaed3ea, roughness: 0.04, metalness: 0.2, transparent: true, opacity: 0.82})); su.rotation.x = -Math.PI / 2; su.scale.set(1.42, 1, 1); su.position.y = 0.034; g.add(su); return ayakli(g, 0x4f7ea8); }
export function kucukHali() {   // sade, düz renk dokuma; kısa püskül
  const EN = 0.80, BOY = 0.54;
  const t = tuval(512, 352, (x, W, H) => {
    x.fillStyle = '#d9cfbe'; x.fillRect(0, 0, W, H);
    for (let i = 0; i < 16000; i++) { x.fillStyle = rast() < 0.5 ? 'rgba(255,255,255,.20)' : 'rgba(110,90,60,.11)'; x.fillRect(rast() * W, rast() * H, rast() < 0.5 ? 6 : 2, rast() < 0.5 ? 2 : 6); }
    x.strokeStyle = 'rgba(140,118,86,.45)'; x.lineWidth = 5; x.strokeRect(20, 20, W - 40, H - 40);
  });
  t.repeat.set(1 / EN, 1 / BOY); t.offset.set(0.5, 0.5);
  const g = new THREE.Group(), dokuma = tabaka(yuvarlak(EN, BOY, 0.035), 0.002, std(0xffffff, {map: t, roughness: 1})); g.add(dokuma);
  const puskul = std(0xd9cfbe, {roughness: 1});
  for (const s of [-1, 1]) for (let i = 0; i < 26; i++) { const p = new THREE.Mesh(new THREE.BoxGeometry(0.032, 0.003, 0.007), puskul); p.position.set(s * (EN / 2 + 0.016), 0.002, -BOY / 2 + 0.035 + i * (BOY - 0.07) / 25); p.rotation.y = (rast() - 0.5) * 0.35; p.receiveShadow = true; g.add(p); }
  return g;
}

// ---- kedi ağacı: siyah peluş taban ve katlar, halat sargılı direkler, altta kovuk, en üstte kenarlı yatak ----
function pelusDoku(renk, acik = 'rgba(255,255,255,.09)', koyu = 'rgba(0,0,0,.30)') {
  const t = tuval(256, 256, (x, W) => { x.fillStyle = renk; x.fillRect(0, 0, W, W); for (let i = 0; i < 7000; i++) { x.fillStyle = rast() < 0.5 ? acik : koyu; x.fillRect(rast() * W, rast() * W, 2, 2); } });
  t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(3, 3); return t;
}
export const AGAC_KATLARI = [new THREE.Vector3(0.10, 0.372, 0.02), new THREE.Vector3(-0.10, 0.692, 0.02), new THREE.Vector3(0.02, 1.012, 0.02)];   // Dobby'nin durduğu yerler (yerel)
export function kediAgaci() {
  const g = new THREE.Group(), pelus = std(0xffffff, {map: pelusDoku('#232226'), roughness: 1});
  const halat = tuval(128, 256, (x, W, H) => { x.fillStyle = '#c4a57c'; x.fillRect(0, 0, W, H); for (let y = 0; y < H; y += 9) { x.fillStyle = 'rgba(80,55,30,.55)'; x.fillRect(0, y, W, 2); x.fillStyle = 'rgba(255,240,210,.35)'; x.fillRect(0, y + 3, W, 2); } for (let i = 0; i < 900; i++) { x.fillStyle = 'rgba(90,60,35,.3)'; x.fillRect(rast() * W, rast() * H, 3, 1); } });
  const sisal = std(0xffffff, {map: halat, roughness: 0.95});
  const levha = (en, boy, x, y, z, kalin = 0.032, r = 0.05) => { const m = tabaka(yuvarlak(en, boy, r), kalin, pelus); m.position.set(x, y, z); g.add(m); return m; };
  const direk = (x, z, y0, y1) => {
    const h = y1 - y0;
    for (const [r, boy, mat, acik] of [[0.034, h, pelus, false], [0.039, h * 0.56, sisal, true]]) { const m = new THREE.Mesh(new THREE.CylinderGeometry(r, r, boy, 24, 1, acik), mat); m.position.set(x, y0 + h / 2, z); m.castShadow = m.receiveShadow = true; g.add(m); }
  };
  levha(0.50, 0.44, 0, 0, 0);
  const kovuk = tabaka(yuvarlak(0.28, 0.28, 0.06), 0.235, pelus); kovuk.position.set(-0.09, 0.034, 0); g.add(kovuk);
  const delik = new THREE.Mesh(new THREE.CircleGeometry(0.076, 32), new THREE.MeshBasicMaterial({color: 0x0b0a0c})); delik.position.set(-0.09, 0.145, 0.1455);
  const cerceve = new THREE.Mesh(new THREE.TorusGeometry(0.078, 0.013, 12, 40), pelus); cerceve.position.copy(delik.position); g.add(delik, cerceve);
  direk(0.18, -0.13, 0.032, 0.34); direk(-0.07, -0.11, 0.27, 0.34);   // alttan birinci kata
  levha(0.40, 0.30, 0.08, 0.34, 0);
  direk(-0.04, -0.12, 0.37, 0.66);
  levha(0.32, 0.28, -0.10, 0.66, -0.01);
  direk(-0.02, -0.11, 0.69, 0.98); direk(-0.17, -0.10, 0.69, 0.98);
  levha(0.40, 0.30, 0.02, 0.98, 0);
  const yol = new THREE.CatmullRomCurve3(yuvarlak(0.38, 0.28, 0.08).getSpacedPoints(40).slice(0, -1).map(p => new THREE.Vector3(p.x, 0, -p.y)), true);
  const kenar = new THREE.Mesh(new THREE.TubeGeometry(yol, 80, 0.028, 12, true), pelus); kenar.position.set(0.02, 1.025, 0); kenar.castShadow = kenar.receiveShadow = true; g.add(kenar);
  return g;
}

// ---- minder: gri, kenarları kabarık; videodaki gibi ----
export const MINDER_EN = 0.50, MINDER_BOY = 0.38, MINDER_IC = 0.022, MINDER_KENAR = 0.070;
export function minderYap() {
  const g = new THREE.Group(), kece = std(0xffffff, {map: pelusDoku('#9a9ca2', 'rgba(255,255,255,.18)', 'rgba(0,0,0,.14)'), roughness: 1}), ic = std(0xffffff, {map: pelusDoku('#aeb0b5', 'rgba(255,255,255,.16)', 'rgba(0,0,0,.11)'), roughness: 1});
  const taban = tabaka(yuvarlak(MINDER_EN - 0.04, MINDER_BOY - 0.04, 0.10), 0.016, ic); g.add(taban);
  const yol = new THREE.CatmullRomCurve3(yuvarlak(MINDER_EN - 0.06, MINDER_BOY - 0.06, 0.09).getSpacedPoints(48).slice(0, -1).map(p => new THREE.Vector3(p.x, 0, -p.y)), true);
  const kenar = new THREE.Mesh(new THREE.TubeGeometry(yol, 96, 0.036, 14, true), kece); kenar.position.y = 0.034; kenar.castShadow = kenar.receiveShadow = true; g.add(kenar);
  return g;
}

// ---- oyuncaklar: örgü iplikten balık ve kendi kendine giden top ----
export function iplikBalik() {
  const doku = tuval(256, 256, (x, W) => {
    const renk = ['#e8874a', '#f0c250', '#4ea3a6', '#ece3cf', '#c85a6e'];
    for (let i = 0; i < 12; i++) { x.fillStyle = renk[i % renk.length]; x.fillRect(0, i * W / 12, W, W / 12 + 1); }
    x.strokeStyle = 'rgba(60,35,25,.28)'; x.lineWidth = 3; for (let y = -16; y < W + 16; y += 14) for (let i = 0; i < 32; i++) { const px = i * 8; x.beginPath(); x.moveTo(px, y); x.lineTo(px + 4, y + 7); x.lineTo(px + 8, y); x.stroke(); }
  });
  const g = new THREE.Group(), orgu = std(0xffffff, {map: doku, roughness: 1});
  const govde = new THREE.Mesh(new THREE.SphereGeometry(1, 32, 20), orgu); govde.geometry.rotateZ(Math.PI / 2); govde.scale.set(0.064, 0.025, 0.037); govde.position.y = 0.025; g.add(govde);
  const s = new THREE.Shape(); s.moveTo(0, 0); s.quadraticCurveTo(-0.024, 0.030, -0.052, 0.040); s.quadraticCurveTo(-0.034, 0, -0.052, -0.040); s.quadraticCurveTo(-0.024, -0.030, 0, 0);
  const kuyruk = tabaka(s, 0.010, orgu); kuyruk.position.set(-0.055, 0.012, 0); g.add(kuyruk);
  const ip = std(0x4ea3a6, {roughness: 1});
  for (const [zz, renk] of [[0.022, 0xe8874a], [-0.018, 0xc85a6e]]) {
    const uc = new THREE.CatmullRomCurve3([[-0.10, 0.014, zz], [-0.125, 0.008, zz * 2.2], [-0.155, 0.006, zz * 1.3], [-0.175, 0.006, zz * 2.6]].map(p => new THREE.Vector3(...p)));
    const m = new THREE.Mesh(new THREE.TubeGeometry(uc, 20, 0.0035, 6), ip); m.castShadow = true; g.add(m);
    for (const t of [0.45, 1]) { const d = new THREE.Mesh(new THREE.SphereGeometry(0.008, 10, 8), std(renk, {roughness: 1})); d.position.copy(uc.getPoint(t)); d.castShadow = true; g.add(d); }
  }
  for (const zz of [0.017, -0.017]) { const ak = new THREE.Mesh(new THREE.SphereGeometry(0.0095, 12, 10), std(0xfdfaf2)), kara = new THREE.Mesh(new THREE.SphereGeometry(0.0052, 10, 8), std(0x17120f, {roughness: 0.3})); ak.position.set(0.036, 0.044, zz); kara.position.set(0.039, 0.051, zz * 1.05); g.add(ak, kara); }
  g.traverse(m => { if (m.isMesh) { m.castShadow = true; m.receiveShadow = true; } });
  return g;
}
export const TOP_R = 0.034;
export function akilliTopYap() {
  const g = new THREE.Group(), ic = new THREE.Group(); g.add(ic);
  const kabuk = new THREE.Mesh(new THREE.SphereGeometry(TOP_R, 32, 20), std(0xf3f5f7, {roughness: 0.22})); kabuk.castShadow = true; ic.add(kabuk);
  const isik = new THREE.MeshStandardMaterial({color: 0x2fb9c4, emissive: 0x3fe0ee, emissiveIntensity: 0.05, roughness: 0.3});
  const serit = new THREE.Mesh(new THREE.TorusGeometry(TOP_R, 0.0048, 10, 48), isik), serit2 = new THREE.Mesh(new THREE.TorusGeometry(TOP_R, 0.0022, 8, 48), isik); serit2.rotation.y = Math.PI / 2; ic.add(serit, serit2);
  const dugme = new THREE.Mesh(new THREE.CylinderGeometry(0.009, 0.009, 0.004, 20), std(0x2f6f78, {roughness: 0.4})); dugme.position.y = TOP_R; ic.add(dugme);
  g.userData = {ic, yak: (t, acik) => { isik.emissiveIntensity = acik ? 0.75 + 0.55 * Math.sin(t / 110) : 0.05; }};
  return g;
}
