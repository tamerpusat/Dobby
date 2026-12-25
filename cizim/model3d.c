// 3B model dışa aktarımının C yüzü: çizimdeki şekil ve renk fonksiyonlarını model3d.py'ye açar. Çizimi değiştirmez.
// Elle derlemek gerekmez; model3d.py derler. "Daha gerçekçi" oranlarla (DETAYLI) üretilir.
#define DETAYLI
#define KUTUPHANE
#define WEB_ODA 1   // web odasının penceresi (pencere.h)
#include "dobby.c"

#define DISA __attribute__((visibility("default")))
enum { T_DERI, T_GIYSI, T_EV, T_PENCERE, T_ODUL };

DISA void m3_baslat(void) { kedioku(NULL); TILT = .115f; WIDE = 0; kamera(0); }

static void ortam(int kiyafet) { HOUSE = 0; CATON = 1; PENCERE = 0; OX = OY = OZ = 0; OUT = kiyafet; }
// Bir hareketin bir karesi. Dönen değer: 1 ev sahnesinde, 2 pencere tüneğinde
DISA int m3_poz(const char *an, int fr, int cnt, int kiyafet) { ortam(kiyafet); Pose P = pose(an, fr, cnt); rig(P, 0); return (HOUSE ? 1 : 0) + (PENCERE ? 2 : 0); }
// Bağlama pozu: dümdüz bakar, bacaklar ayrık, kuyruk geriye uzanmış, ağız hafif açık (dişler ve dil de modele girsin diye)
DISA void m3_bag(int kiyafet) {
  ortam(kiyafet); Pose p = stand(); p.byaw = 0; p.hyaw = 0; p.hpitch = 0; p.pupil = .5f; p.jaw = 0;
  p.paw[0].z = .098f; p.paw[1].z = -.098f; p.paw[2].z = .110f; p.paw[3].z = -.110f;
  p.tail[0] = V(-.60f, .62f, 0); p.tail[1] = V(-.80f, .66f, 0); p.tail[2] = V(-1.00f, .66f, 0); rig(p, 0);
}
DISA void m3_iskelet(float *o) {
  int k = 0;
#define V3(v) (o[k++] = (v).x, o[k++] = (v).y, o[k++] = (v).z)
  for (int i = 0; i < 6; i++) V3(G.J[i]); for (int i = 0; i < 6; i++) o[k++] = G.R[i];
  V3(G.hc); V3(G.hf); V3(G.hu); V3(G.hr);
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) V3(G.leg[i][j]);
  for (int i = 0; i < 4; i++) { V3(G.pf[i]); V3(G.pu[i]); V3(G.pl[i]); }
  for (int i = 0; i < 13; i++) V3(G.T[i]);
  V3(G.lat); V3(G.up);
  float s[] = {G.p.eye, G.p.jaw, G.p.tongue, G.p.earback, G.p.eartw, G.p.earfold, G.p.gaze, G.p.gazey, G.p.pupil, G.p.breathe, G.p.treat, G.duz, G.p.byaw, G.p.lift};
  for (int i = 0; i < 14; i++) o[k++] = s[i];
#undef V3
}

// ---- şekiller ----
// Başın göz yuvarlakları olmayan hali (dobby.c'deki headd'nin kopyası; göz yuvarlakları modelde ayrı parça)
static float headd_gozsuz(v3 p, int *m, int fine) {
  v3 q = headq(p); float az = fabsf(q.z), h, d; v3 k = V(q.x, q.y, az);
  d = ell(V(q.x + .022f, q.y - .030f, q.z), .148f, DETAY ? .120f : .128f, DETAY ? .139f : .142f);
  d = smin(d, ball(k, .038f, -.030f, .078f, .068f), .06f);
  d = smin(d, seg(q, V(.055f, .035f, 0), V(.180f, -.024f, 0), .064f, .0375f, &h), .045f);
  d = smin(d, ell(V(q.x - .125f, q.y + .052f, q.z), .070f, .040f, DETAY ? .050f : .056f), .04f);
  d = smin(d, ball(k, .169f, -.052f, .0300f, DETAY ? .0352f : .0335f), DETAY ? .017f : .022f);
  d = smin(d, ball(k, DETAY ? .080f : .086f, DETAY ? .070f : .062f, DETAY ? .060f : .056f, DETAY ? .042f : .044f), .035f);
  if (DETAY) { d = smax(d, -ball(k, .112f, -.062f, .106f, .030f), .032f); d = smin(d, ball(k, .146f, -.094f, .008f, .019f), .022f); }
  float an = G.p.jaw * .62f, cx, cy; rot(.122f, -.026f, an, &cx, &cy); v3 HJ = V(HJX, HJY, 0), C = V(HJX + cx, HJY + cy, 0);
  d = smin(d, seg(V(q.x, q.y, q.z * .82f), HJ, C, .040f, .0290f, &h), .030f * (1 - .7f * G.p.jaw));
  *m = SKIN;
  if (G.p.jaw > .03f) { float ax, ay, bx, by, ang = an * .52f; rot(.040f, .004f, ang, &ax, &ay); rot(.165f, .004f, ang, &bx, &by);
    float cav = seg(V(q.x, q.y, q.z), V(HJX + ax, HJY + ay, 0), V(HJX + bx, HJY + by, 0), .006f + .020f * G.p.jaw, .004f + .044f * G.p.jaw, &h); if (cav < .010f && -cav > d - .004f) *m = MOUTH; d = smax(d, -cav, .006f);
  }
  // (dişler ve dil modelde ayrı parça)
  d = smin(d, ell(V(q.x - .2085f, q.y + .0200f, q.z), .0135f, .0135f, .0205f), .008f);
  if (fine) { float ns = len(V((q.x - .2190f) , (q.y + .0245f) * 1.1f, (az - .0098f) * .9f)) - .0052f; d = smax(d, -ns, .003f); }
  if (DETAY && fine) d = smax(d, -seg(q, V(.2070f, -.036f, 0), V(.2010f, -.068f, 0), .0030f, .0022f, &h), .004f);
  float el = len(V(q.x - EX, q.y - EY, az - EZ)); d = smax(d, (.0490f * OR_GOZ - el), .012f);
  float u, l, a; eyeframe(q, &u, &l, &a); float ap = maxf(aperture(u, l), -a + .004f), lid = smax(el - (DETAY ? .0524f * OR_GOZ : .0518f), -ap, DETAY ? .0042f : .0035f);
  d = smin(d, lid, .016f);
  float en, ea, elx, e = eard(q, &en, &ea, &elx); d = smin(d, e, .030f);
  return d * HS;
}
// map() içindeki kedi derisi, giysisiz ve göz yuvarlaksız
static float deri(v3 p, int fine, int *mat) {
  int m = SKIN; float s = 0, t; int sg = 0; float dT = torso(p, &s, &sg), sk = dT;
  for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .18f) sk = minf(sk, b); else sk = smin(sk, legd(p, i, &t), i < 2 ? .045f : DETAY ? .088f : .065f); }
  sk = smin(sk, taild(p, &t), .03f);
  float hb = len(sub(sub(p, G.hc), mul(G.hu, .10f))) - .47f; int hm = SKIN; if (hb > .18f) sk = minf(sk, hb); else { float hd = headd_gozsuz(p, &hm, fine); if (hm == SKIN) sk = smin(sk, hd, .035f); else if (hd < sk) { sk = hd; m = hm; } }
  if (fine && m == SKIN) sk -= kirisik(p, 0);
  if (G.duz > 0) sk = smax(sk, -p.y - .004f - .09f * (1 - G.duz), .022f);
  *mat = m; return sk;
}
// Kazak modelde üç parça halinde üretilir (gövde, sağ kol ağzı, sol kol ağzı): kol dönünce kumaş yayılmasın.
// Birlikte çizimdeki kazağın aynısıdır; aşağısı woold()'un tek parçaya bölünmüş hali.
static int PARCA = 0;   // 0: çizimdeki bütün giysi; kazakta 1: gövde, 2: sağ kol, 3: sol kol; yelekte 1: oyuk açılmamış kumaş
static float woold_parca(v3 p, float dT, v3 *R, float *tk, int *trim, int fine) {
  if (dT > .30f) { *tk = 0; *trim = 0; return dT - .03f; }
  v3 yr = giysiyeri(p), r; float s = yr.x, s0 = SH0, s1 = G.S[4] + (G.S[5] - G.S[4]) * .10f, k = (s - s0) / (s1 - s0), d, th = .020f; int tr = 0;
  if (SLEEVELESS) {   // yelek: kol oyuğu açılmamış kumaş yüzeyi (ağdan oyuğun iç duvarlarını ayıklamak için)
    if (k < .055f || k > .930f) { tr = 1; th = .015f; }
    d = maxf(dT - th, maxf(s0 - s, s - s1)); *tk = k; r = yr; *R = r; float ph = atan2f(r.z, r.y), row;
    if (OUT == 1 && (k > (SADE ? .885f : .845f) || k < .085f)) tr = 1; *trim = tr; d += OUT == 2 ? .004f : .002f;
    if ((d > .06f && !fine) || SADE) return d;
    if (OUT == 2) return tr ? d - .0020f * sinf(ph * 60) : d - .0050f * noise(V(r.x * 16, r.y * 16, r.z * 16)) - .0016f * noise(V(r.x * 120, r.y * 120, r.z * 120));
    if (OUT == 4) return d - .0115f * stitch(r, ph, &row) - .0030f * noise(V(r.x * 150, r.y * 150, r.z * 150)) + .004f;
    if (tr) return d - .0022f * sinf(ph * 52) - .0040f * noise(V(r.x * 120, r.y * 120, r.z * 120)) - .001f;
    return d - .0034f * (.5f + .5f * cosf(ph * 58)) - .0040f * noise(V(r.x * 12, r.y * 12, r.z * 12));
  }
  if (PARCA == 1) {
    if (k < .055f || k > .930f) { tr = 1; th = .015f; }
    d = maxf(dT - th, maxf(s0 - s, s - s1)); *tk = k; r = yr;
  } else {
    int i = PARCA - 2; float a, b, da = seg(p, G.leg[i][0], G.leg[i][1], .080f, .052f, &a), db = seg(p, G.leg[i][1], G.leg[i][2], .050f, .034f, &b), t = da < db ? a : 1 + b;
    d = maxf(smin(da, db, .035f) - (t > 1.02f ? .012f : .018f), (t - 1.22f) * .24f); if (G.yerde) d = smax(d, (HOUSE ? .116f : .004f) - p.y, .02f);
    *tk = 2 + t / 1.22f; tr = t > 1.02f;
    v3 A = G.leg[i][0], B = G.leg[i][1]; if (t > 1) { A = G.leg[i][1]; B = G.leg[i][2]; }
    v3 D = nrm(sub(B, A)), U = nrm(cross(G.lat, D)); float h = dot(sub(p, A), D); v3 q = sub(p, mad(A, D, h)); r = V(t * .24f + 2 + i, dot(q, U), dot(q, G.lat));
  }
  *trim = tr; if (d > .06f && !fine) return d;
  *R = r; if (SADE) return d;
  if (tr) { float ph = atan2f(r.z, r.y); return d - .0024f * sinf(ph * 46) - .001f; }
  float w = worley(V(r.x * 40, r.y * 40, r.z * 40)), w1 = worley(V(r.x * 92, r.y * 92, r.z * 92)), w2 = noise(V(r.x * 190, r.y * 190, r.z * 190));
  return d - .0085f * (1 - w * w * 1.4f) - .0060f * (1 - w1 * w1 * 1.4f) - .0035f * w2 + .005f;
}
static float giysi_d(v3 p, float dT, v3 *R, float *tk, int *trim, int fine) { return PARCA ? woold_parca(p, dT, R, tk, trim, fine) : woold(p, dT, R, tk, trim, fine); }
DISA void m3_giysi_parca(int k) { PARCA = k; }
static float sekil(v3 p, int tur, int fine, int *m) {
  if (tur == T_DERI) return deri(p, fine, m);
  if (tur == T_GIYSI) { float s = 0, tk; int sg = 0, tr; v3 R; float dT = torso(p, &s, &sg); *m = WOOL; return giysi_d(p, dT, &R, &tk, &tr, fine); }
  if (tur == T_EV) return housed(p, m, fine);
  if (tur == T_ODUL) { int tp; float d = stickd(p, &tp); *m = STICK; return d; }
  return pencered(p, m, fine);
}
DISA void m3_sahne(int tur) { KUS = 0; HOUSE = tur == T_EV; PENCERE = tur == T_PENCERE; CATON = tur == T_DERI || tur == T_GIYSI; if (!CATON) { OX = OY = OZ = 0; } }
DISA void m3_uzaklik(const float *P, int n, float *D, int *M, int tur, int fine) {
#pragma omp parallel for schedule(dynamic, 512)
  for (int i = 0; i < n; i++) { int m = 0; D[i] = sekil(V(P[3 * i], P[3 * i + 1], P[3 * i + 2]), tur, fine, &m); if (M) M[i] = m; }
}
// Yüzey normali (merkezî farklar)
DISA void m3_normal(const float *P, int n, float *N, int tur, int fine, float e) {
#pragma omp parallel for schedule(dynamic, 256)
  for (int i = 0; i < n; i++) {
    v3 p = V(P[3 * i], P[3 * i + 1], P[3 * i + 2]); int m; static const float k[4][3] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}}; v3 nn = V(0, 0, 0);
    for (int j = 0; j < 4; j++) { v3 K = V(k[j][0], k[j][1], k[j][2]); nn = mad(nn, K, sekil(mad(p, K, e), tur, fine, &m)); }
    nn = nrm(nn); N[3 * i] = nn.x; N[3 * i + 1] = nn.y; N[3 * i + 2] = nn.z;
  }
}
// Kapanma gölgesi (çizimdekiyle aynı iki ölçek)
DISA void m3_golge(const float *P, const float *N, int n, float *ao) {
#pragma omp parallel for schedule(dynamic, 256)
  for (int i = 0; i < n; i++) { v3 p = V(P[3 * i], P[3 * i + 1], P[3 * i + 2]), nn = V(N[3 * i], N[3 * i + 1], N[3 * i + 2]); ao[i] = occl(p, nn) * genis_golge(p, nn); }
}

// Giysinin kol ağzı/biye ağırlıkları için: her noktanın kol boyunca yeri (0..2; 1: dirsek), sağ ve sol kol
DISA void m3_kol_boyu(const float *P, int n, float *T) {
#pragma omp parallel for schedule(dynamic, 256)
  for (int i = 0; i < n; i++) {
    v3 p = V(P[3 * i], P[3 * i + 1], P[3 * i + 2]);
    for (int j = 0; j < 2; j++) { float a, b, da = seg(p, G.leg[j][0], G.leg[j][1], .080f, .052f, &a), db = seg(p, G.leg[j][1], G.leg[j][2], .050f, .034f, &b); T[2 * i + j] = da < db ? a : 1 + b; }
  }
}

// ---- renkler (doğrusal ışık değerleri; dobby.c'deki trace() ile aynı seçimler) ----
static v3 deriRenk(v3 p, v3 *n) {
  v3 c; float spec = .1f, gl = 14, thin = 0; v3 hq = headq(p);
  if (len(hq) < .46f && hq.y > -.13f && dot(sub(p, G.J[4]), G.hu) > -.4f) { int hm; float hd = headd(p, &hm, 0), s; int sg; float dT = torso(p, &s, &sg); c = headcol(p, hq, &spec, &gl, &thin); float w = OUT == 3 ? ss(-.050f, .050f, hd - dT) : ss(-.012f, .022f, hd - dT); float s2 = 0; int b = 0; for (int i = 0; i < 4; i++) { float x; if (len(sub(p, G.lc[i])) < G.lr[i] + .1f) { float z = legd(p, i, &x); if (z < hd - .002f) b = 1; } } if (taild(p, &s2) < hd - .002f) b = 1; if (b) w = 1; if (w > 0) c = mix3(c, bodycol(p), w); }
  else c = bodycol(p);
  c = mul(c, .93f + .14f * noise(mul(p, 90)));
  c = ayrinti_renk(p, c); float cuk = 0; kirisik(p, &cuk); c = had(c, V(1 - .09f * cuk, 1 - .15f * cuk, 1 - .14f * cuk)); c = suet(p, c, n);
  if (thin > 0) c = add(c, mul(V(.17f, .045f, .026f), thin * .45f));   // kulaktan sızan kızıllık
  return c;
}
static v3 yunRenk(v3 p) {
  float s = 0, tk; int sg = 0, tr; v3 R, c; float dT = torso(p, &s, &sg); giysi_d(p, dT, &R, &tk, &tr, 1); float ph = atan2f(R.z, R.y);
  if (OUT == 1 && !tr) { float g = .5f + .5f * cosf(ph * 58); c = mix3(hex(0x857f70), hex(0xc9c4b0), g); c = mul(c, .90f + .20f * noise(mul(R, 170))); }
  else if (OUT == 4) { float row, b = stitch(R, ph, &row), q = noise(V(row * .37f + 7, ph * 2.3f + row * .21f, 3)), q2 = noise(V(row * .9f + 40, ph * 6.f, 9)); float t = q * .62f + q2 * .38f; v3 y = hex(0xe9e2d0); y = mix3(y, hex(0xbecbd8), ss(.545f, .575f, t)); y = mix3(y, hex(0x7f9cc2), ss(.625f, .655f, t)); y = mix3(y, hex(0xc3ab7e), ss(.425f, .395f, t)); y = mix3(y, hex(0x977f55), ss(.345f, .315f, t)); c = mul(y, .60f + .46f * b); c = mul(c, .88f + .24f * noise(mul(R, 260))); }
  else if (OUT == 2 && !tr) { c = mix3(hex(0x43432f), hex(0x595841), noise(mul(R, 14))); c = mul(c, .88f + .24f * noise(mul(R, 220))); }
  else if (OUT == 1) c = mul(hex(0x1b1a1d), .75f + .7f * noise(mul(R, 130)));
  else if (tr == 2) { float a = PI - fabsf(ph), k = tk; c = mul(hex(0x18161a), .8f + .5f * (.5f + .5f * sinf(R.x * 330))); for (int i = 0; i < 3; i++) { float bk2 = .16f + .19f * i, q = sqrtf((k - bk2) * (k - bk2) * .30f + a * a * .020f); if (q < .0135f) c = q > .0105f ? hex(0x9c7f52) : fabsf(q - .004f) < .0013f ? hex(0x6b5330) : hex(0xe4cfa2); } }
  else if (tr) { c = hex(0x18161a); c = mul(c, OUT == 2 && tk > .055f && tk < .93f ? 1.05f : .8f + .6f * (.5f + .5f * sinf(ph * 46))); }
  else { c = wool(tk, tk < 2 ? ph : ph * 1.0f, R); float w = worley(V(R.x * 40, R.y * 40, R.z * 40)), w1 = worley(V(R.x * 92, R.y * 92, R.z * 92)); c = mul(c, (1.14f - .42f * w) * (1.12f - .50f * w1)); c = mul(c, .84f + .32f * noise(mul(R, 210))); c = add(c, V(.006f, .006f, .007f)); }
  return c;
}
// G.p'nin renge bakan alanlarını geçici olarak değiştirir (kapalı ağız çizgisi, kapalı göz kapağı için)
DISA void m3_renk_ayari(float eye, float jaw) { if (eye >= 0) G.p.eye = eye; if (jaw >= 0) G.p.jaw = jaw; }
// M: her noktanın malzemesi (m3_uzaklik'tan). N: girişte yüzey normali, çıkışta derinin pürtüklü normali
DISA void m3_renk(const float *P, const int *M, float *N, int n, float *rgb, int tur) {
#pragma omp parallel for schedule(dynamic, 128)
  for (int i = 0; i < n; i++) {
    v3 p = V(P[3 * i], P[3 * i + 1], P[3 * i + 2]), nn = V(N[3 * i], N[3 * i + 1], N[3 * i + 2]), c; int m = M ? M[i] : SKIN; float spec = 0, gl = 0, sheen = 0;
    if (tur == T_GIYSI) c = yunRenk(p);
    else if (tur == T_EV) { c = housecol(p, m, &sheen);   // evin içi çizimdeki gibi derine doğru kararır (renge işlenir)
      if (p.z < .32f && m != WALL && m != ROOF && m != DONUT && m != CUSH && m != PELUS) { float k = ss(-.24f, .30f, p.z); c = mul(c, mixf(.04f, 1, k * k)); } }
    else if (tur == T_ODUL) { int tp; stickd(p, &tp); c = tp == 1 ? hex(0xe9c98f) : tp == 2 ? hex(0xf2ede2) : tp == 3 ? hex(0xd9825a) : hex(0x5aa3a8); }
    else if (tur == T_PENCERE) c = m == PMANZARA ? mul(manzara(manzaraKoord(p).x, manzaraKoord(p).y), 1.30f) : pencereRenk(p, m, &spec, &gl, &sheen);
    else if (m == MOUTH) c = hex(0x5a2a28);
    else if (m == TOOTH) c = hex(0xf6efe2);
    else if (m == EYE) c = goz_detay(p);
    else c = deriRenk(p, &nn);
    rgb[3 * i] = c.x; rgb[3 * i + 1] = c.y; rgb[3 * i + 2] = c.z; N[3 * i] = nn.x; N[3 * i + 1] = nn.y; N[3 * i + 2] = nn.z;
  }
}

// ---- kemiklere uzaklık (deri ağırlıkları için) ----
// sıra: 0-4 gövde parçaları, 5 kafatası/yüz, 6 alt çene, 7 dil, 8 sağ kulak, 9 sol kulak,
// 10-25 bacaklar (ön sağ, ön sol, arka sağ, arka sol; her birinde üst, alt, bilek, pati), 26-37 kuyruk
enum { KU_SAY = 38 };
static float basCekirdek(v3 q, float az) {
  float h, d; v3 k = V(q.x, q.y, az);
  d = ell(V(q.x + .022f, q.y - .030f, q.z), .148f, .120f, .139f);
  d = smin(d, ball(k, .038f, -.030f, .078f, .068f), .06f);
  d = smin(d, seg(q, V(.055f, .035f, 0), V(.180f, -.024f, 0), .064f, .0375f, &h), .045f);
  d = smin(d, ell(V(q.x - .125f, q.y + .052f, q.z), .070f, .040f, .050f), .04f);
  d = smin(d, ball(k, .169f, -.052f, .0300f, .0352f), .017f);
  d = smin(d, ball(k, .080f, .070f, .060f, .042f), .035f);
  d = smin(d, ell(V(q.x - .2085f, q.y + .0200f, q.z), .0135f, .0135f, .0205f), .008f);
  return d * HS;
}
DISA void m3_kemik_uzaklik(const float *P, int n, float *D) {
#pragma omp parallel for schedule(dynamic, 256)
  for (int i = 0; i < n; i++) {
    v3 p = V(P[3 * i], P[3 * i + 1], P[3 * i + 2]); float *o = D + KU_SAY * i, h;
    for (int j = 0; j < 5; j++) o[j] = seg(p, G.J[j], G.J[j + 1], G.R[j], G.R[j + 1], &h);
    v3 q = headq(p); float az = fabsf(q.z); o[5] = basCekirdek(q, az);
    float an = G.p.jaw * .62f, cx, cy; rot(.122f, -.026f, an, &cx, &cy); v3 HJ = V(HJX, HJY, 0), C = V(HJX + cx, HJY + cy, 0);
    float cene = seg(V(q.x, q.y, q.z * .82f), HJ, C, .040f, .0290f, &h);
    float dis = seg(V(q.x, q.y, az), V(C.x - .002f, C.y + .020f, .0175f), V(C.x + .002f, C.y + .042f, .0175f), .0055f, .0012f, &h);
    o[6] = minf(cene, dis) * HS;
    v3 a = V(HJX + .05f, mixf(HJY, C.y, .5f), 0), b = V(C.x - .012f, C.y + .020f, 0); o[7] = seg(V(q.x, q.y, q.z * .72f), a, b, .014f, .0135f, &h) * HS;
    float en, ea, elx, e = eard(q, &en, &ea, &elx) * HS; o[8] = q.z >= 0 ? e : 9; o[9] = q.z < 0 ? e : 9;
    for (int j = 0; j < 4; j++) {
      const v3 *L = G.leg[j]; v3 top = mad(mad(L[3], G.pu[j], .034f), G.pf[j], -.004f); float *ol = o + 10 + 4 * j, t;
      if (j < 2) { ol[0] = seg(p, L[0], L[1], .080f * OR_BACAK, .047f * OR_BACAK, &t); ol[1] = seg(p, L[1], L[2], .046f * OR_BACAK, .0320f * OR_BACAK, &t); ol[2] = seg(p, L[2], top, .0320f * OR_BACAK, .0300f * OR_BACAK, &t); }
      else { ol[0] = seg(p, L[0], L[1], .128f * OR_BUT, .064f * OR_BUT, &t); ol[1] = seg(p, L[1], L[2], .060f * OR_BUT, .0345f * OR_BUT, &t); ol[2] = seg(p, L[2], top, .0350f * OR_BUT, .0300f * OR_BUT, &t); }
      ol[3] = pawd(p, j);
    }
    for (int j = 0; j < 12; j++) o[26 + j] = seg(p, G.T[j], G.T[j + 1], mixf(.040f, .0125f, powf(j / 12.f, .7f)) * OR_KUYRUK, mixf(.040f, .0125f, powf((j + 1) / 12.f, .7f)) * OR_KUYRUK, &h);
  }
}
