// Pencere köşesi: arkası bize dönük oturup dışarıyı izlediği yer (fotoğraflarındaki gibi). Pencerenin altında kalorifer,
// ona asılı kalorifer yatağı (tüylü halı, pati oymalı iki ahşap yan); üstte koyu ahşap pencere, stor, kıvrımlı demirler
// ve dışarıda beyaz binalarla ağaçlar. Ön patileri kaloriferin üstünde durur.
#pragma once
#define PENY .070f    // halının üstü (yatağın tabanından): kedi bu yükseklikte oturur
#define PENZ -.060f   // oturduğu yer biraz geride
#define TH .450f      // yatak yerden bu kadar yukarıda, kaloriferde asılı (1 birim = 40 cm)
#define KUST (TH + .440f)   // kaloriferin düz üstü: yatakta oturan Dobby'nin ön patileri buraya gelir
#define KAL_X -.040f  // pencerenin ortası
#ifdef WEB_ODA   // web odasında pencere büyük ve yukarıda, kalorifer iri; masaüstünün tuvali dar, orada eski ölçüler
#define KAL_EN 1.200f // kaloriferin yarı eni
#define KAL_ALT .050f // panelin altı
#define KAL_DILIM 17  // dilim sayısı eksi bir
#define PEN_OLCU 1.65f  // pencerenin denizliği kaloriferle aynı genişlikte
#define PEN_YUK .120f
#define PEN_ORTA 1.060f // bu çizginin üstü (düz demirler) yukarı uzar: boylu pencere, kedi ağacının tepesinden de bakılır
#define PEN_UZAT .670f
#else
#define KAL_EN .910f  // kaloriferin yarı eni: yataktan geniş, iki yandan görünür
#define KAL_ALT .100f
#define KAL_DILIM 13
#endif
// yatağın yan tahtaları: ortası, dönüşü (başının yanı geniş olsun diye soldaki dışarıda ve daha düz)
#define SOL_X -.775f
#define SOL_A .36f
#define SAG_X .615f
#define SAG_A .52f
#define KAL_ADIM ((2 * KAL_EN - .11f) / KAL_DILIM)   // dilimlerin arası
// pencerenin kendi koordinatı (yatağınki gibi TH'siz). Web odasında denizliğin altına göre büyür, yukarı kayar ve üstü uzar
static v3 manzaraKoord(v3 p) {   // dışarısı uzamaz: üstte gökyüzü kalır
#ifdef WEB_ODA
  return V((p.x - KAL_X) / PEN_OLCU + KAL_X, (p.y - TH - .468f - PEN_YUK) / PEN_OLCU + .468f, p.z);
#else
  return V(p.x, p.y - TH, p.z);
#endif
}
static v3 pencereKoord(v3 p) {
  v3 w = manzaraKoord(p);
#ifdef WEB_ODA
  float u = w.y - PEN_ORTA; w.y -= u < 0 ? 0 : u > PEN_UZAT ? PEN_UZAT : u;
#endif
  return w;
}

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
static float kalorifer(v3 p) {   // yere göre: panel gövde, yuvarlak dilimler, düz üst kapak, iki boru, vana
  const float alt = KAL_ALT, zd = -.493f, r = .043f, y = (KUST - .035f + alt) * .5f, h = (KUST - .035f - alt) * .5f; float t;
  float d = kutu(p, KAL_X, y, (-.657f + zd) * .5f, KAL_EN, h, (zd + .657f) * .5f, .020f);
  float u = p.x - (KAL_X - KAL_EN + .055f), i = minf(maxf(floorf(u / KAL_ADIM + .5f), 0), KAL_DILIM);
  d = minf(d, kutu(V(u - i * KAL_ADIM, p.y, p.z), 0, y, zd, r, h - .006f, r, r * .9f));
  d = minf(d, kutu(p, KAL_X, KUST - .0175f, (-.657f - .450f) * .5f, KAL_EN + .012f, .0175f, (.657f - .450f) * .5f, .008f));
  for (int s = -1; s < 2; s += 2) d = minf(d, seg(p, V(KAL_X + s * (KAL_EN - .12f), 0, -.555f), V(KAL_X + s * (KAL_EN - .12f), alt + .03f, -.555f), .022f, .022f, &t));
  return minf(d, seg(p, V(KAL_X + KAL_EN - .12f, alt + .03f, -.555f), V(KAL_X + KAL_EN - .12f, alt + .03f, -.485f), .030f, .034f, &t));   // vana öne bakar
}
static float askilar(v3 p) {   // yatağın iki askısı: tabanından kaloriferin üstüne
  float d = 9;
  for (int s = -1; s < 2; s += 2) { float x = KAL_X + s * .50f;
    d = minf(d, kutu(p, x, (TH - .030f + KUST + .012f) * .5f, -.440f, .023f, (KUST + .012f - TH + .030f) * .5f, .008f, .004f));
    d = minf(d, kutu(p, x, KUST + .008f, (-.657f - .432f) * .5f, .023f, .008f, (.657f - .432f) * .5f, .004f)); }
  return d;
}
// ---- serçe: dışarıda demire konar (wkus). Yeri pencerenin kendi ölçüsünde (TH'siz); x: ileri, KUSD ile aynalanır ----
static int KUS = 0; static v3 KUSP; static float KUSF = 0, KUSB = 0, KUSD = 1, KUSU = 0;   // KUS: var mı; KUSF: kanat açısı; KUSB: gagalarken baş; KUSU: uçuyor
static float kusd(v3 p, int *parca) {
  v3 r = sub(p, KUSP); r.x *= KUSD; *parca = 0; float t; float d = len(r); if (d > .24f) return d - .20f;
  v3 g = V(r.x * .83f + r.y * .38f, -r.x * .38f + r.y * .92f, r.z);   // gövde göğsü havada eğik
  d = (len(V(g.x / .086f, g.y / .062f, g.z / .056f)) - 1) * .056f;
  v3 bas = V(.062f + .022f * KUSB, .058f - .072f * KUSB, 0); float h = len(sub(r, bas)) - .043f; if (h < d) *parca = 1; d = smin(d, h, .018f);
  float gaga = seg(r, add(bas, V(.034f, -.002f, 0)), add(bas, V(.070f, -.012f - .006f * KUSB, 0)), .014f, .002f, &t); if (gaga < d) { d = gaga; *parca = 2; }
  float goz = len(sub(r, add(bas, V(.022f, .010f, .036f)))) - .0095f; if (goz < d) { d = goz; *parca = 3; }
  float kuyruk = seg(V(r.x, r.y, r.z * 2.2f), V(-.060f, .000f, 0), V(-.150f, .030f - .02f * KUSU, 0), .026f, .013f, &t); if (kuyruk < d) *parca = 4; d = smin(d, kuyruk, .010f);
  for (int s = -1; s < 2; s += 2) {   // kanatlar: kapalıyken yanında, uçarken açılıp çırpar
    v3 kok = V(-.005f, .014f, s * .040f), uc = KUSU > .5f ? add(kok, V(-.035f, .110f * sinf(KUSF), s * .105f * cosf(KUSF))) : add(kok, V(-.085f, -.012f, s * .012f));
    float k = seg(V(r.x, r.y, r.z), kok, uc, .026f, .008f, &t); if (k < d) { d = k; *parca = 5; } }
  if (KUSU < .5f) for (int s = -1; s < 2; s += 2) { float b = seg(r, V(.008f, -.040f, s * .020f), V(.016f, -.092f, s * .022f), .0062f, .0058f, &t); if (b < d) { d = b; *parca = 6; } }
  return d;
}
static v3 kusrenk(v3 p) {
  int parca; kusd(p, &parca); v3 r = sub(p, KUSP); r.x *= KUSD;
  if (parca == 2) return hex(0x3b302a); if (parca == 3) return hex(0x0e0908); if (parca == 6) return hex(0x8a6a55);
  if (parca == 5) return fabsf(noise(mul(r, 60))) > .62f ? hex(0xc9b597) : hex(0x5b3c26);
  if (parca == 4) return hex(0x4e3626);
  if (parca == 1) return r.y > .072f - .05f * KUSB ? hex(0x5a3a28) : hex(0xd9cfbf);
  return r.y < .002f ? hex(0xd3c4ad) : mul(hex(0x86603f), .85f + .3f * noise(mul(r, 80)));
}
static float pencered(v3 p, int *m, int fine) {
  *m = PCERCEVE; if (p.z > .40f) return ISIKTA ? 1.f : p.z - .36f; if (p.y < -.05f) return ISIKTA ? 1.f : -p.y - .02f; float d = 9, h;
  float kal = kalorifer(p); if (kal < d) { d = kal; *m = PKALORIFER; }
  float ask = askilar(p); if (ask < d) { d = ask; *m = PASKI; }
  v3 q = V(p.x, p.y - TH, p.z);   // yatak ve pencere TH kadar yukarıda
  // halı: kabarık, yumuşak; altında ahşap tabanı
  float hali = kutu(q, -.075f, .035f, -.110f, .760f, .036f, .420f, .032f);
  if (hali < .03f && !SADE) { float w = worley(mul(q, 46)), w1 = noise(mul(q, 130)); hali -= .0085f * (1 - w * w * 1.2f) + .0050f * w1 - .0060f; }
  if (hali < d) { d = hali; *m = PHALI; }
  float taban = kutu(q, -.070f, -.014f, -.090f, .790f, .018f, .360f, .008f); if (taban < d) { d = taban; *m = PTAHTA; }
  // iki yan tahta
  float sol = tahta(q, SOL_X, .300f, -.200f, SOL_A, 1, .262f, .245f), sag = tahta(q, SAG_X, .278f, -.280f, SAG_A, -1, .245f, .225f);
  if (minf(sol, sag) < d) { d = minf(sol, sag); *m = PTAHTA; }
  // pencere: kasa, denizlik, stor, demirler, manzara
  if (p.z < -.42f) {
    const v3 w = pencereKoord(p);
    float kasa = maxf(kutu(w, -.040f, .895f, -.610f, .665f, .425f, .040f, .014f), -kutu(w, -.040f, .895f, -.610f, .565f, .345f, .100f, .006f));
    float ic = maxf(kutu(w, -.040f, .895f, -.625f, .590f, .370f, .016f, .006f), -kutu(w, -.040f, .895f, -.625f, .540f, .322f, .060f, .004f));   // içteki ince kanat
    float denizlik = kutu(w, -.040f, .493f, -.575f, .700f, .026f, .068f, .012f); kasa = minf(minf(kasa, ic), denizlik); if (kasa < d) { d = kasa; *m = PCERCEVE; }
    float stor = kutu(w, -.040f, 1.172f, -.628f, .545f, .072f, .012f, .006f); if (stor < .02f) stor -= .0042f * fabsf(sinf(w.y * PI / .026f)) - .0028f; stor = minf(stor, seg(w, V(-.575f, 1.098f, -.626f), V(.495f, 1.098f, -.626f), .012f, .012f, &h)); if (stor < d) { d = stor; *m = PPERDE; }
    float dm = demirler(w); if (dm < d) { d = dm; *m = PDEMIR; }
    if (KUS) { int kp; float k = maxf(kusd(w, &kp), maxf(fabsf(w.x + .040f) - .560f, fabsf(w.y - .895f) - .340f)); if (k < d) { d = k; *m = PKUS; } }   /* yalnız camın içinde görünür */
    float manz = kutu(w, -.040f, .895f, -.675f, .575f, .355f, .008f, 0); if (manz < d) { d = manz; *m = PMANZARA; }
  } else if (!ISIKTA) d = minf(d, p.z + .50f);   // arkadaki pencere henüz hesaplanmadı: ışın onu atlayıp geçmesin
  (void)fine; return d;
}
// ---- renkler ----
// beyaz apartmanlar ve ağaçlar: c arkalarındaki gök (web'de dağlar da)
static v3 sehir(float x, float y, v3 c) {
  const v3 gok = c;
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
  return c;
}
#ifdef WEB_ODA
// web odasında evlerin arkasında bulutlu gök ve arka arkaya yeşil dağlar
static float sirt(float x, const float (*z)[3], int n) { float h = 0; for (int i = 0; i < n; i++) { float t = 1 - fabsf(x - z[i][0]) / z[i][1]; if (t > 0) h = maxf(h, z[i][2] * t * (2 - t) * .55f + z[i][2] * t * .45f); } return h; }
static v3 daglar(float x, float y) {
  v3 c = mix3(hex(0xc9def0), hex(0x6a9fd8), ss(1.05f, 1.90f, y));
  static const float B[6][3] = {{-.36f, 1.66f, .17f}, {-.22f, 1.70f, .13f}, {.20f, 1.50f, .12f}, {.30f, 1.53f, .15f}, {.40f, 1.49f, .11f}, {.02f, 1.84f, .14f}};
  float bulut = 0; for (int i = 0; i < 6; i++) { float dx = x - B[i][0], dy = (y - B[i][1]) * 1.7f; if (dy < -.04f) dy *= 1.5f; bulut = maxf(bulut, 1 - sqrtf(dx * dx + dy * dy) / B[i][2]); }   // altı yassı, üstü kabarık
  bulut = ss(.02f, .55f, bulut + .80f * (fbm(V(x * 14, y * 17, 3.1f)) - .5f));
  c = mix3(c, mix3(hex(0xc3ccda), hex(0xf4f6fa), ss(-.02f, .10f, y - 1.55f + .12f * (fbm(V(x * 9, y * 9, 1)) - .5f) + (x > .1f ? .12f : 0))), bulut);
  static const float U[3][3] = {{-.30f, .42f, .40f}, {.24f, .36f, .28f}, {.55f, .25f, .18f}}, O[3][3] = {{.03f, .46f, .34f}, {-.58f, .34f, .22f}, {.52f, .36f, .24f}};
  float uzak = 1.08f + sirt(x, U, 3) + .040f * (fbm(V(x * 11, .5f, 2)) - .5f), orta = .90f + sirt(x, O, 3) + .045f * (fbm(V(x * 17, 2.5f, 0)) - .5f);
  float kir = .045f * (fbm(V(x * 18, y * 9, 3)) - .5f);   // yamaçların ışık sınırı düz çizgi olmasın
  if (y < uzak) { float isik = ss(-.022f, .022f, sirt(x + .035f, U, 3) - sirt(x - .035f, U, 3) + kir); c = mul(mix3(hex(0x6f9488), hex(0x8fb0a8), ss(.20f, .02f, uzak - y)), (.88f + .14f * isik) * (.94f + .12f * fbm(V(x * 30, y * 30, 4)))); c = mix3(c, hex(0xc9def0), .22f); }
  if (y < orta) { float isik = ss(-.025f, .025f, sirt(x + .035f, O, 3) - sirt(x - .035f, O, 3) + kir); c = mul(mix3(hex(0x3c6b3e), hex(0x5d8d4c), ss(.22f, .01f, orta - y)), (.84f + .24f * isik) * (.82f + .36f * fbm(V(x * 38, y * 38, 7)))); c = mix3(c, hex(0xc9def0), .08f); }
  return c;
}
static v3 manzara(float x, float y) { return mix3(sehir(x, y, daglar(x, y)), hex(0xeef2f6), .07f); }
#else
static v3 manzara(float x, float y) {   // dışarısı: bulutlu aydınlık gök, beyaz apartmanlar, ağaçlar
  v3 gok = mix3(hex(0xd5dde6), hex(0xf3f5f7), ss(.80f, 1.20f, y)); float bulut = fbm(V(x * 3.2f + 4, y * 6.5f, 1.7f)); gok = mix3(gok, hex(0xfdfdfd), .75f * ss(.50f, .74f, bulut));
  return mix3(sehir(x, y, gok), hex(0xeef2f6), .12f);
}
#endif
static v3 pencereRenk(v3 p, int m, float *spec, float *gl, float *sheen) {
  if (m == PKALORIFER) { *spec = .26f; *gl = 30; float u = (p.x - (KAL_X - KAL_EN + .055f)) / KAL_ADIM, ara = fabsf(u - floorf(u + .5f));   // dilim araları biraz koyu
    return p.y < KUST - .040f && ara > .36f && fabsf(p.x - KAL_X) < KAL_EN - .07f ? hex(0xc4bfb5) : hex(0xebe8e1); }
  if (m == PASKI) { *spec = .42f; *gl = 28; return hex(0x98928a); }
  if (m == PKUS) { *sheen = .35f; return kusrenk(pencereKoord(p)); }
  p.y -= TH;   // yatağın ve pencerenin kendi yüksekliği
  if (m == PHALI) { *sheen = .50f; float n = noise(mul(p, 95)), n2 = noise(mul(p, 34)); return mul(mix3(hex(0xcfc4b2), hex(0xe6ddcd), ss(.3f, .7f, n2)), .88f + .24f * n); }
  if (m == PMINDER) { *sheen = .45f; return mul(mix3(hex(0x8f7b7b), hex(0xa38f8d), noise(mul(p, 30))), .90f + .20f * noise(mul(p, 210))); }
  if (m == PTAHTA) { *spec = .10f; *gl = 14; v3 q = p.x < 0 ? tahtaYeri(p, SOL_X, .300f, -.200f, SOL_A, 1) : tahtaYeri(p, SAG_X, .278f, -.280f, SAG_A, -1);
    float damar = noise(V(q.z * 52 + 2.6f * noise(V(q.y * 6, q.z * 9, 1)), q.y * 3.2f, q.x * 20)), ince = noise(V(q.z * 190, q.y * 14, 7));
    v3 c = mix3(hex(0xd2a46c), hex(0xa97844), ss(.48f, .76f, damar)); return mul(c, .93f + .14f * ince); }
  if (m == PCERCEVE) { *spec = .22f; *gl = 26; float damar = noise(V(p.x * 6, p.y * 70 + 2 * noise(mul(p, 9)), p.z * 40)); return mix3(hex(0x3a2015), hex(0x57331f), ss(.35f, .75f, damar)); }
  if (m == PPERDE) return mul(hex(0xc9c6bd), .93f + .14f * noise(mul(p, 160)));
  *spec = .38f; *gl = 22; return hex(0x55504c);   // demir
}
