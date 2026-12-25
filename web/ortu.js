// Lila, ince beyaz çizgili örtü (videodaki). Üç hâli var: katlı, serili (mindere ya da yatağa) ve Dobby'nin üstünde.
// Üstündeyken gövdesinin o anki duruşundan bir yükseklik haritası çıkarılır ve kumaş onun üstüne oturtulur; başı açıkta
// kalır, altında yastık gibi toplanır. Sevdiği gibi: sırtüstüyken kolları da dışarıda.
import * as THREE from 'three';
import {rast, tuval} from './arac.js';
import {yuvarlak, tabaka} from './esyalar.js';

const N = 34, M = 28;   // kumaş ızgarası

export function ortuYap(scene) {
  const doku = tuval(256, 256, (x, W) => {
    x.fillStyle = '#b39db2'; x.fillRect(0, 0, W, W);
    for (let i = 0; i < 5000; i++) { x.fillStyle = rast() < 0.5 ? 'rgba(255,255,255,.07)' : 'rgba(70,40,70,.09)'; x.fillRect(rast() * W, rast() * W, 2, 2); }
    x.fillStyle = 'rgba(245,240,246,.75)'; for (let p = 20; p < W; p += 43) x.fillRect(p, 0, 3, W);
  });
  doku.wrapS = doku.wrapT = THREE.RepeatWrapping; doku.repeat.set(4, 4);   // uv metre cinsinden: çizgiler 4 cm arayla
  const kumas = new THREE.MeshStandardMaterial({map: doku, roughness: 0.95, side: THREE.DoubleSide});

  const katli = new THREE.Group();   // üç kat, biraz kayık
  for (let i = 0; i < 3; i++) { const m = tabaka(yuvarlak(0.18 - i * 0.008, 0.13 - i * 0.006, 0.028), 0.010, kumas); m.position.set((i - 1) * 0.005, i * 0.015, (1 - i) * 0.003); m.rotation.y = (i - 1) * 0.07; katli.add(m); }
  const geo = new THREE.PlaneGeometry(1, 1, N, M), bez = new THREE.Mesh(geo, kumas); bez.castShadow = bez.receiveShadow = true; bez.frustumCulled = false; bez.visible = false;
  scene.add(katli, bez);

  const K = (N + 1) * (M + 1), simdi = new Float32Array(K), hedef = new Float32Array(K);
  let tur = 'katli', yer = null, cerceve = null, sayac = 0, ortAni = null;

  function ciz() {   // cerceve: orta, yön açısı, en, boy; yükseklikler simdi[]'de
    const {mx, mz, c, s, en, boy} = cerceve, P = geo.attributes.position, UV = geo.attributes.uv;
    for (let iy = 0; iy <= M; iy++) for (let ix = 0; ix <= N; ix++) {
      const k = iy * (N + 1) + ix, u = (ix / N - 0.5) * en, w = (iy / M - 0.5) * boy; let x = mx + c * u - s * w, z = mz + s * u + c * w;
      if (cerceve.sinir) [x, z] = cerceve.sinir(x, z);
      P.setXYZ(k, x, simdi[k], z); UV.setXY(k, u, w);
    }
    P.needsUpdate = UV.needsUpdate = true; geo.computeVertexNormals(); geo.computeBoundingSphere(); geo.computeBoundingBox();
  }
  const cerceveKur = (mx, mz, aci, en, boy) => { cerceve = {mx, mz, c: Math.cos(aci), s: Math.sin(aci), en, boy}; };
  const kirisik = (u, w) => 0.0022 * Math.sin(u * 83 + w * 31) * Math.sin(w * 97 - u * 23);

  // Dobby'nin o anki duruşunda yüzeyi: gövde (örtünün altı) ve dışarıda kalacaklar (baş, kulaklar; istenirse ön kollar)
  const v = new THREE.Vector3(), BAS = /^(head|jaw|tongue|ear|eye)/, KOL = /^(forearm|wrist|paw)_[LR]$/;
  let secili = null;   // {model, kollar, liste: [mesh, gövde köşeleri, dışarıdakiler]}: her üç köşeden biri yeter
  function sec(model, kollar) {
    const liste = [];
    model.traverse(o => {
      if (!o.isSkinnedMesh || !/Govde|Kiyafet/.test(o.name + ' ' + (o.parent ? o.parent.name : ''))) return;
      const tur = o.skeleton.bones.map(k => /^tail/.test(k.name) ? 2 : BAS.test(k.name) || (kollar && KOL.test(k.name)) ? 1 : 0), no = o.geometry.attributes.skinIndex, ag = o.geometry.attributes.skinWeight, al = [], dis = [];
      for (let i = 0; i < no.count; i += 3) { let en = 0, b = 0; for (let j = 0; j < 4; j++) if (ag.getComponent(i, j) > en) { en = ag.getComponent(i, j); b = no.getComponent(i, j); } if (tur[b] === 0) al.push(i); else if (tur[b] === 1) dis.push(i); }
      liste.push([o, al, dis]);
    });
    return {model, kollar, liste};
  }
  function govde(model, kollar) {   // dünyadaki noktalar: {alt: gövde, dis: açıkta kalacaklar}
    if (!secili || secili.model !== model || secili.kollar !== kollar) secili = sec(model, kollar);
    model.updateWorldMatrix(true, true); const alt = [], dis = [];
    for (const [o, al, ds] of secili.liste) for (const [liste, hedefListe] of [[al, alt], [ds, dis]]) for (const i of liste) { o.getVertexPosition(i, v); v.applyMatrix4(o.matrixWorld); hedefListe.push(v.x, v.y, v.z); }
    return {alt, dis};
  }
  const hucre = (n, i, fn, yaricap) => {   // noktanın düştüğü ızgara hücresi ve komşuları
    const {mx, mz, c, s, en, boy} = cerceve, rx = n[i] - mx, rz = n[i + 2] - mz, ix = Math.round(((c * rx + s * rz) / en + 0.5) * N), iy = Math.round(((-s * rx + c * rz) / boy + 0.5) * M);
    for (let b = Math.max(0, iy - yaricap); b <= Math.min(M, iy + yaricap); b++) for (let a = Math.max(0, ix - yaricap); a <= Math.min(N, ix + yaricap); a++) fn(b * (N + 1) + a);
  };
  function otur({alt, dis}) {   // yükseklik haritası: gövdenin üstü, boşlukta eğimli iniş, açıkta kalanların altında toplanır
    const {mx, mz, c, s, en, boy} = cerceve, ham = new Float32Array(K), taban = new Float32Array(K), {yuzey} = ortAni;
    for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) { const k = b * (N + 1) + a, u = (a / N - 0.5) * en, w = (b / M - 0.5) * boy; ham[k] = taban[k] = yuzey(mx + c * u - s * w, mz + s * u + c * w) + 0.010; }
    for (let i = 0; i < alt.length; i += 3) hucre(alt, i, k => { if (alt[i + 1] + 0.010 > ham[k]) ham[k] = alt[i + 1] + 0.010; }, 1);
    const h = Float32Array.from(ham), dusus = en / N * 1.5;   // kumaş boşlukta birden düşmez: eğim sınırlı
    for (let t = 0; t < 14; t++) for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) {
      const k = b * (N + 1) + a, komsu = Math.max(a ? h[k - 1] : 0, a < N ? h[k + 1] : 0, b ? h[k - N - 1] : 0, b < M ? h[k + N + 1] : 0) - dusus;
      if (komsu > h[k]) h[k] = komsu;
    }
    for (let t = 0; t < 3; t++) for (let b = 1; b < M; b++) for (let a = 1; a < N; a++) { const k = b * (N + 1) + a; h[k] = Math.max(ham[k], (2 * h[k] + h[k - 1] + h[k + 1] + h[k - N - 1] + h[k + N + 1]) / 6); }
    // baş (ve dışarıdaki kollar): kumaş üstlerinden geçmez, altlarında yastık gibi toplanır
    const altSinir = new Float32Array(K).fill(9);
    for (let i = 0; i < dis.length; i += 3) hucre(dis, i, k => { if (dis[i + 1] < altSinir[k]) altSinir[k] = dis[i + 1]; }, 2);
    for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) {
      const k = b * (N + 1) + a, u = (a / N - 0.5) * en, w = (b / M - 0.5) * boy; let y = h[k] + kirisik(u, w);
      if (altSinir[k] < 9) { const tavan = Math.max(taban[k], altSinir[k] - 0.012), yastik = Math.min(tavan, taban[k] + 0.050) + 0.006 * Math.sin(u * 170 + w * 40) * Math.sin(w * 150); y = Math.min(Math.max(y, yastik), tavan); }
      hedef[k] = y;
    }
  }

  const goster = katliMi => { katli.visible = katliMi; bez.visible = !katliMi; };
  const nesne = {
    tur: () => tur, yer: () => yer,
    katla(p, don = 0) { tur = 'katli'; yer = null; katli.position.set(p.x, Math.max(0, p.y), p.z); katli.rotation.y = don; goster(true); },
    tasi(p) { tur = 'tasiniyor'; yer = null; katli.position.copy(p); goster(true); },
    // yukseklik(u, w): kumaşın o noktadaki yüksekliği
    ser(nere, merkez, aci, en, boy, yukseklik) {
      tur = 'serili'; yer = nere; cerceveKur(merkez.x, merkez.z, aci, en, boy);
      for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) { const u = (a / N - 0.5) * en, w = (b / M - 0.5) * boy; simdi[b * (N + 1) + a] = yukseklik(u, w) + kirisik(u, w); }
      goster(false); ciz();
    },
    // yuzey(x, z): kedinin yattığı yerin yüksekliği; kollar: ön kollar dışarıda kalsın; sinir: kumaşın taşmayacağı yer
    ort(model, yuzey, nere, {kollar = false, sinir = null} = {}) {
      const kalca = model.getObjectByName('hips').getWorldPosition(new THREE.Vector3()), boyun = model.getObjectByName('neck1').getWorldPosition(new THREE.Vector3());
      const aci = Math.atan2(boyun.z - kalca.z, boyun.x - kalca.x), c = Math.cos(aci), s = Math.sin(aci), n = govde(model, kollar);
      let u0 = 9, u1 = -9, w0 = 9, w1 = -9;   // gövdenin ve başın, boyun yönüne göre kapladığı alan
      for (const liste of [n.alt, n.dis]) for (let i = 0; i < liste.length; i += 3) { const u = c * liste[i] + s * liste[i + 2], w = -s * liste[i] + c * liste[i + 2]; u0 = Math.min(u0, u); u1 = Math.max(u1, u); w0 = Math.min(w0, w); w1 = Math.max(w1, w); }
      const en = THREE.MathUtils.clamp(u1 - u0 + 0.05, 0.30, 0.50), boy = THREE.MathUtils.clamp(w1 - w0 + 0.08, 0.24, 0.40), um = (u0 + u1) / 2 - 0.01, wm = (w0 + w1) / 2;
      cerceveKur(c * um - s * wm, s * um + c * wm, aci, en, boy); cerceve.sinir = sinir;
      tur = 'ortulu'; yer = nere; ortAni = {model, yuzey, kollar}; sayac = 0;
      otur(n); for (let k = 0; k < K; k++) simdi[k] = hedef[k] + 0.07;   // üstüne hafifçe iner
      goster(false); ciz();
    },
    guncelle(dt) {
      if (tur !== 'ortulu') return;
      if ((sayac += dt) > 0.45) { sayac = 0; otur(govde(ortAni.model, ortAni.kollar)); }   // nefes alır, kıpırdar
      let fark = 0; const k0 = Math.min(1, dt * 7);
      for (let k = 0; k < K; k++) { const d = hedef[k] - simdi[k]; if (Math.abs(d) > 0.0004) { simdi[k] += d * k0; fark = 1; } }
      if (fark) ciz();
    },
    vurdu(isin) {   // ışın örtüye değiyor mu (katlıyken parmak için biraz geniş)
      if (bez.visible) return isin.intersectObject(bez).length > 0;
      const p = katli.position; return isin.ray.intersectsBox(new THREE.Box3(new THREE.Vector3(p.x - 0.13, p.y - 0.02, p.z - 0.11), new THREE.Vector3(p.x + 0.13, p.y + 0.10, p.z + 0.11)));
    },
    nerede: () => (bez.visible ? geo.boundingBox.getCenter(new THREE.Vector3()) : katli.position.clone()),
  };
  return nesne;
}
