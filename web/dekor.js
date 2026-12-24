// Sade oda: parke, duvarlar, akşamları soldan sıcak bir ışık ve pencerenin gece manzarası. Pencere, altındaki kalorifer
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

export function odayiKur(scene) {
  const oda = new THREE.Group(); scene.add(oda);
  const yer = new THREE.Mesh(new THREE.PlaneGeometry(6, 4), std(0xffffff, {map: parke(), roughness: 0.55})); yer.rotation.x = -Math.PI / 2; yer.position.y = -0.003; yer.receiveShadow = true; oda.add(yer);
  const boya = std(0xffffff, {map: duvarDokusu(), roughness: 0.95}), supurgelik = std(0xf7f3ec, {roughness: 0.5});
  const duvar = w => { const m = new THREE.Mesh(new THREE.PlaneGeometry(w, 3), boya); m.position.y = 1.5; m.receiveShadow = true; const s = new THREE.Mesh(new THREE.BoxGeometry(w, 0.07, 0.014), supurgelik); s.position.set(0, 0.035, 0.007); s.receiveShadow = true; const g = new THREE.Group(); g.add(m, s); return g; };
  const arka = duvar(5), sol = duvar(4), sag = duvar(4); sol.rotation.y = Math.PI / 2; sag.rotation.y = -Math.PI / 2; oda.add(arka, sol, sag);   // tek yüzlü: kamera yana dönünce önünü kapatmaz

  const isik = new THREE.PointLight(0xffc07a, 0, 3.2, 1.6), gece = geceManzarasi(); gece.visible = false; oda.add(isik, gece);   // akşam: soldan sıcak bir ışık

  let geceMiktari = 0, pencereVar = false;   // 0 gündüz .. 1 gece
  function aksam(g) { geceMiktari = g; isik.intensity = 1.7 * g; gece.visible = pencereVar && g > 0.5; }
  return {
    // dar: telefon gibi uzun ekran
    yerles(dar) {
      const z = dar ? -0.95 : -0.66, x = dar ? 1.12 : 1.72;
      arka.position.z = z; sol.position.x = -x; sag.position.x = x; isik.position.set(dar ? -0.98 : -1.5, 0.86, z + 0.22);
      return {duvarZ: z};
    },
    pencereYeri(p) { gece.position.set(p.x - 0.016, YUKSEK + 0.358, p.z - 0.2555); },
    pencereHazir() { pencereVar = true; aksam(geceMiktari); },
    aksam,
  };
}
