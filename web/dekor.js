// Sade oda: parke, duvarlar, tavandan sarkan lamba ve pencerenin gece manzarası. Pencere, altındaki kalorifer
// ve ona asılı yatak models/pencere.glb'den gelir. Buradakiler şekillerle çizilir, fotoğraf kullanılmaz.
import * as THREE from 'three';

// models/pencere.glb'nin ölçüleri (m): yatağın yerden yüksekliği, kaloriferin üstü ve ön yüzünün duvara uzaklığı
export const YUKSEK = 0.18, UST = YUKSEK + 0.176, ON = 0.095;

let tohum = 7; const rast = () => ((tohum = (tohum * 16807) % 2147483647) / 2147483647);   // her açılışta aynı oda
const std = (color, ek = {}) => new THREE.MeshStandardMaterial({color, roughness: 0.85, ...ek});
function tuval(w, h, ciz) { const c = document.createElement('canvas'); c.width = w; c.height = h; ciz(c.getContext('2d'), w, h); const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t; }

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
  const t = tuval(512, 320, (g, W, H) => {
    const gok = g.createLinearGradient(0, 0, 0, H); gok.addColorStop(0, '#0f1630'); gok.addColorStop(1, '#2b3158'); g.fillStyle = gok; g.fillRect(0, 0, W, H);
    for (let i = 0; i < 70; i++) { g.fillStyle = `rgba(255,255,240,${0.3 + rast() * 0.6})`; g.fillRect(rast() * W, rast() * H * 0.55, 2, 2); }
    g.fillStyle = '#f3edd2'; g.beginPath(); g.arc(W * 0.78, H * 0.2, 24, 0, 7); g.fill(); g.fillStyle = '#141b37'; g.beginPath(); g.arc(W * 0.755, H * 0.175, 22, 0, 7); g.fill();
    for (let x = 0; x < W; ) { const w = 44 + rast() * 60, h = H * (0.22 + rast() * 0.25); g.fillStyle = '#10142a'; g.fillRect(x, H - h, w - 4, h); for (let y = H - h + 10; y < H - 8; y += 18) for (let px = x + 7; px < x + w - 14; px += 15) if (rast() < 0.35) { g.fillStyle = '#ffd47a'; g.fillRect(px, y, 6, 8); } x += w; }
  });
  return new THREE.Mesh(new THREE.PlaneGeometry(0.466, 0.29), new THREE.MeshBasicMaterial({map: t, toneMapped: false}));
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
function lambaYap() {
  const g = new THREE.Group(), kordon = new THREE.Mesh(new THREE.CylinderGeometry(0.004, 0.004, 2, 8), std(0x3a2f28)); kordon.position.y = 1.07; g.add(kordon);
  const kumas = new THREE.MeshStandardMaterial({color: 0xe2a866, roughness: 0.9, side: THREE.DoubleSide, emissive: 0xffa646, emissiveIntensity: 0});
  const abajur = new THREE.Mesh(new THREE.CylinderGeometry(0.045, 0.12, 0.11, 40, 1, true), kumas); abajur.position.y = 0.025; g.add(abajur);
  const tepe = new THREE.Mesh(new THREE.CylinderGeometry(0.047, 0.047, 0.014, 32), std(0x6d4125)); tepe.position.y = 0.083; g.add(tepe);
  const kenar = new THREE.Mesh(new THREE.TorusGeometry(0.12, 0.006, 10, 48), std(0x6d4125)); kenar.rotation.x = Math.PI / 2; kenar.position.y = -0.030; g.add(kenar);
  const ampul = new THREE.Mesh(new THREE.SphereGeometry(0.030, 20, 14), new THREE.MeshBasicMaterial({color: 0xd8d2c4, toneMapped: false})); ampul.position.y = -0.030; g.add(ampul);
  const sonuk = new THREE.Color(0xd8d2c4), yanik = new THREE.Color(0xfff0c2);
  g.userData.yak = (l, gece) => { kumas.emissiveIntensity = l * (0.18 + 0.62 * gece); ampul.material.color.copy(sonuk).lerp(yanik, l); };
  return g;
}

export function odayiKur(scene) {
  const oda = new THREE.Group(); scene.add(oda);
  const yer = new THREE.Mesh(new THREE.PlaneGeometry(6, 4), std(0xffffff, {map: parke(), roughness: 0.55})); yer.rotation.x = -Math.PI / 2; yer.position.y = -0.003; yer.receiveShadow = true; oda.add(yer);
  const boya = std(0xffffff, {map: duvarDokusu(), roughness: 0.95}), supurgelik = std(0xf7f3ec, {roughness: 0.5});
  const duvar = w => { const m = new THREE.Mesh(new THREE.PlaneGeometry(w, 3), boya); m.position.y = 1.5; m.receiveShadow = true; const s = new THREE.Mesh(new THREE.BoxGeometry(w, 0.07, 0.014), supurgelik); s.position.set(0, 0.035, 0.007); s.receiveShadow = true; const g = new THREE.Group(); g.add(m, s); return g; };
  const arka = duvar(5), sol = duvar(4), sag = duvar(4); sol.rotation.y = Math.PI / 2; sag.rotation.y = -Math.PI / 2; oda.add(arka, sol, sag);   // tek yüzlü: kamera yana dönünce önünü kapatmaz

  const isik = new THREE.PointLight(0xffc07a, 0, 3.4, 1.5), lamba = lambaYap(), gece = geceManzarasi(), serce = serceYap(); gece.visible = serce.visible = false; oda.add(isik, lamba, gece, serce);
  gece.material.transparent = true;
  const pencereYer = new THREE.Vector3();

  let geceMiktari = 0, lambaMiktari = 0, pencereVar = false;   // gece: 0 gündüz .. 1 gece; lamba: 0 sönük .. 1 yanık
  function aksam(g, l = lambaMiktari) { geceMiktari = g; lambaMiktari = l; isik.intensity = l * (0.35 + 1.45 * g); lamba.userData.yak(l, g); gece.material.opacity = g; gece.visible = pencereVar && g > 0.02; }
  return {
    // dar: telefon gibi uzun ekran
    yerles(dar) {
      const z = dar ? -0.95 : -0.66, x = dar ? 1.12 : 1.72;
      arka.position.z = z; sol.position.x = -x; sag.position.x = x;
      lamba.position.set(dar ? 0.02 : -0.06, dar ? 1.12 : 0.86, z + 0.24); isik.position.set(lamba.position.x, lamba.position.y - 0.10, z + 0.50);   // ışık duvardan biraz önde: leke yapmasın
      return {duvarZ: z};
    },
    pencereYeri(p) { pencereYer.copy(p); gece.position.set(p.x - 0.016, YUKSEK + 0.358, p.z - 0.2555); },
    // serçe: u 0..1; null ise gider
    serce(u) { if (u === null) { serce.visible = false; return; } const [x, y] = serce.userData.koy(u); serce.position.set(pencereYer.x + x * 0.4, (y + 0.45) * 0.4, pencereYer.z - 0.645 * 0.4); },
    gunduz: () => geceMiktari < 0.5,
    pencereHazir() { pencereVar = true; aksam(geceMiktari); },
    aksam,
    lambaKutusu: () => new THREE.Box3().setFromCenterAndSize(lamba.position, new THREE.Vector3(0.30, 0.22, 0.26)),
  };
}
