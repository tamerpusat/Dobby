// Modelde olmayan hareketler, modelin kendi pozlarından kemik bükülerek kurulur: sırtüstü yatış, pati atma (vurma),
// pati verme, çak ve direkte tırnak törpüleme. Göz kapakları ve nefes gibi öbür izler taban hareketten korunur.
import * as THREE from 'three';

const X = new THREE.Vector3(1, 0, 0), Y = new THREE.Vector3(0, 1, 0);   // kedi +z'ye bakar: X yan, Y yukarı. Sağ ön bacak −x tarafında

export function pozUret(model, klipler) {
  const k = ad => model.getObjectByName(ad);
  const kemikler = []; model.traverse(o => o.isBone && kemikler.push(o));
  // karıştırıcı yalnız değişeni yazar: elle bükülen kemik kalmasın diye her pozdan önce kemikler başa alınır, karıştırıcı yenilenir
  const ilk = kemikler.map(b => [b.quaternion.clone(), b.position.clone()]), dinlen = () => kemikler.forEach((b, i) => { b.quaternion.copy(ilk[i][0]); b.position.copy(ilk[i][1]); });
  let mixer = null;
  const agi = []; model.traverse(o => o.isSkinnedMesh && /Govde/.test(o.name + ' ' + (o.parent ? o.parent.name : '')) && agi.push(o));
  const yer = ad => k(ad).getWorldPosition(new THREE.Vector3());
  const al = (ad, oran) => { if (mixer) mixer.uncacheRoot(model); dinlen(); mixer = new THREE.AnimationMixer(model); const a = mixer.clipAction(klipler[ad]); a.reset(); a.setLoop(THREE.LoopOnce, 1); a.clampWhenFinished = true; a.play(); a.time = klipler[ad].duration * oran; mixer.update(0); model.updateMatrixWorld(true); };
  // kemiği dünyadaki bir eksen etrafında çevirir (kendi köküne göre)
  const cevir = (ad, eksen, aci) => { const b = k(ad); const d = new THREE.Quaternion().setFromAxisAngle(eksen, aci).multiply(b.getWorldQuaternion(new THREE.Quaternion())); b.quaternion.copy(b.parent.getWorldQuaternion(new THREE.Quaternion()).invert().multiply(d)); b.updateWorldMatrix(false, true); };
  // bütün iskeleti verilen merkez etrafında döndürür
  const donder = (eksen, aci, merkez) => { const r = k('root'), p = r.getWorldPosition(new THREE.Vector3()).sub(merkez).applyAxisAngle(eksen, aci).add(merkez); cevir('root', eksen, aci); r.position.copy(r.parent.worldToLocal(p)); r.updateWorldMatrix(false, true); };
  const enAlt = () => { const v = new THREE.Vector3(); let m = 9; for (const o of agi) for (let i = 0, n = o.geometry.attributes.position.count; i < n; i += 7) { o.getVertexPosition(i, v); v.applyMatrix4(o.matrixWorld); if (v.y < m) m = v.y; } return m; };
  const oturt = () => { const r = k('root'), p = r.getWorldPosition(new THREE.Vector3()); p.y -= enAlt(); r.position.copy(r.parent.worldToLocal(p)); r.updateWorldMatrix(false, true); };
  const kare = () => kemikler.map(b => [b.quaternion.toArray(), b.position.toArray()]);
  // sağ ön patiyi (kedinin köküne göre) hedefe uzatır: omuz ve dirsek açılarını deneyerek bulur
  const uzat = (hx, hy, hz) => {
    const ust = k('upperarm_R'), on = k('forearm_R'), u0 = ust.quaternion.clone(), o0 = on.quaternion.clone(), hedef = new THREE.Vector3(hx, hy, hz);
    const dene = ([a, b, c]) => { ust.quaternion.copy(u0); on.quaternion.copy(o0); ust.updateWorldMatrix(true, true); cevir('upperarm_R', X, a); cevir('upperarm_R', Y, b); cevir('forearm_R', X, c); return yer('paw_R').distanceTo(hedef) + 0.002 * (Math.abs(a) + Math.abs(b) + Math.abs(c)); };
    let en = [-1.2, 0, 0], d = dene(en);
    for (let adim = 0.8; adim > 0.02; adim *= 0.6) for (let tur = 0; tur < 4; tur++) for (let i = 0; i < 3; i++) for (const s of [-1, 1]) { const t = en.slice(); t[i] += s * adim; if (Math.abs(t[0]) > 3 || Math.abs(t[1]) > 1.6 || Math.abs(t[2]) > 1.8) continue; const e = dene(t); if (e < d) { d = e; en = t; } }
    dene(en);
  };
  // taban hareketin kemik dışı izleri (göz kapağı, nefes) + bizim kemik karelerimiz
  const kur = (ad, taban, zamanlar, kareler) => {
    const izler = klipler[taban].tracks.filter(t => !/\.(quaternion|position)$/.test(t.name)).map(t => t.clone());
    kemikler.forEach((b, i) => {
      izler.push(new THREE.QuaternionKeyframeTrack(b.name + '.quaternion', zamanlar, kareler.flatMap(c => c[i][0])));
      izler.push(new THREE.VectorKeyframeTrack(b.name + '.position', zamanlar, kareler.flatMap(c => c[i][1])));
    });
    const c = new THREE.AnimationClip(ad, zamanlar[zamanlar.length - 1], izler); klipler[ad] = c; return c;
  };
  const basAcisi = () => { const h = yer('head'), g = yer('hips'); return Math.atan2(h.x - g.x, h.z - g.z); };   // başın gövdeye göre yönü

  // ---- sırtüstü: yan yatıştan döndürülür; karnı yukarıda, bir kolu başının üstünde, öteki göğsünde ----
  al('side', 0.5);
  {
    const eksen = yer('neck1').sub(yer('hips')).setY(0).normalize(), orta = yer('hips').add(yer('neck1')).multiplyScalar(0.5);
    const karin = yer('paw_R').add(yer('paw_L')).add(yer('hindpaw_R')).add(yer('hindpaw_L')).multiplyScalar(0.25).sub(orta); karin.addScaledVector(eksen, -karin.dot(eksen)).normalize();
    const aci = Math.atan2(new THREE.Vector3().crossVectors(karin, Y).dot(eksen), karin.dot(Y));
    donder(eksen, aci * 0.88, orta);
    const yan = new THREE.Vector3().crossVectors(Y, eksen).normalize();
    cevir('upperarm_R', eksen, -0.55); cevir('upperarm_R', yan, 1.15); cevir('forearm_R', yan, 0.35);   // başının üstüne uzanır
    cevir('upperarm_L', eksen, 0.65); cevir('forearm_L', yan, -0.85); cevir('wrist_L', yan, -0.7);   // göğsünde kıvrık
    cevir('thigh_R', eksen, -0.45); cevir('thigh_L', eksen, 0.45); cevir('shin_R', yan, -0.3);
    cevir('neck1', eksen, -0.25); cevir('head', eksen, -0.35);
    oturt();
  }
  const sirt = kare();
  kur('sirtustu', 'sleep', [0, klipler.sleep.duration], [sirt, sirt]);

  // ---- pati atma: çömelmişken sağ patiyi dışarıdan içeri savurur ----
  al('crouch', 1);
  const c0 = kare();
  uzat(-0.17, 0.13, 0.20); cevir('wrist_R', X, -0.3); cevir('neck2', Y, -0.2); const c1 = kare();   // yana açıp kaldırır
  al('crouch', 1); uzat(-0.02, 0.09, 0.28); cevir('wrist_R', X, 0.35); cevir('chest', Y, 0.12); const c2 = kare();   // hızla savurur
  al('crouch', 1); uzat(0.11, 0.04, 0.21); cevir('wrist_R', X, 0.55); cevir('chest', Y, 0.18); cevir('neck2', Y, 0.25); const c3 = kare();   // öbür yana geçer
  kur('patlat', 'crouch', [0, 0.14, 0.22, 0.31, 0.56], [c0, c1, c2, c3, c0]);

  // ---- pati verme: oturup patisini uzatır, bekler ----
  al('sit', 0.5); const o0 = kare();
  uzat(-0.055, 0.19, 0.19); cevir('wrist_R', X, 0.55); const o1 = kare();
  kur('pativer', 'sit', [0, 0.45, 2.2, 2.7], [o0, o1, o1, o0]);
  // ---- çak: patiyi yukarı kaldırıp öne vurur ----
  al('sit', 0.5); uzat(-0.09, 0.34, 0.14); cevir('wrist_R', X, -0.35); cevir('neck1', X, -0.12); const y1 = kare();
  al('sit', 0.5); uzat(-0.06, 0.31, 0.21); cevir('wrist_R', X, 0.2); cevir('neck1', X, -0.12); const y2 = kare();
  kur('cak', 'sit', [0, 0.35, 0.5, 0.62, 0.95, 1.45], [o0, y1, y2, y1, y1, o0]);

  // ---- direkte tırnak törpüleme: arka patileri yerde şahlanır, ön patileriyle sırayla aşağı çeker ----
  al('stand', 0);
  {
    const arka = yer('hindpaw_R').add(yer('hindpaw_L')).multiplyScalar(0.5);
    donder(X, -0.92, arka); cevir('thigh_R', X, 0.92); cevir('thigh_L', X, 0.92); cevir('neck1', X, 0.35); cevir('head', X, 0.25); cevir('tail01', X, 0.55); cevir('tail03', X, 0.35); cevir('tail06', X, 0.25);
    cevir('upperarm_R', X, -0.75); cevir('upperarm_L', X, -0.75);
    const r = k('root'), q = r.getWorldPosition(new THREE.Vector3()); q.y -= Math.min(yer('hindpaw_R').y, yer('hindpaw_L').y) - 0.004; r.position.copy(r.parent.worldToLocal(q)); r.updateWorldMatrix(false, true);   // arka patiler yerde
  }
  const t0 = kare();
  cevir('upperarm_R', X, -0.42); cevir('upperarm_L', X, 0.28); const t1 = kare();
  cevir('upperarm_R', X, 0.75); cevir('upperarm_L', X, -0.75); const t2 = kare();
  kur('tirmik', 'stand', [0, 0.28, 0.56], [t1, t2, t1]).userData = {pati: null};
  al('tirmik', 0); klipler.tirmik.userData.pati = yer('paw_R').add(yer('paw_L')).multiplyScalar(0.5);
  void t0;

  // yatışların başının yönü (gövdeye göre) ve gövdesinin ortası: minderde başı odaya dönsün, ortalansın diye
  for (const ad of ['sleep', 'side', 'loaf', 'doze', 'sirtustu']) { al(ad, 0.6); const o = yer('hips').add(yer('neck1')).multiplyScalar(0.5); klipler[ad].userData = {bas: basAcisi(), orta: o.setY(0)}; }
  // otururken yüzünün baktığı yön: komutlarda yüzü kameraya dönsün
  al('sit', 0.5); { const a = yer('tongue_tip').sub(yer('head')); klipler.sit.userData = {yuz: Math.atan2(a.x, a.z)}; }
  mixer.uncacheRoot(model); dinlen(); model.updateMatrixWorld(true);
}
