// Pencere tüneği: arkası bize dönük oturup dışarıyı izlediği köşe (fotoğraflarındaki gibi): tüylü halı, minderli
// basamak, pati oymalı iki ahşap yan, koyu ahşap pencere, stor, kıvrımlı demirler ve dışarıda beyaz binalarla ağaçlar.
#pragma once
#define PENY .070f    // halının üstü: kedi bu yükseklikte oturur
#define PENZ -.060f   // oturduğu yer biraz geride

static float kutu(v3 p, float cx, float cy, float cz, float hx, float hy, float hz, float r) {   // köşeleri yuvarlak kutu
  float qx = fabsf(p.x - cx) - hx + r, qy = fabsf(p.y - cy) - hy + r, qz = fabsf(p.z - cz) - hz + r;
  float ax = maxf(qx, 0), ay = maxf(qy, 0), az = maxf(qz, 0);
  return sqrtf(ax * ax + ay * ay + az * az) + minf(maxf(qx, maxf(qy, qz)), 0) - r;
}
static float patiOyma(float u, float v) {   // tahtanın yüzünde pati: bir büyük yastık, dört parmak
  float kat = SADE ? 1.2f : 1; u /= SADE ? 1.85f : 1; v /= kat;   // pixel art'ta büyükçe (tahta yandan göründüğü için ende daha çok), yoksa kaybolur
  float a = u / .064f, b = (v + .034f) / .050f, d = (sqrtf(a * a + b * b) - 1) * .050f;
  static const float T[4][3] = {{-.078f, .030f, .022f}, {-.030f, .072f, .023f}, {.032f, .072f, .023f}, {.079f, .030f, .022f}};
  for (int i = 0; i < 4; i++) d = minf(d, hypotf(u - T[i][0], v - T[i][1]) - T[i][2]);
  return d * kat;
}
// yan tahtanın kendi koordinatı: x kalınlık, z genişlik; yon: solda 1, sağda -1 (iç yüzleri bize bakar)
static v3 tahtaYeri(v3 p, float cx, float cy, float cz, float a, float yon) {
  float c = cosf(a), s = sinf(a), dx = (p.x - cx) * yon, dz = p.z - cz; return V(dx * c + dz * s, p.y - cy, -dx * s + dz * c);
}
static float tahta(v3 p, float cx, float cy, float cz, float a, float yon, float hy, float hz) {
  v3 q = tahtaYeri(p, cx, cy, cz, a, yon); float d = kutu(q, 0, 0, 0, .022f, hy, hz, .018f); if (d > .03f) return d;
  return maxf(d, -patiOyma(q.z * yon, q.y - .030f));
}
static float demirler(v3 p) {   // dışarıdaki ferforje: altta göbek yapan çubuklar ve kıvrımlar
  const float zb = -.605f, k = SADE ? .0022f : 0; float d = 9;   // pixel art'ta ince demir kaybolmasın
  if (fabsf(p.z - zb) > .06f) return fabsf(p.z - zb) - .02f;
  for (int i = 0; i < 5; i++) {
    float x0 = -.520f + .235f * i, t = sat((1.06f - p.y) / .50f), bx = x0 + .056f * sinf(PI * t);
    if (fabsf(p.x - x0) > .17f) continue;
    d = minf(d, hypotf(p.x - bx, p.z - zb) - .0090f - k);
    for (int s = -1; s < 2 && !SADE; s += 2) {   // iki yana bakan kıvrım (pixel art'ta okunmaz, orada yalnız çubuklar)
      float qx = p.x - (x0 + .052f + s * .040f), qy = p.y - (.780f + s * .012f), r = hypotf(qx, qy) - .030f, h = hypotf(r, p.z - zb) - .0062f - k;
      if (qx * s < 0 && qy * s > 0) h = maxf(h, .006f - minf(qy * s, -qx * s));
      d = minf(d, h); }
  }
  d = minf(d, hypotf(p.y - .780f, p.z - zb) - .0072f - .35f * k);
  return maxf(d, kutu(p, -.040f, .895f, zb, .565f, .345f, .05f, 0));
}
static float pencered(v3 p, int *m, int fine) {
  *m = PCERCEVE; if (p.z > .40f) return ISIKTA ? 1.f : p.z - .36f; if (p.y < -.05f) return ISIKTA ? 1.f : -p.y - .02f; float d = 9, h;
  // halı: kabarık, yumuşak
  float hali = kutu(p, -.030f, .035f, -.110f, .660f, .036f, .420f, .032f);
  if (hali < .03f && !SADE) { float w = worley(mul(p, 46)), w1 = noise(mul(p, 130)); hali -= .0085f * (1 - w * w * 1.2f) + .0050f * w1 - .0060f; }
  if (hali < d) { d = hali; *m = PHALI; }
  // minderli basamak ve sağdaki ince desteği
  float minder = kutu(p, -.140f, .400f, -.470f, .380f, .040f, .105f, .036f); if (minder < .03f && !SADE) minder -= .0035f * noise(mul(p, 140)) - .0018f; if (minder < d) { d = minder; *m = PMINDER; }
  float destek = kutu(p, .180f, .215f, -.500f, .040f, .150f, .050f, .014f); if (destek < d) { d = destek; *m = PTAHTA; }
  // iki yan tahta
  float sol = tahta(p, -.600f, .300f, -.200f, .52f, 1, .262f, .245f), sag = tahta(p, .545f, .278f, -.280f, .62f, -1, .245f, .225f);
  if (minf(sol, sag) < d) { d = minf(sol, sag); *m = PTAHTA; }
  // pencere: kasa, denizlik, stor, demirler, manzara
  if (p.z < -.42f) {
    float kasa = maxf(kutu(p, -.040f, .895f, -.610f, .665f, .425f, .040f, .014f), -kutu(p, -.040f, .895f, -.610f, .565f, .345f, .100f, .006f));
    float ic = maxf(kutu(p, -.040f, .895f, -.625f, .590f, .370f, .016f, .006f), -kutu(p, -.040f, .895f, -.625f, .540f, .322f, .060f, .004f));   // içteki ince kanat
    float denizlik = kutu(p, -.040f, .493f, -.575f, .700f, .026f, .068f, .012f); kasa = minf(minf(kasa, ic), denizlik); if (kasa < d) { d = kasa; *m = PCERCEVE; }
    float stor = kutu(p, -.040f, 1.172f, -.628f, .545f, .072f, .012f, .006f); if (stor < .02f) stor -= .0042f * fabsf(sinf(p.y * PI / .026f)) - .0028f; stor = minf(stor, seg(p, V(-.575f, 1.098f, -.626f), V(.495f, 1.098f, -.626f), .012f, .012f, &h)); if (stor < d) { d = stor; *m = PPERDE; }
    float dm = demirler(p); if (dm < d) { d = dm; *m = PDEMIR; }
    float manzara = kutu(p, -.040f, .895f, -.675f, .575f, .355f, .008f, 0); if (manzara < d) { d = manzara; *m = PMANZARA; }
  } else if (!ISIKTA) d = minf(d, p.z + .50f);   // arkadaki pencere henüz hesaplanmadı: ışın onu atlayıp geçmesin
  (void)fine; return d;
}
// ---- renkler ----
static v3 manzara(float x, float y) {   // dışarısı: bulutlu aydınlık gök, beyaz apartmanlar, ağaçlar
  v3 gok = mix3(hex(0xd5dde6), hex(0xf3f5f7), ss(.80f, 1.20f, y)); float bulut = fbm(V(x * 3.2f + 4, y * 6.5f, 1.7f)); gok = mix3(gok, hex(0xfdfdfd), .75f * ss(.50f, .74f, bulut)); v3 c = gok;
  static const float B[7][4] = {{-.66f, -.43f, .930f, 0}, {-.43f, -.27f, 1.010f, 1}, {-.27f, -.09f, .865f, 2}, {-.11f, .10f, 1.075f, 0}, {.10f, .23f, .905f, 1}, {.23f, .41f, 1.010f, 2}, {.41f, .60f, .885f, 0}};
  static const unsigned DUVAR[3] = {0xeceae4, 0xe2d9c8, 0xf4f3f0};
  for (int i = 0; i < 7; i++) { if (x < B[i][0] || x >= B[i][1] || y > B[i][2]) continue;
    int tur = (int)B[i][3]; float u = x - B[i][0], gx = u / .047f, gy = (y - .545f) / .058f, fx = gx - floorf(gx), fy = gy - floorf(gy); c = hex(DUVAR[tur]);
    if (u > (B[i][1] - B[i][0]) * .72f) c = mul(c, .84f);   // yan yüzü gölgede
    if (fy < .14f) c = mix3(c, hex(0xbfb8ac), .75f);        // balkon çizgisi
    else if (fx > .22f && fx < .74f && fy > .30f && fy < .82f && u > .012f && u < B[i][1] - B[i][0] - .012f && y < B[i][2] - .030f) c = mix3(hex(0x6c7a8c), hex(0x9fb0c2), noise(V(floorf(gx) * 3.1f, floorf(gy) * 5.7f, (float)i)));
    if (y > B[i][2] - .018f) c = tur == 1 ? hex(0xae7a62) : hex(0xc4bdb1); }
  float agac = .625f + .100f * noise(V(x * 8.5f + 2, 3, 0)) + .045f * noise(V(x * 31, 5, 0));
  float yaprak = agac + .012f * noise(V(x * 130, y * 130, 2)) - y;
  if (yaprak > 0) { c = mix3(hex(0x3d5433), hex(0x7d9658), ss(.30f, .75f, noise(V(x * 42, y * 42, 4)))); c = mix3(c, hex(0x2b3b26), .45f * ss(.55f, .80f, noise(V(x * 90, y * 90, 9)))); if (yaprak < .016f) c = mix3(c, gok, .30f); }
  return mix3(c, hex(0xeef2f6), .12f);
}
static v3 pencereRenk(v3 p, int m, float *spec, float *gl, float *sheen) {
  if (m == PHALI) { *sheen = .50f; float n = noise(mul(p, 95)), n2 = noise(mul(p, 34)); return mul(mix3(hex(0xcfc4b2), hex(0xe6ddcd), ss(.3f, .7f, n2)), .88f + .24f * n); }
  if (m == PMINDER) { *sheen = .45f; return mul(mix3(hex(0x8f7b7b), hex(0xa38f8d), noise(mul(p, 30))), .90f + .20f * noise(mul(p, 210))); }
  if (m == PTAHTA) { *spec = .10f; *gl = 14; v3 q = p.x < 0 ? tahtaYeri(p, -.600f, .300f, -.200f, .52f, 1) : tahtaYeri(p, .545f, .278f, -.280f, .62f, -1);
    float damar = noise(V(q.z * 52 + 2.6f * noise(V(q.y * 6, q.z * 9, 1)), q.y * 3.2f, q.x * 20)), ince = noise(V(q.z * 190, q.y * 14, 7));
    v3 c = mix3(hex(0xd2a46c), hex(0xa97844), ss(.48f, .76f, damar)); return mul(c, .93f + .14f * ince); }
  if (m == PCERCEVE) { *spec = .22f; *gl = 26; float damar = noise(V(p.x * 6, p.y * 70 + 2 * noise(mul(p, 9)), p.z * 40)); return mix3(hex(0x3a2015), hex(0x57331f), ss(.35f, .75f, damar)); }
  if (m == PPERDE) return mul(hex(0xc9c6bd), .93f + .14f * noise(mul(p, 160)));
  *spec = .38f; *gl = 22; return hex(0x55504c);   // demir
}
