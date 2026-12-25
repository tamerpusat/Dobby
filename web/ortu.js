// Lila, ince beyaz çizgili örtü (videodaki). Üç hâli var: katlı, serili (mindere ya da yatağa) ve Dobby'nin üstünde.
// Üstündeyken gövdesinin o anki duruşundan bir yükseklik haritası çıkarılır ve kumaş onun üstüne oturtulur; başı açıkta kalır.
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
      const k = iy * (N + 1) + ix, u = (ix / N - 0.5) * en, w = (iy / M - 0.5) * boy;
      P.setXYZ(k, mx + c * u - s * w, simdi[k], mz + s * u + c * w); UV.setXY(k, u, w);
    }
    P.needsUpdate = UV.needsUpdate = true; geo.computeVertexNormals(); geo.computeBoundingSphere(); geo.computeBoundingBox();
  }
  const cerceveKur = (mx, mz, aci, en, boy) => { cerceve = {mx, mz, c: Math.cos(aci), s: Math.sin(aci), en, boy}; };
  const kirisik = (u, w) => 0.0022 * Math.sin(u * 83 + w * 31) * Math.sin(w * 97 - u * 23);

  // Dobby'nin bükülmüş yüzeyinden yükseklik haritası (her üç köşeden biri yeter); baş çevresi alınmaz
  const v = new THREE.Vector3(), bas = new THREE.Vector3();
  function kediden(model, yuzey) {
    const {mx, mz, c, s, en, boy} = cerceve, ham = new Float32Array(K).fill(yuzey + 0.006);
    model.updateWorldMatrix(true, true); model.getObjectByName('head').getWorldPosition(bas);
    model.traverse(o => {
      if (!o.isSkinnedMesh || !/Govde|Kiyafet/.test(o.name + ' ' + (o.parent ? o.parent.name : ''))) return;
      for (let i = 0, say = o.geometry.attributes.position.count; i < say; i += 3) {
        o.getVertexPosition(i, v); v.applyMatrix4(o.matrixWorld);
        if (v.distanceToSquared(bas) < 0.0081) continue;
        const rx = v.x - mx, rz = v.z - mz, ix = Math.round(((c * rx + s * rz) / en + 0.5) * N), iy = Math.round(((-s * rx + c * rz) / boy + 0.5) * M);
        for (let b = Math.max(0, iy - 1); b <= Math.min(M, iy + 1); b++) for (let a = Math.max(0, ix - 1); a <= Math.min(N, ix + 1); a++) { const k = b * (N + 1) + a; if (v.y + 0.010 > ham[k]) ham[k] = v.y + 0.010; }
      }
    });
    const h = Float32Array.from(ham), dusus = en / N * 1.6;   // kumaş boşlukta birden düşmez: eğim sınırlı
    for (let t = 0; t < 14; t++) for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) {
      const k = b * (N + 1) + a, komsu = Math.max(a ? h[k - 1] : 0, a < N ? h[k + 1] : 0, b ? h[k - N - 1] : 0, b < M ? h[k + N + 1] : 0) - dusus;
      if (komsu > h[k]) h[k] = komsu;
    }
    for (let t = 0; t < 3; t++) for (let b = 1; b < M; b++) for (let a = 1; a < N; a++) { const k = b * (N + 1) + a; h[k] = Math.max(ham[k], (2 * h[k] + h[k - 1] + h[k + 1] + h[k - N - 1] + h[k + N + 1]) / 6); }
    for (let b = 0; b <= M; b++) for (let a = 0; a <= N; a++) { const k = b * (N + 1) + a; hedef[k] = h[k] + kirisik((a / N - 0.5) * en, (b / M - 0.5) * boy); }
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
    ort(model, yuzey, nere) {
      const kalca = model.getObjectByName('hips').getWorldPosition(new THREE.Vector3()), boyun = model.getObjectByName('neck1').getWorldPosition(new THREE.Vector3());
      const dx = boyun.x - kalca.x, dz = boyun.z - kalca.z, aci = Math.atan2(dz, dx), en = Math.max(0.40, Math.hypot(dx, dz) + 0.24), ic = en / 2 - 0.03;
      cerceveKur(boyun.x - Math.cos(aci) * ic, boyun.z - Math.sin(aci) * ic, aci, en, 0.38);   // ön kenarı boynunda
      tur = 'ortulu'; yer = nere; ortAni = {model, yuzey}; sayac = 0;
      kediden(model, yuzey); for (let k = 0; k < K; k++) simdi[k] = hedef[k] + 0.07;   // üstüne hafifçe iner
      goster(false); ciz();
    },
    guncelle(dt) {
      if (tur !== 'ortulu') return;
      if ((sayac += dt) > 0.45) { sayac = 0; kediden(ortAni.model, ortAni.yuzey); }   // nefes alır, kıpırdar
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
