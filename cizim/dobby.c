// Dobby: a 3D cat of distance fields, ray marched to frames with an alpha channel
#include "cat.h"
enum { SKIN, WOOL, EYE, MOUTH, TOOTH, WALL, ROOF, DONUT, CUSH, INSIDE, STICK, PELUS, PCERCEVE, PTAHTA, PHALI, PMINDER, PDEMIR, PPERDE, PMANZARA, CGOVDE, CLED, CDUGME, PKALORIFER, PASKI };
static Rig G; static int HOUSE = 0, CATON = 1, SADE = 0, PENCERE = 0, CIHAZ = 0; static float CIHAZFAZ = 0;
#define CIHAZY .118f   // sıcak cihazın üstü (cihaz.h)
static __thread int ISIKTA = 0;   // ISIKTA: gölge hesaplanırken pencerenin kaba sınırları kullanılmaz   // SADE: pixel art için pürüzsüz yüzeyler
#ifdef DETAYLI
enum { DETAY = 1 };   // daha gerçekçi görünüm (detay.h); oranları cat.h'de
#else
enum { DETAY = 0 };
#endif
static __thread int SON_M;   // son vurulan malzeme
static float OX = 0, OY = 0, OZ = 0;
static v3 cR, cU, cD;   // the camera
// ---- whose cat: Dobby, if nothing is said ----
enum { DOBBY, DUZ, TEKIR, SMOKIN, UCRENK, SIYAM };
static struct { int tuy, desen; float kulak; v3 k1, k2, k3, goz, burun; } KD = {0, DOBBY, 1, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
static void kedioku(const char *t) {   // "tuy=1 desen=2 kulak=.75 k1=8a7f78 k2=ffffff k3=c07a3a goz=7fae5a burun=d9958c"
  if (!t) return; const char *a; unsigned u; float f; int i;
  if ((a = strstr(t, "tuy=")) && sscanf(a + 4, "%d", &i) == 1) KD.tuy = i; if ((a = strstr(t, "desen=")) && sscanf(a + 6, "%d", &i) == 1) KD.desen = i; if ((a = strstr(t, "kulak=")) && sscanf(a + 6, "%f", &f) == 1) KD.kulak = f;
  v3 *c[] = {&KD.k1, &KD.k2, &KD.k3, &KD.goz, &KD.burun}; const char *ad[] = {"k1=", "k2=", "k3=", "goz=", "burun="}; for (i = 0; i < 5; i++) if ((a = strstr(t, ad[i])) && sscanf(a + strlen(ad[i]), "%6x", &u) == 1) *c[i] = hex(u);
}

INL float seg(v3 p, v3 a, v3 b, float r1, float r2, float *h) { v3 pa = sub(p, a), ba = sub(b, a); float t = sat(dot(pa, ba) / (dot(ba, ba) + 1e-9f)); *h = t; return len(mad(pa, ba, -t)) - mixf(r1, r2, t * t * (3 - 2 * t)); }
INL float ell(v3 p, float rx, float ry, float rz) { float k0 = len(V(p.x / rx, p.y / ry, p.z / rz)), k1 = len(V(p.x / (rx * rx), p.y / (ry * ry), p.z / (rz * rz))); return k0 * (k0 - 1) / (k1 + 1e-9f); }
INL float ball(v3 p, float x, float y, float z, float r) { return len(V(p.x - x, p.y - y, p.z - z)) - r; }

// ---- body ----
static float torso(v3 p, float *s, int *sg) { float d = 9, best = 9; for (int i = 0; i < 5; i++) { float h, k = seg(p, G.J[i], G.J[i + 1], G.R[i], G.R[i + 1], &h); if (k < best) { best = k; *s = mixf(G.S[i], G.S[i + 1], h); *sg = i; } d = smin(d, k, .07f); } return d; }
static v3 torsoRest(v3 p, float s, int i) { v3 a = G.J[i], d = nrm(sub(G.J[i + 1], a)), u = nrm(cross(G.lat, d)); float h = dot(sub(p, a), d); v3 q = sub(p, mad(a, d, h)); return V(s, dot(q, u), dot(q, G.lat)); }
// giysinin koordinatı: gövde boyunca (x) ve çevresinde (y, z). Düzlemler arasında kaldığı yere göre bulunur, omurga bükülünce de süreklidir
static v3 giysiyeri(v3 p) {
  float best = 1e9f, s = 0; v3 q = V(0, 0, 0), t = G.CT[0]; float a = dot(sub(p, G.C[0]), G.CT[0]);
  for (int i = 0; i < 15; i++) { float b = dot(sub(p, G.C[i + 1]), G.CT[i + 1]); int ic = (a >= 0 || i == 0) && (b < 0 || i == 14); if (ic) { float f = a / (a - b + 1e-9f); if (i == 0 && a < 0) f = a / len(sub(G.C[1], G.C[0])); if (i == 14 && b >= 0) f = 1 + b / len(sub(G.C[15], G.C[14])); v3 w = sub(p, mix3(G.C[i], G.C[i + 1], f)); float d = dot(w, w); if (d < best) { best = d; s = mixf(G.CS[i], G.CS[i + 1], f); q = w; t = nrm(mix3(G.CT[i], G.CT[i + 1], sat(f))); } } a = b; }
  if (best > 1e8f) { int k = 0; for (int i = 0; i < 16; i++) { v3 w = sub(p, G.C[i]); float d = dot(w, w); if (d < best) { best = d; k = i; q = w; } } s = G.CS[k]; t = G.CT[k]; }
  v3 u = nrm(cross(G.lat, t)); return V(s, dot(q, u), dot(q, G.lat));
}
static float pawd(v3 p, int i) {
  v3 w = sub(p, G.leg[i][3]); v3 q = V(dot(w, G.pf[i]), dot(w, G.pu[i]), dot(w, G.pl[i])); float d = ell(V(q.x - .004f, q.y - .030f, q.z), .048f, .029f, .036f), h;
  for (int j = 0; j < 4; j++) { float z = (j - 1.5f) * .0215f, x = (j == 1 || j == 2) ? .070f : .058f; d = smin(d, seg(q, V(.016f, .036f, z * .85f), V(x, .0165f, z * 1.1f), .0135f, .0150f, &h), .007f); if (DETAY) d = smin(d, seg(q, V(x + .007f, .0145f, z * 1.13f), V(x + .0165f, .0070f, z * 1.16f), .0036f, .0006f, &h), .002f); }
  return d;
}
static float legd(v3 p, int i, float *t) {   // t: 0..1 upper, 1..2 lower, 2..3 foot
  float a, b, c, da, db, dc; const v3 *L = G.leg[i]; v3 top = mad(mad(L[3], G.pu[i], .034f), G.pf[i], -.004f);
  if (i < 2) { da = seg(p, L[0], L[1], .080f * OR_BACAK, .047f * OR_BACAK, &a); db = seg(p, L[1], L[2], .046f * OR_BACAK, .0320f * OR_BACAK, &b); dc = seg(p, L[2], top, .0320f * OR_BACAK, .0300f * OR_BACAK, &c); }
  else { da = seg(p, L[0], L[1], .128f * OR_BUT, .064f * OR_BUT, &a); db = seg(p, L[1], L[2], .060f * OR_BUT, .0345f * OR_BUT, &b); dc = seg(p, L[2], top, .0350f * OR_BUT, .0300f * OR_BUT, &c); }
  *t = da < db ? (da < dc ? a : 2 + c) : db < dc ? 1 + b : 2 + c;
  return smin(smin(smin(da, db, i < 2 ? .035f : .05f), dc, .02f), pawd(p, i), .018f);
}
static float taild(v3 p, float *t) { float b = len(sub(p, G.tc)) - G.trr; if (b > .18f) { *t = 0; return b; } float d = 9, best = 9, h; for (int i = 0; i < 12; i++) { float k = seg(p, G.T[i], G.T[i + 1], mixf(.040f, .0125f, powf(i / 12.f, .7f)) * OR_KUYRUK, mixf(.040f, .0125f, powf((i + 1) / 12.f, .7f)) * OR_KUYRUK, &h); if (k < best) { best = k; *t = (i + h) / 12; } } return best; }

// ---- head, in its own frame: x forward, y up, z to the cat's right ----
#define EX .0950f
#define EY .0170f
#define EZ .0715f
INL v3 headq(v3 p) { v3 w = sub(p, G.hc); return V(dot(w, G.hf) / HS, dot(w, G.hu) / HS, dot(w, G.hr) / HS); }
static float TILT = .20f, WIDE = 0;   // for a softer look
static void eyeframe(v3 q, float *u, float *l, float *a) { float s = q.z < 0 ? -1 : 1; v3 n = V(q.x - EX, q.y - EY, q.z * s - EZ); *a = n.x * .850f + n.y * .03f + n.z * .526f; *l = -n.x * .526f + n.z * .850f; *u = n.y - TILT * *l; }
static float aperture(float u, float l) { float o = G.p.eye, w = 1 - (l / .0480f) * (l / .0480f); float H1 = ((WIDE ? .0262f : .0245f) + (WIDE ? .01f : .10f) * l) * o * maxf(w, 0) - .0040f * (1 - o) * w, H2 = .0245f * maxf(w, 0) * minf(1, o * 1.1f) + .004f * (1 - o) * w; if (DETAY) { float k = l / (.047f * OR_GOZ), w2 = maxf(1 - k * k, 0); H1 = (.0262f + .0050f * k) * OR_GOZ * o * powf(w2, .55f) - .0040f * (1 - o) * w2; H2 = .0262f * OR_GOZ * w2 * minf(1, o * 1.1f) + .004f * (1 - o) * w2; return maxf(maxf(u - H1, -u - H2), fabsf(l) - .047f * OR_GOZ); }   // ağır, düz üst kapak
  return maxf(maxf(u - H1, -u - H2), fabsf(l) - .047f); }
static float eard(v3 q, float *n_, float *a_, float *l_) {
  float s = q.z < 0 ? -1 : 1, bk = sat(G.p.earback + (s > 0 ? G.p.eartw : 0)); v3 A = nrm(mix3(DETAY ? V(-.14f, .72f, .70f) : V(-.10f, .78f, .66f), V(-.50f, .38f, .85f), bk)), N = mix3(V(.84f, -.05f, .40f), V(.45f, -.45f, .70f), bk); { float kf = sat(G.p.earfold); A = nrm(mix3(A, V(-.90f, .34f, .22f), kf)); N = mix3(N, V(.25f, .30f, .92f), kf); } N = nrm(mad(N, A, -dot(N, A))); v3 L = cross(A, N);
  v3 e = V(q.x + .018f, q.y - .078f, q.z * s - .092f); float a = dot(e, A), n = dot(e, N), l = dot(e, L); const float h = .262f * KD.kulak * OR_KULAK; float t = a / h;
  float W = t >= 1 ? 0 : .094f * OR_KULAKEN * (.35f + .65f * KD.kulak) * powf(sinf(PI * (.30f + .70f * maxf(t, -.35f))), .62f) * (1 - .10f * t); float r = l / .1f;
  float n0 = -.034f + .070f * r * r * (1 - .25f * t) - .02f * t, th = .0065f + .012f * (1 - sat(t * 2.2f)); if (DETAY) th *= .82f; *n_ = n - n0; *a_ = t; *l_ = l / (W + .001f);
  return smax(smax(fabsf(n - n0) - th, fabsf(l) - W, .012f), maxf(-a - .05f, a - h), .008f) * .60f;
}
INL void rot(float x, float y, float an, float *X, float *Y) { float c = cosf(an), s = sinf(an); *X = x * c + y * s; *Y = -x * s + y * c; }
#define HJX .030f
#define HJY -.066f
static float headd(v3 p, int *m, int fine) {
  v3 q = headq(p); float az = fabsf(q.z), h, d; v3 k = V(q.x, q.y, az);
  d = ell(V(q.x + .022f, q.y - .030f, q.z), .148f, DETAY ? .120f : .128f, DETAY ? .139f : .142f);
  d = smin(d, ball(k, .038f, -.030f, .078f, .068f), .06f);                              // cheekbones
  d = smin(d, seg(q, V(.055f, .035f, 0), V(.180f, -.024f, 0), .064f, .0375f, &h), .045f);  // bridge of the nose
  d = smin(d, ell(V(q.x - .125f, q.y + .052f, q.z), .070f, .040f, DETAY ? .050f : .056f), .04f);
  d = smin(d, ball(k, .169f, -.052f, .0300f, DETAY ? .0352f : .0335f), DETAY ? .017f : .022f);                             // whisker pads
  d = smin(d, ball(k, DETAY ? .080f : .086f, DETAY ? .070f : .062f, DETAY ? .060f : .056f, DETAY ? .042f : .044f), .035f);   // brows
  if (DETAY) { d = smax(d, -ball(k, .112f, -.062f, .106f, .030f), .032f); d = smin(d, ball(k, .146f, -.094f, .008f, .019f), .022f); }   // yanak çukuru, çene ucu
  float an = G.p.jaw * .62f, cx, cy; rot(.122f, -.026f, an, &cx, &cy); v3 HJ = V(HJX, HJY, 0), C = V(HJX + cx, HJY + cy, 0);
  d = smin(d, seg(V(q.x, q.y, q.z * .82f), HJ, C, .040f, .0290f, &h), .030f * (1 - .7f * G.p.jaw));
  *m = SKIN;
  if (G.p.jaw > .03f) { float ax, ay, bx, by, ang = an * .52f; rot(.040f, .004f, ang, &ax, &ay); rot(.165f, .004f, ang, &bx, &by);
    float cav = seg(V(q.x, q.y, q.z), V(HJX + ax, HJY + ay, 0), V(HJX + bx, HJY + by, 0), .006f + .020f * G.p.jaw, .004f + .044f * G.p.jaw, &h); if (cav < .010f && -cav > d - .004f) *m = MOUTH; d = smax(d, -cav, .006f);
    float f = minf(seg(k, V(.166f, -.066f, .0225f), V(.170f, -.066f - .034f * sat(G.p.jaw * 3), .0215f), .0065f, .0012f, &h), seg(k, V(C.x - .002f, C.y + .020f, .0175f), V(C.x + .002f, C.y + .020f + .022f * sat(G.p.jaw * 3), .0175f), .0055f, .0012f, &h)); if (G.p.jaw > .2f && f < d) { d = f; *m = TOOTH; } }
  if (G.p.tongue > .01f || G.p.jaw > .05f) { float t = G.p.tongue; v3 a = V(HJX + .05f, mixf(HJY, C.y, .5f), 0), b = V(mixf(C.x - .012f, .212f, t), mixf(C.y + .020f, -.086f - .030f * t, t), 0); float g = seg(V(q.x, (q.y) , q.z * .72f), a, b, .014f, .0135f, &h); if (t > .3f) g = minf(g, seg(V(q.x, q.y, q.z * .72f), b, V(b.x + .008f, b.y - .020f * t, 0), .0135f, .012f, &h)); if (g < d) { d = g; *m = MOUTH; } }
  d = smin(d, ell(V(q.x - .2085f, q.y + .0200f, q.z), .0135f, .0135f, .0205f), .008f);   // nose leather
  if (fine) { float ns = len(V((q.x - .2190f) , (q.y + .0245f) * 1.1f, (az - .0098f) * .9f)) - .0052f; d = smax(d, -ns, .003f); }
  if (DETAY && fine) d = smax(d, -seg(q, V(.2070f, -.036f, 0), V(.2010f, -.068f, 0), .0030f, .0022f, &h), .004f);   // burundan dudağa oluk
  float el = len(V(q.x - EX, q.y - EY, az - EZ)); d = smax(d, (.0490f * OR_GOZ - el), .012f);
  float u, l, a; eyeframe(q, &u, &l, &a); float ap = maxf(aperture(u, l), -a + .004f), lid = smax(el - (DETAY ? .0524f * OR_GOZ : .0518f), -ap, DETAY ? .0042f : .0035f);
  d = smin(d, lid, .016f);
  float en, ea, elx, e = eard(q, &en, &ea, &elx); d = smin(d, e, .030f);
  float eb = el - .0482f * OR_GOZ; if (eb < d && *m != TOOTH) { d = eb; *m = EYE; }
  return d * HS;
}
// folds of skin, only in the normals: kept out of the outline
static float wrinkles(v3 p) {
  v3 q = headq(p); float r = 0, az = fabsf(q.z);
  if (len(q) < .30f) {
    float m = ss(.050f, .085f, q.y) * (1 - ss(.090f, .125f, az)) * ss(-.12f, -.02f, q.x) * (1 - ss(.115f, .140f, q.x)); float w = noise(V(q.x * 34, q.y * 34, q.z * 16)) * 5.5f + noise(mul(q, 60)) * 1.4f;
    r += m * .0052f * (.5f + .5f * sinf(q.z * 150 + w)) * (.5f + noise(V(q.x * 46 + 7, q.y * 46, q.z * 22)) * 1.1f);
    float e = len(V(q.x - EX, q.y - EY, az - EZ)); float u = q.y - EY; r += .0007f * sinf(e * 420 + noise(mul(q, 40)) * 3) * ss(.058f, .066f, e) * (1 - ss(.085f, .105f, e)) * (1 - ss(-.03f, .0f, u)) * ss(.05f, .08f, az);
    float c = az - .095f; r += .0007f * sinf((q.x * 1.1f - q.y) * 230 + noise(mul(q, 26)) * 5) * ss(-.02f, .02f, c) * (1 - ss(-.02f, .03f, q.y)) * ss(-.12f, -.07f, q.y);
    r += .0004f * noise(mul(q, 420));
  }
  float s = 0; int sg = 0; float d = torso(p, &s, &sg); v3 R = torsoRest(p, s, sg);
  if (d < .06f) {
    float L = G.S[5], nk = ss(G.S[4] - .02f, G.S[4] + .05f, s) * (1 - ss(L - .03f, L, s)); r += nk * .0042f * (.5f + .5f * sinf(s * 175 + noise(V(R.x * 20, R.y * 12, R.z * 12)) * 6));
    r += .0030f * ss(.25f, .0f, s / L) * ss(.35f, .7f, noise(V(R.x * 9, R.y * 9, R.z * 9 + 5))) * (.5f + .5f * sinf((R.x * 1.6f + R.y) * 105 + noise(mul(R, 14)) * 6));
  }
  for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .05f) continue; float t, k = legd(p, i, &t); if (k > .03f) continue; float j = fabsf(t - 1); float un = ss(.40f, .75f, noise(mul(p, 17))); r += .0026f * un * (1 - ss(.05f, .30f, j)) * (.5f + .5f * sinf(t * 52 + noise(mul(p, 30)) * 6)); j = fabsf(t - 2.0f); r += .0012f * un * (1 - ss(.05f, .25f, j)) * (.5f + .5f * sinf(t * 66 + noise(mul(p, 40)) * 5)); }
  return r;
}
// ---- the pullover, and what else he wore: 0 his colourful fleece, 1 pale ribbed vest with thick black knitted edges, 2 olive vest, 3 nothing, 4 the one that was knitted for him by hand ----
static int OUT = 0;
#define SLEEVELESS (OUT == 1 || OUT == 2 || OUT == 4)
static float stitch(v3 r, float ph, float *row) { float u = (r.x - .9f * sqrtf(r.y * r.y + r.z * r.z)) / .0180f, v = ph * 7.2f; *row = floorf(u); v += fmodf(fabsf(*row), 2) * .5f; float a = (u - *row) - .5f, b = v - floorf(v) - .5f; return sat(1 - 2.4f * a * a - 1.5f * b * b); }   // one round bump of thick yarn
#define SH0 .105f
static float woold(v3 p, float dT, v3 *R, float *tk, int *trim, int fine) {   // tk: 0..1 from hem to collar, 2.. sleeves
  if (OUT == 3) return 9; if (dT > .30f) { *tk = 0; *trim = 0; return dT - .03f; }   // uzakta desene bakmaya gerek yok
  v3 yr = giysiyeri(p); float s = yr.x;
  float s0 = SH0, s1 = G.S[4] + (G.S[5] - G.S[4]) * .10f, L = s1 - s0, k = (s - s0) / L; float th = .020f; int tr = 0;
  if (k < .055f || k > .930f) { tr = 1; th = .015f; }
  float d = maxf(dT - th, maxf(s0 - s, s - s1)); *tk = k; int who = -1; float bt = 0;
  float sl = 9, arm = 9;
  for (int i = 0; i < 2; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .18f) { if (!SLEEVELESS) sl = minf(sl, b); continue; } float a, c, da = seg(p, G.leg[i][0], G.leg[i][1], .080f, .052f, &a), db = seg(p, G.leg[i][1], G.leg[i][2], .050f, .034f, &c); if (SLEEVELESS) { arm = minf(arm, smin(da, db, .035f)); continue; } float t = da < db ? a : 1 + c; float e = maxf(smin(da, db, .035f) - (t > 1.02f ? .012f : .018f), (t - 1.22f) * .24f); if (G.yerde) e = smax(e, (HOUSE ? .116f : CIHAZ ? OY + .004f : .004f) - p.y, .02f); if (e < sl) { sl = e; who = i; bt = t; } }
  if (SLEEVELESS) {
    float w = OUT == 1 ? (SADE ? .054f : .070f) : OUT == 2 ? .040f : .056f, up = OUT == 2 ? 0 : ss(w, w - .012f, arm) * .004f; d = maxf(d + (OUT == 2 ? .004f : .002f) - up, (OUT == 2 ? .016f : .004f) - arm); int ah = arm < w; if (ah) tr = 1; if (OUT == 1 && (k > (SADE ? .885f : .845f) || k < .085f)) tr = 1; *trim = tr; if (d > .06f && !fine) return d;
    v3 r = yr; *R = r; if (SADE) return OUT == 2 ? d : maxf(d, .035f - arm); float ph = atan2f(r.z, r.y), row;
    if (OUT == 2) return ah && tr ? d - .0012f : tr ? d - .0020f * sinf(ph * 60) : d - .0050f * noise(V(r.x * 16, r.y * 16, r.z * 16)) - .0016f * noise(V(r.x * 120, r.y * 120, r.z * 120));
    if (OUT == 4) return maxf(d - .0115f * stitch(r, ph, &row) - .0030f * noise(V(r.x * 150, r.y * 150, r.z * 150)) + .004f, .034f - arm);
    if (tr) { float g = ah ? sinf(arm * 420) * .4f + sinf(r.x * 190 + ph * 14) * .6f : sinf(ph * 52); return maxf(d - .0022f * g - .0040f * noise(V(r.x * 120, r.y * 120, r.z * 120)) - .001f, .036f - arm); }
    return d - .0034f * (.5f + .5f * cosf(ph * 58)) - .0040f * noise(V(r.x * 12, r.y * 12, r.z * 12));
  }
  if (who >= 0 && sl < d) { *tk = 2 + bt / 1.22f; tr = bt > 1.02f; }
  d = smin(d, sl, .055f); *trim = tr;
  if (d > .06f && !fine) return d;
  v3 r; if (*tk < 2) r = yr; else { v3 A = G.leg[who][0], B = G.leg[who][1]; if (bt > 1) { A = G.leg[who][1]; B = G.leg[who][2]; } v3 D = nrm(sub(B, A)), U = nrm(cross(G.lat, D)); float h = dot(sub(p, A), D); v3 q = sub(p, mad(A, D, h)); r = V(bt * .24f + 2 + who, dot(q, U), dot(q, G.lat)); }
  *R = r; if (SADE) return d;
  if (tr) { float ph = atan2f(r.z, r.y); return d - .0024f * sinf(ph * 46) - .001f; }
  float w = worley(V(r.x * 40, r.y * 40, r.z * 40)), w1 = worley(V(r.x * 92, r.y * 92, r.z * 92)), w2 = noise(V(r.x * 190, r.y * 190, r.z * 190));
  return d - .0085f * (1 - w * w * 1.4f) - .0060f * (1 - w1 * w1 * 1.4f) - .0035f * w2 + .005f;
}
// ---- the house, x to the right, z to the front ----
#define DX -.47f
#define DY .420f
static float poly(float x, float y, float *ti) { static const float P[5][2] = {{-1.16f, .70f}, {-.50f, 1.36f}, {.16f, .82f}, {.70f, 1.22f}, {1.14f, .92f}}; float d = 9, t = 0; for (int i = 0; i < 4; i++) { float ax = P[i][0], ay = P[i][1], bx = P[i + 1][0] - ax, by = P[i + 1][1] - ay, h = sat(((x - ax) * bx + (y - ay) * by) / (bx * bx + by * by)), dx = x - ax - bx * h, dy = y - ay - by * h, k = sqrtf(dx * dx + dy * dy); if (k < d) { d = k; t = i + h; } } *ti = t; return d; }
static float rbox2(float x, float y, float hx, float hy, float r) { float a = fabsf(x) - hx + r, b = fabsf(y) - hy + r; float ax = maxf(a, 0), ay = maxf(b, 0); return minf(maxf(a, b), 0) + sqrtf(ax * ax + ay * ay) - r; }
#include "ad.h"
#include "pencere.h"
#include "cihaz.h"
static float housed(v3 p, int *m, int fine) {
  float x = p.x, y = p.y, z = p.z, h; *m = WALL;
  float wa = maxf(maxf(-1.02f - x, x - .14f), maxf((y - 1.33f + fabsf(x + .50f) * .98f) * .714f, -y)), wb = maxf(maxf(.05f - x, x - 1.06f), maxf((y - 1.17f + fabsf(x - .70f) * .72f) * .81f, -y));
  float bul = .035f * (1 - ss(.0f, 1.0f, fabsf(x + .45f))); float dA = smax(wa, fabsf(z + .08f) - .42f - bul, .07f), dB = smax(wb, fabsf(z + .11f) - .40f, .08f), d = smin(dA, dB, .03f);
  float hole = rbox2(x - DX, y - DY, .362f, .350f, .26f); float in = minf(smax(hole, fabsf(z - .3f) - .30f, .03f), smax(rbox2(x - DX - .03f, y - .435f, .53f, .360f, .12f), fabsf(z + .06f) - .30f, .03f));   /* kapı ve arkasındaki oda */ if (-in > d) *m = INSIDE; d = smax(d, -in, .015f);
  float bed = smax(maxf(fabsf(x - DX - .03f) - .50f, y - .115f + .02f * cosf((x - DX) * 6)), fabsf(z) - .30f, .06f); if (in < .06f && bed < .1f) { float w = bed < .04f ? worley(mul(p, 26)) : 1; bed -= .012f * (1 - w); if (bed < d) { d = bed; *m = CUSH + 100; } }
  float ti, r = poly(x, y, &ti), zz = maxf(fabsf(z + .03f) - .47f, 0), rf = sqrtf(r * r + zz * zz) - .088f, pom = ball(p, -.56f, 1.45f, -.10f, .125f); rf = smin(rf, pom, .05f);
  if (rf < .08f && !SADE) { float w = worley(V(x * 17, y * 17, z * 17)), w1 = worley(V(x * 42, y * 42, z * 42)), n = noise(mul(p, 110)); rf -= .026f * (1 - w * w * 1.2f) + .017f * (1 - w1 * w1 * 1.4f) + .009f * n - .012f; } if (rf < d) { d = rf; *m = ROOF; }
  float ring = fabsf(rbox2(x - DX, y - DY, .422f, .402f, .300f)), dn = sqrtf(ring * ring + (z - .385f) * (z - .385f)) - .078f; float cord = minf(fabsf(y - .57f), fabsf(y - .415f)); int side = fabsf(x - DX) > .20f; if (side) dn += .016f * (1 - ss(.0f, .022f, cord));
  if (dn < .06f && !SADE) { if (!(side && cord < .013f)) { float w = worley(V(x * 30, y * 30, z * 30)), w1 = worley(V(x * 78, y * 78, z * 78)); dn -= .009f * (1 - w * w * 1.3f) + .007f * (1 - w1 * w1 * 1.4f) + .005f * noise(mul(p, 170)) - .005f; } } if (dn < d) { d = dn; *m = DONUT; }
  float a1 = seg(p, V(-.975f, .87f, .33f), V(-.880f, .73f, .37f), .110f, .108f, &h), a2 = seg(p, V(.060f, .845f, .33f), V(-.055f, .73f, .38f), .098f, .096f, &h), c = minf(a1, a2); if (c < d) { d = c; *m = CUSH; }
  { float pl = pelus(p); if (pl < d) { d = pl; *m = PELUS; } }
  (void)fine; return d;
}
static float stickd(v3 p, int *tip) {   // his treat: a soft sachet with cream at its mouth
  v3 b = mad(mad(mad(G.hc, G.hf, .236f * HS), G.hu, -.112f * HS), cU, -.004f); float sd = G.mirror ? -1 : 1; v3 ax = nrm(add(add(mul(cU, -.86f), mul(cR, .46f * sd)), mul(cD, -.25f))), nr = nrm(mad(mul(cD, -1), ax, -dot(mul(cD, -1), ax))), sdv = cross(ax, nr); v3 w = sub(p, b);
  float a = dot(w, ax), l = dot(w, sdv), n = dot(w, nr), wd = .013f + .040f * ss(.045f, .105f, a), th = .013f - .004f * ss(.25f, .33f, a) + .010f * ss(.05f, .12f, a) * (1 - ss(.2f, .33f, a)); float q = maxf(maxf(fabsf(l) - wd + .008f, fabsf(n) - th + .008f), maxf(.030f - a, a - .335f)); float o = maxf(q, 0); (void)o;
  float cream = len(V(a - .018f, l, n)) - .0185f - .003f * noise(mul(p, 70)); *tip = cream < q - .008f; if (*tip) return cream; *tip = a > .315f || (a > .055f && a < .075f) ? 2 : (fabsf(a - .19f) < .035f && fabsf(l) < .030f) ? 3 : 0; return (q - .008f) * .7f; }

typedef struct { int yer; float t, uzun, gec; v3 r, akis; v3 g; } Tuy;   // yer: 0 gövde, 1 baş, 2..5 bacak, 6 kuyruk; r: yerin kendi koordinatı; akis: tüyün aktığı yönde yavaş değişen koordinat
static Tuy tuyyeri(v3 p) {
  Tuy h; float s = 0, t; int sg = 0; float dT = torso(p, &s, &sg), best = dT; v3 R = torsoRest(p, s, sg); h.yer = 0; h.gec = 1; h.g = R; h.t = s; h.r = R; h.uzun = 1; h.akis = V(R.x * 34, R.y * 170, R.z * 170); float L = G.S[5];
  h.uzun = 1 + (KD.tuy == 2 ? .9f : .35f) * ss(G.S[2], G.S[3], s) * (1 - ss(L - .02f, L + .04f, s)) * ss(.02f, -.08f, R.y); if (OUT != 3) h.uzun *= 1 - .75f * ss(SH0 - .03f, SH0 + .02f, s) * (1 - ss(G.S[4] - .01f, G.S[4] + .05f, s));   // göğüs yelesi; giysinin altında basık
  for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .1f) continue; float k = legd(p, i, &t); if (k < best) { h.gec = ss(-.004f, .050f, best - k); best = k; v3 w = sub(p, G.leg[i][1]); h.yer = 2 + i; h.t = t; h.r = V(t, dot(w, G.lat), dot(w, G.up)); h.uzun = (1 - .45f * ss(.7f, 1.6f, t)) * (1 - .72f * ss(2.0f, 2.5f, t)); h.akis = V(p.y * 34, p.x * 170, p.z * 170); } }
  float k = taild(p, &t); if (k < best) { best = k; h.yer = 6; h.t = t; h.r = V(t, 0, 0); h.uzun = (KD.tuy == 2 ? 2.1f : 1.1f) * ss(-.05f, .25f, t) + .5f * (1 - ss(-.05f, .25f, t)); h.akis = V(t * 26, p.y * 90 + p.x * 90, p.z * 170); }
  v3 q = headq(p); float q2 = len(q); if (q2 < .46f && dot(sub(p, G.J[4]), G.hu) > -.2f) { int hm; float hd = headd(p, &hm, 0); if (hd < best + .01f) { float az = fabsf(q.z), a, b, c, e = eard(q, &a, &b, &c); h.yer = 1; h.t = 0; h.r = q; float yuz = ss(.03f, .13f, q.x) * (1 - ss(.075f, .125f, az)); h.uzun = 1 - .80f * yuz + (KD.tuy == 2 ? .22f : .25f) * ss(.075f, .115f, az) * ss(.03f, -.05f, q.y); h.uzun *= 1 - .82f * ss(.075f, .015f, e) * ss(-.10f, .10f, b); if (q.y > .16f) h.uzun *= ss(.24f, .16f, q.y); h.akis = V(q.x * 30 + az * 14, q.y * 150, q.z * 150); } }
  return h;
}
static float tel(v3 a) { return noise(a) * .62f + noise(mul(a, 2.13f)) * .38f; }   // tek tek kıllar
static float kirisik(v3 p, float *cukur);
static float map(v3 p, int fine, int *mat) {
  float d = 9; int m = SKIN;
  if (CATON) {
    float s = 0, t; int sg = 0; float dT = torso(p, &s, &sg), sk = dT;
    for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .18f) sk = minf(sk, b); else sk = smin(sk, legd(p, i, &t), i < 2 ? .045f : DETAY ? .088f : .065f); }
    sk = smin(sk, taild(p, &t), .03f);
    float hb = len(sub(sub(p, G.hc), mul(G.hu, .10f))) - .47f; int hm = SKIN; if (hb > .18f) sk = minf(sk, hb); else { float hd = headd(p, &hm, fine); if (hm == SKIN) sk = smin(sk, hd, .035f); else if (hd < sk) { sk = hd; m = hm; } }
    if (KD.tuy && m == SKIN && sk < (KD.tuy == 2 ? .085f : .024f)) { Tuy h = tuyyeri(p); float L = (KD.tuy == 2 ? .030f : .011f) * h.uzun; if (OUT == 0 && (h.yer == 2 || h.yer == 3) && h.t < 1.25f) L *= .35f;   /* kolunun altında basık */ sk -= SADE ? L * (KD.tuy == 2 ? .55f + .7f * noise(mul(h.akis, .16f)) : .8f) : L * (.62f + .62f * tel(h.akis)); }
    v3 R; float tk; int tr; float w = woold(p, dT, &R, &tk, &tr, 0);
    if (w < sk) { sk = w; m = WOOL; }
    if (fine && m == SKIN && !KD.tuy) sk -= DETAY ? kirisik(p, 0) : wrinkles(p);
    if (G.p.treat > .5f) { int tp; float st = stickd(p, &tp); if (st < sk) { sk = st; m = STICK; } }
    d = sk;
    if (G.duz > 0) d = smax(d, -p.y - .004f - .09f * (1 - G.duz), .022f);
  }
  if (HOUSE) { int hm; float h = housed(p, &hm, fine); if (h < d) { d = h; m = hm; } }
  if (PENCERE) { int hm; float h = pencered(p, &hm, fine); if (h < d) { d = h; m = hm; } }
  if (CIHAZ) { int hm; float h = cihazd(p, &hm); if (h < d) { d = h; m = hm; } }
  *mat = m; return d;
}
#include "detay.h"
// ---- colour ----
static v3 wool(float k, float ph, v3 R) {   // his own pattern, from the hem (0) to the collar (1)
  v3 K = hex(0x1d1b24), CR = hex(0xe6dcc6), TE = hex(0x3f7f86), SG = hex(0x8fb09a), DT = hex(0x24505e), OR = hex(0xc8641f), MU = hex(0xdb9a34), MG = hex(0xb52a6a), PU = hex(0x6a2f82);
  float jx = SADE ? 0 : (noise(V(R.x * 90, R.y * 90, R.z * 90)) - .5f), jy = SADE ? 0 : (noise(V(R.x * 90 + 9, R.y * 90, R.z * 90)) - .5f); k += jx * .026f; ph += jy * .13f;
  float P = PI / 2, c = ph - P * floorf(ph / P + .5f), a = fabsf(c) / (P / 2); v3 o = K;
  if (k >= 2) { k -= 2; float q = k; if (q < .30f) { float dd = fabsf(q - .15f) / .15f + a / .75f; o = dd < .35f ? K : dd < .85f ? CR : dd < 1.25f ? MG : PU; } else if (q < .42f) o = MU; else if (q < .52f) o = OR; else if (q < .72f) o = a < .35f ? K : a < .6f ? CR : TE; else if (q < .84f) o = SG; else o = a < .5f ? DT : K; return o; }
  if (k < .135f) { o = K; if (fabsf(k - .085f) < .010f) o = OR; if (fabsf(k - .118f) < .007f) o = hex(0x9a3a1e); }
  else if (k < .33f) { float u = (k - .135f) / .195f; o = u < .18f ? DT : u < .42f ? TE : u < .60f ? SG : u < .80f ? TE : DT; float dd = fabsf(k - .235f) / .055f + fabsf(a - .92f) / .36f; if (dd < 1.0f) o = CR; if (dd < .5f) o = K; }
  else if (k < .64f) { float sy = fabsf(k - .485f) / .150f, st = floorf(a * 5) / 5; float dm = sy + st; o = K; if (dm < .92f) o = CR; if (dm < .60f) o = K; if (dm < .30f && fmodf(fabsf(a * 9 + sy * 7), 1.5f) < .6f) o = CR; if (dm < .07f) o = SG;
    if (dm > 1.02f) { float u = (dm - 1.02f) / .75f; o = u < .22f ? MG : u < .52f ? OR : u < .80f ? MU : SG; } if (dm > .92f && dm < 1.0f) o = K; }
  else if (k < .735f) { float u = (k - .64f) / .095f; o = u < .25f ? DT : u < .5f ? TE : u < .75f ? SG : CR; if (u > .5f && fmodf(fabsf(ph) * 5, 1.f) < .35f) o = K; }
  else if (k < .795f) o = k < .768f ? MU : OR;
  else { float dd = fabsf(k - .870f) / .062f + a / .62f; o = a > .72f ? MG : PU; if (dd < 1.05f) o = CR; if (dd < .55f) o = K; if (k > .915f || k < .806f) o = K; }
  return o;
}
static float whitep(v3 q) {   // the white patch beside the nose, on his left
  float n = (noise(mul(q, 70)) - .5f) * .012f, z = -q.z, y = q.y; float a = len(V((z - .036f) / .036f, (y + .062f) / .032f, 0)) - 1, h; float b = seg(V(z, y, 0), V(.036f, -.050f, 0), V(.041f, .000f, 0), .026f, .006f, &h) / .03f; float d = minf(a, b) * .03f + n; if (z < .003f) d = maxf(d, (.003f - z)); return 1 - ss(-.003f, .003f, d);
}
static Tuy tuyyeri(v3 p); static float tel(v3 a);
static float cizgi(float x) { return ss(.15f, .65f, sinf(x)); }
static v3 posta(v3 p, Tuy h);
static v3 post(v3 p) {   // başka kedilerin tüyü: desen ve renkler
  Tuy h = tuyyeri(p); return posta(p, h); }
static v3 govde(v3 r, float n) {   // r: x kuyruktan boyna, y sırta doğru
  v3 A = KD.k1, B = KD.k2, C = KD.k3, c = A, AK = mix3(A, V(.92f, .88f, .82f), .55f); float az = fabsf(r.z), alt = ss(.0f, -.10f, r.y);
  if (KD.desen == TEKIR) { c = mix3(A, AK, alt * .8f); float x = cizgi(r.x * 52 + 7 * noise(V(r.x * 6, r.y * 7, r.z * 7)) + 5 * r.y); c = mix3(c, B, x * .85f * ss(-.10f, -.02f, r.y)); c = mix3(c, B, .9f * ss(.030f, .012f, az) * ss(.06f, .11f, r.y)); }
  else if (KD.desen == SMOKIN) c = mix3(A, B, ss(-.02f, -.05f, r.y + .05f * (n - .5f) - .10f * ss(G.S[2], G.S[3], r.x)));
  else if (KD.desen == UCRENK) { float f = fbm(V(r.x * 5 + 2, r.y * 5, r.z * 5 + 4)); c = f > .53f ? B : f < .42f ? C : A; c = mix3(c, A, ss(-.03f, -.06f, r.y)); }
  else if (KD.desen == SIYAM) c = mix3(A, B, .28f * ss(.02f, .14f, r.y)); else c = mix3(A, AK, alt * .18f);
  return c;
}
static v3 posta(v3 p, Tuy h) {
  v3 A = KD.k1, B = KD.k2, C = KD.k3, c = A, AK = mix3(A, V(.92f, .88f, .82f), .55f), r = h.r; float n = fbm(mul(p, 9)), n2 = noise(mul(p, 26)) - .5f, az = fabsf(r.z);
  if (h.yer == 0) c = govde(r, n);
  else if (h.yer == 6) {
    if (KD.desen == TEKIR) { c = mix3(A, B, .85f * cizgi(h.t * 34)); c = mix3(c, B, ss(.86f, .92f, h.t)); } else if (KD.desen == SMOKIN) c = mix3(A, B, ss(.86f, .93f, h.t)); else if (KD.desen == UCRENK) c = sinf(h.t * 13 + 1) > .1f ? B : C; else if (KD.desen == SIYAM) c = mix3(A, B, ss(.02f, .22f, h.t));
  } else if (h.yer > 1) {
    float t = h.t + n2 * .10f; int on = h.yer < 4;
    if (KD.desen == TEKIR) { c = mix3(A, B, .75f * cizgi(t * 13) * (1 - ss(2.1f, 2.4f, t))); c = mix3(c, AK, .6f * ss(2.2f, 2.6f, t)); } else if (KD.desen == SMOKIN) c = mix3(A, B, ss(on ? 1.45f : 1.75f, on ? 1.52f : 1.82f, t)); else if (KD.desen == UCRENK) c = t < .75f ? (noise(V(h.yer * 3.7f, 1, 2)) > .5f ? C : B) : A; else if (KD.desen == SIYAM) c = mix3(A, B, ss(.9f, 1.8f, t));
    if (t < 1.2f) c = mix3(govde(h.g, n), c, h.gec);
  } else {   // baş: r.x öne, r.y yukarı
    float on = ss(.02f, .10f, r.x);
    if (KD.desen == TEKIR) {
      c = mix3(A, B, .85f * ss(.045f, .065f, r.y) * cizgi(r.z * 105 + PI / 2) * (1 - ss(.10f, .13f, az))); c = mix3(c, B, .75f * ss(.085f, .10f, az) * ss(.05f, .03f, r.y) * cizgi((r.y + .35f * r.x) * 125 + 1) * ss(-.12f, -.05f, r.y));
      c = mix3(c, B, .45f * on * ss(.026f, .016f, az) * ss(-.02f, .02f, r.y) * 0); c = mix3(c, AK, on * ss(-.030f, -.048f, r.y) * (1 - ss(.055f, .085f, az))); c = mix3(c, AK, .75f * (1 - ss(.052f, .064f, len(V(r.x - EX, r.y - EY, az - EZ)))));
    } else if (KD.desen == SMOKIN) c = mix3(A, B, on * ss(.004f, -.004f, az - .014f - .075f * ss(.03f, -.055f, r.y) + n2 * .008f)); else if (KD.desen == UCRENK) { c = r.z + n2 * .02f > .004f ? B : C; c = mix3(c, A, on * ss(.004f, -.004f, az - .012f - .075f * ss(.03f, -.055f, r.y) + n2 * .008f)); if (r.y > .05f && az < .03f) c = A; }
    else if (KD.desen == SIYAM) { c = mix3(A, B, 1 - ss(.055f, .125f, len(V((r.x - .13f) * .5f, (r.y + .005f) * .85f, az * .72f)) + n2 * .02f)); float a, b, l, e = eard(r, &a, &b, &l); if (e < .03f && b > -.05f) c = mix3(c, B, ss(-.05f, .25f, b)); } else c = mix3(A, AK, .15f * ss(-.03f, -.06f, r.y));
  }
  if (SADE) return c; float k = tel(h.akis); return mul(c, KD.tuy ? .74f + .50f * k + .10f * (n - .5f) : .92f + .16f * n);
}
static v3 headcol(v3 p, v3 q, float *spec, float *gl, float *thin) {
  if (DETAY && KD.desen == DOBBY) return bas_detay(p, q, spec, gl, thin);
  float az = fabsf(q.z), f = noise(mul(q, 26)); v3 GR = hex(0x877c77), LT = hex(0xc2aca0), DK = hex(0x473f3e), PK = hex(0xe0bfae), c;
  float fr = ss(.0f, .12f, q.x); c = mix3(GR, LT, .30f * f);
  float mask = maxf(1 - ss(.055f, .100f, len(V((q.x - .11f) * .5f, (q.y + .008f) * .88f, az * .66f)) + (f - .5f) * .035f), 1 - ss(.040f, .075f, len(V((q.x - EX) * .6f, q.y - EY + .004f, (az - EZ) * .92f)))); c = mix3(c, DK, mask * .88f * fr);
  c = mix3(c, LT, .55f * ss(.085f, .120f, az) * (1 - ss(.01f, .06f, q.y)) * (1 - ss(.06f, .11f, q.x)));                 // pale cheeks
  c = mix3(c, PK, .85f * ss(.050f, .095f, -q.y) * (1 - ss(.08f, .13f, q.x)));                                          // throat
  c = mix3(c, LT, .5f * ss(.065f, .09f, q.y) * (1 - ss(.04f, .10f, az)) * f);
  c = mix3(c, hex(0xf4e3da), whitep(q) * ss(.09f, .13f, q.x));
  if (q.x > .10f && q.y < -.075f && q.z < .0f) c = mix3(c, hex(0xecd0c4), .8f * ss(.0f, .02f, -q.z));
  if (KD.desen != DOBBY) c = post(p);
  float n, a, l, e = eard(q, &n, &a, &l);
  if (KD.desen != DOBBY && e < .022f && a > -.04f) { if (n > 0) { float w = ss(-.02f, .12f, a) * (1 - ss(.55f, .80f, fabsf(l))) * (1 - ss(.70f, .95f, a)); c = mix3(c, mix3(hex(0x9a665c), hex(0xc99a8c), ss(.0f, .6f, a)), w * .9f); if (KD.tuy) c = mix3(c, mix3(KD.k1, V(.9f, .86f, .8f), .6f), .55f * ss(.35f, .0f, a) * ss(.45f, .75f, noise(V(l * 14, a * 5, 2)))); *thin = w * .7f; } }
  else if (KD.desen == DOBBY && e < .022f && a > -.04f) { float w = ss(-.04f, .12f, a) * (1 - ss(.003f, .020f, e)); v3 bk = mix3(hex(0x8d7f79), hex(0x5a4f4c), ss(.55f, 1.f, a)); if (n > 0) { v3 in = mix3(hex(0x865a52), hex(0xa98479), ss(.05f, .55f, a)); in = mix3(in, hex(0x5e332d), (1 - ss(.05f, .45f, a)) * (1 - ss(.2f, .85f, fabsf(l)))); float vn = fabsf(noise(V(a * 7, l * 5, 3)) - .5f); in = mix3(in, hex(0xa9584e), (1 - ss(.0f, .03f, vn)) * .14f); in = mix3(in, hex(0x5a4b47), ss(.62f, .95f, fabsf(l)) * .85f); in = mix3(in, hex(0x4e4340), ss(.66f, 1.f, a) * .8f); bk = in; *thin = w * (1 - ss(.8f, 1.f, fabsf(l)) * .5f); } else *thin = w * .35f; c = mix3(c, bk, w); }
  if (ell(V(q.x - .2085f, q.y + .0200f, q.z), .0135f, .0135f, .0205f) < .0022f) { c = KD.desen == DOBBY ? hex(0x2a2424) : KD.burun; *spec = .16f; *gl = 16; if (len(V(q.x - .219f, (q.y + .0245f), (az - .0098f))) < .0068f) c = hex(0x080606); if (az < .0012f && q.y < -.018f) c = hex(0x0c0909); }
  if (q.x > .13f) { float yl = -.0660f - .0095f * sinf(PI * sat(az / .062f)) + .002f * ss(.045f, .062f, az); float dl = fabsf(q.y - yl); float w = (1 - ss(.0008f, .0034f, dl)) * (1 - ss(.050f, .060f, az)); if (G.p.jaw < .1f) c = mix3(c, hex(0x2c2322), w * .92f); if (q.y < -.034f && q.y > yl) c = mix3(c, hex(0x2c2322), (1 - ss(.0006f, .0024f, az)) * .85f); }
  float u, lz, ax; eyeframe(q, &u, &lz, &ax); float el = len(V(q.x - EX, q.y - EY, az - EZ)); if (el < .060f * OR_GOZ && ax > 0) { float ap = aperture(u, lz); c = mix3(c, hex(0x2b2322), (1 - ss(.0010f, .0052f, fabsf(ap))) * .92f); }
  return c;
}
static v3 eyecol(v3 p, v3 n, v3 vd, float *spec, float *gl) {
  v3 q = headq(p); float s = q.z < 0 ? -1 : 1; v3 c = nrm(V(q.x - EX, q.y - EY, q.z - s * EZ)); float gy = G.p.gaze, gp = G.p.gazey; v3 g = nrm(V(.93f, .02f + gp, s * .33f + gy)); v3 L = nrm(cross(V(0, 1, 0), g)), U = cross(g, L);
  float x = dot(c, L), y = dot(c, U), z = dot(c, g); float r = sqrtf(x * x + y * y), an = atan2f(y, x); v3 o;
  float pw = G.p.pupil, pd = len(V(x / (.07f + .36f * pw), y / (.35f + .12f * pw), 0)); float fb = noise(V(cosf(an) * 13, sinf(an) * 13, r * 3)) * .6f + noise(V(cosf(an) * 34, sinf(an) * 34, r * 5)) * .4f;
  o = mix3(hex(0xabc3d2), hex(0x6b8ca8), ss(.15f, .70f, r)); o = mix3(o, hex(0xdbe8ee), (fb - .45f) * .8f * (fb > .45f)); o = mix3(o, hex(0x56748d), (.45f - fb) * 1.1f * (fb < .45f)); o = mix3(o, hex(0x26343f), ss(.70f, .86f, r)); o = mix3(o, hex(0x8a6f69), ss(.90f, .97f, r)); if (z < 0) o = hex(0x8a6f69);
  if (KD.desen != DOBBY) { v3 E = KD.goz; o = mix3(mix3(E, V(1, 1, .9f), .22f), mul(E, .55f), ss(.15f, .70f, r)); o = mix3(o, mix3(E, V(1, 1, .9f), .5f), (fb - .45f) * .8f * (fb > .45f)); o = mix3(o, mul(E, .35f), (.45f - fb) * 1.1f * (fb < .45f)); o = mix3(o, mul(E, .12f), ss(.70f, .86f, r)); if (r > .92f || z < 0) o = hex(0x6a5450); }
  o = mix3(hex(0x060507), o, ss(.90f, 1.08f, pd));
  float u, l, a; eyeframe(q, &u, &l, &a); float w = 1 - (l / .048f) * (l / .048f), H1 = (.0245f + .10f * l) * G.p.eye * maxf(w, 0); o = mul(o, .42f + .58f * ss(.0f, .017f, H1 - u)); o = mul(o, .65f + .35f * ss(.0f, .007f, .0245f * maxf(w, 0) + u));
  *spec = 1; *gl = 500; return o;
}
static v3 bodycol(v3 p) {
  if (KD.desen != DOBBY) return post(p);
  if (DETAY) return govde_detay(p);
  float s = 0, t, tb; int sg = 0; float dT = torso(p, &s, &sg); v3 R = torsoRest(p, s, sg); float f = fbm(V(R.x * 7 + 3, R.y * 7, R.z * 7)); v3 PK = hex(0xd8b4a2), PA = hex(0xc3a598), GR = hex(0x8e817b), TO = hex(0xd29a8a), c;
  float top = ss(-.05f, .14f, R.y) * ss(.30f, .62f, f + .12f); c = mix3(PA, GR, .30f + .55f * top); if (OUT == 3) c = mix3(c, mix3(PK, GR, .5f * ss(.02f, .08f, R.y)), ss(-.12f, .03f, s - G.S[4])); else if (s > G.S[4]) c = mix3(PK, GR, .5f * ss(.02f, .08f, R.y));
  int bi = -1; float bd = dT, bt = 0; for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .1f) continue; float k = legd(p, i, &t); if (k < bd) { bd = k; bi = i; bt = t; } }
  v3 trunk = c; if (bi >= 0) { v3 w = sub(p, G.leg[bi][1]); float n = noise(V(bt * 5 + bi * 3, dot(w, G.lat) * 26, dot(w, G.up) * 26)), g; v3 b = mix3(PK, PA, noise(V(bt * 6, bi, 2)));
    if (bi < 2) g = ss(1.30f, 1.42f, bt + (n - .5f) * .35f) * (1 - ss(1.86f, 1.96f, bt + (n - .5f) * .35f)); else g = maxf(.75f * ss(1.55f, 1.8f, bt + (n - .5f) * .4f) * (1 - ss(2.45f, 2.65f, bt + (n - .5f) * .3f)), 0);
    b = mix3(b, hex(0x7d706c), g * .92f); b = mix3(b, TO, ss(2.35f, 2.9f, bt) * .75f); if (bi >= 2 && bt < 1) b = mix3(c, b, ss(.2f, 1.f, bt)); c = b; float pw = pawd(p, bi); if (pw < .004f) { v3 q = sub(p, G.leg[bi][3]); float x = dot(q, G.pf[bi]), z = dot(q, G.pl[bi]), y = dot(q, G.pu[bi]); c = mix3(c, TO, .75f); float gp = fabsf(fmodf(z / .0225f + 10.f, 1.f) - 0.f); gp = minf(gp, 1 - gp); if (x > .022f && fabsf(z) < .035f) c = mix3(c, hex(0x8a4a40), (1 - ss(.0f, .16f, gp)) * .65f); if (x > .066f && y > .010f && y < .020f) c = mix3(c, hex(0xf3e6da), .35f); }
    if (OUT == 3) c = mix3(trunk, c, ss(-.005f, .055f, dT - bd)); }   // no hard line where the leg leaves the bare body
  float td = taild(p, &tb); if (td < bd) c = mix3(mix3(c, GR, .6f), hex(0x8f807c), ss(.0f, .3f, tb));
  return c;
}
static v3 housecol(v3 p, int m, float *sheen) {
  float x = p.x, y = p.y; *sheen = .25f; v3 c = mix3(hex(0x8f8580), hex(0x9d928b), noise(mul(p, 5))); float weave = noise(V(x * 150, y * 150, p.z * 150)); c = mul(c, .88f + .24f * weave);
  if (m == WALL) { float hx = (x + .47f) / .062f, hy = (y - 1.045f) / .062f, hh = hx * hx + hy * hy - 1; if (hh * hh * hh - hx * hx * hy * hy * hy < 0 && p.z > .1f) { c = hex(0x17161a); *sheen = .4f; }
    if (x > .3f && p.z > .1f && maxf(fabsf(x - CMX), fabsf(y - CMY)) < CMR) { c = mul(hex(0x35323d), .85f + .3f * weave); *sheen = .45f; } }
  else if (m == ROOF) { float n = noise(mul(p, 18)); c = mix3(hex(0x8b847f), hex(0xb9b3ae), n); c = mul(c, .80f + .4f * noise(mul(p, 120))); *sheen = .6f; }
  else if (m == DONUT) { c = mul(hex(0xeae5dc), .86f + .22f * noise(mul(p, 150))); float cord = minf(fabsf(y - .57f), fabsf(y - .415f)); if (fabsf(x - DX) > .20f && cord < .0135f) c = hex(0x141318); *sheen = .6f; }
  else if (m == PELUS) { c = mul(hex(0xf0ebe2), .86f + .22f * noise(mul(p, 190))); *sheen = .6f; }
  else if (m == INSIDE) c = mul(hex(0x39343a), .7f); else if (m == CUSH + 100) { c = hex(0xb6b0ab); *sheen = .5f; } else if (m == CUSH) c = mul(c, .93f);
  return c;
}
static float shadow(v3 p, v3 l) { float r = 1, t = .025f; int m; for (int i = 0; i < 22 && t < 1.6f; i++) { float d = map(mad(p, l, t), 0, &m); if (d < .0008f) return 0; r = minf(r, 9 * d / t); t += cl(d, .018f, .12f); } return sat(r); }
static float occl(v3 p, v3 n) { float o = 0, w = 1; int m; for (int i = 1; i < 6; i++) { float h = .010f + .0056f * i * i; o += (h - map(mad(p, n, h), 0, &m)) * w; w *= .72f; } return sat(1 - 2.9f * o); }
// daha geniş çaplı kapanma: çene altı, bacak araları derinleşir
static float genis_golge(v3 p, v3 n) { float o = 0, w = 1, t = 0; int m; for (int i = 1; i <= 4; i++) { float h = .035f * i; o += sat((h - map(mad(p, n, h), 0, &m)) / h) * w; t += w; w *= .75f; } return 1 - .50f * sat(o / t * 1.5f - .08f); }
static int trace(v3 o, v3 rd, v3 *col, float *depth) {
  float t = 0; int m = 0, hit = 0; for (int i = 0; i < 130; i++) { float d = map(mad(o, rd, t), 0, &m); if (d < .0007f) { hit = 1; break; } t += d * .82f; if (t > 6) break; } if (!hit) return 0;
  SON_M = m; v3 p = mad(o, rd, t); *depth = t; if (m == CLED) { float a, b, c2 = 0; *col = cihazRenk(p, m, &a, &b, &c2); return 1; } /* ışık kendi parlar */ if (m == PMANZARA) { *col = mul(manzara(p.x, p.y - TH), 1.30f); return 1; } /* dışarısı kendi ışığıyla parlak */ float e = m == EYE ? .0006f : m == SKIN ? .0013f : .0022f; int q; static const float k[4][3] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}}; v3 n = V(0, 0, 0); for (int i = 0; i < 4; i++) { v3 K = V(k[i][0], k[i][1], k[i][2]); n = mad(n, K, map(mad(p, K, e), m == SKIN, &q)); } n = nrm(n);
  if (m == EYE) { v3 hq = headq(p); float s = hq.z < 0 ? -1 : 1; v3 c = V(hq.x - EX, hq.y - EY, hq.z - s * EZ); n = nrm(add(add(mul(G.hf, c.x), mul(G.hu, c.y)), mul(G.hr, c.z))); }
  ISIKTA = PENCERE; v3 KL = nrm(V(-.42f, .80f, .56f)), RL = nrm(V(.62f, .42f, -.66f)); float ndl = dot(n, KL), sh = ndl > -.35f ? shadow(mad(p, n, .006f), KL) : 0, ao = occl(p, n) * (DETAY ? genis_golge(p, n) : 1), spec = .10f, gl = 14, thin = 0, sheen = 0; v3 c; ISIKTA = 0; if (m == PELUS) sh = .55f + .45f * sh;   // adı çatının gölgesinde de okunsun
  if (m == SKIN) { v3 hq = headq(p); if (len(hq) < .46f && hq.y > -.13f && dot(sub(p, G.J[4]), G.hu) > -.4f) { int hm; float hd = headd(p, &hm, 0), s; int sg; float dT = torso(p, &s, &sg); c = headcol(p, hq, &spec, &gl, &thin); float w = OUT == 3 ? ss(-.050f, .050f, hd - dT) : ss(-.012f, .022f, hd - dT); float s2 = 0; int b = 0; for (int i = 0; i < 4; i++) { float x; if (len(sub(p, G.lc[i])) < G.lr[i] + .1f) { float z = legd(p, i, &x); if (z < hd - .002f) b = 1; } } if (taild(p, &s2) < hd - .002f) b = 1; if (b) w = 1; if (w > 0) c = mix3(c, bodycol(p), w); } else c = bodycol(p); c = mul(c, .93f + .14f * noise(mul(p, 90))); sheen = .22f;
    if (DETAY) { c = ayrinti_renk(p, c); if (!KD.tuy) { float cuk = 0; kirisik(p, &cuk); c = had(c, V(1 - .09f * cuk, 1 - .15f * cuk, 1 - .14f * cuk)); c = suet(p, c, &n); ndl = dot(n, KL); } spec = maxf(spec, .09f); sheen = .10f; } }
  else if (m == WOOL) { float s = 0, tk; int sg = 0, tr; v3 R; float dT = torso(p, &s, &sg); woold(p, dT, &R, &tk, &tr, 1); float ph = atan2f(R.z, R.y); if (OUT == 1 && !tr) { float g = .5f + .5f * cosf(ph * 58); c = mix3(hex(0x857f70), hex(0xc9c4b0), g); c = mul(c, .90f + .20f * noise(mul(R, 170))); }
      else if (OUT == 4) { float row, b = stitch(R, ph, &row), q = noise(V(row * .37f + 7, ph * 2.3f + row * .21f, 3)), q2 = noise(V(row * .9f + 40, ph * 6.f, 9)); float t = q * .62f + q2 * .38f; v3 y = hex(0xe9e2d0); y = mix3(y, hex(0xbecbd8), ss(.545f, .575f, t)); y = mix3(y, hex(0x7f9cc2), ss(.625f, .655f, t)); y = mix3(y, hex(0xc3ab7e), ss(.425f, .395f, t)); y = mix3(y, hex(0x977f55), ss(.345f, .315f, t)); c = mul(y, .60f + .46f * b); c = mul(c, .88f + .24f * noise(mul(R, 260))); }
      else if (OUT == 2 && !tr) { c = mix3(hex(0x43432f), hex(0x595841), noise(mul(R, 14))); c = mul(c, .88f + .24f * noise(mul(R, 220))); }
      else if (OUT == 1) { c = mul(hex(0x1b1a1d), .75f + .7f * noise(mul(R, 130))); }
      else if (tr == 2) { float a = PI - fabsf(ph), k = tk; c = mul(hex(0x18161a), .8f + .5f * (.5f + .5f * sinf(R.x * 330))); for (int i = 0; i < 3; i++) { float bk2 = .16f + .19f * i, q = sqrtf((k - bk2) * (k - bk2) * .30f + a * a * .020f); if (q < .0135f) c = q > .0105f ? hex(0x9c7f52) : fabsf(q - .004f) < .0013f ? hex(0x6b5330) : hex(0xe4cfa2); } }
      else if (tr) { c = hex(0x18161a); c = mul(c, OUT == 2 && tk > .055f && tk < .93f ? 1.05f : .8f + .6f * (.5f + .5f * sinf(ph * 46))); } else { c = wool(tk, tk < 2 ? ph : ph * 1.0f, R); float w = worley(V(R.x * 40, R.y * 40, R.z * 40)), w1 = worley(V(R.x * 92, R.y * 92, R.z * 92)); c = mul(c, (1.14f - .42f * w) * (1.12f - .50f * w1)); c = mul(c, .84f + .32f * noise(mul(R, 210))); c = add(c, V(.006f, .006f, .007f)); } spec = .02f; sheen = .55f; }
  else if (m == EYE) c = eyecol(p, n, rd, &spec, &gl); else if (m == MOUTH) { v3 hq = headq(p); c = hq.x > .10f && G.p.tongue > .2f ? hex(0xdf8f8c) : hex(0xb65f5c); spec = .35f; gl = 30; } else if (m == TOOTH) { c = hex(0xf6efe2); spec = .4f; gl = 40; }
  else if (m == STICK) { int tp; stickd(p, &tp); c = tp == 1 ? hex(0xe9c98f) : tp == 2 ? hex(0xf2ede2) : tp == 3 ? hex(0xf2ede2) : hex(0x5aa3a8); if (tp == 3) c = hex(0xd9825a); spec = .3f; gl = 30; } else if ((m >= PCERCEVE && m <= PMANZARA) || m == PKALORIFER || m == PASKI) { spec = .02f; c = pencereRenk(p, m, &spec, &gl, &sheen); } else if (m >= CGOVDE && m <= CDUGME) { spec = .02f; c = cihazRenk(p, m, &spec, &gl, &sheen); } else { c = housecol(p, m, &sheen); spec = .02f; }
  if (DETAY && m == EYE) c = goz_detay(p);
  float cl0 = mixf(.25f, 1, sh); v3 dif; if (m == SKIN || m == MOUTH) dif = V(sat((ndl + .42f) / 1.42f) * mixf(.24f, 1, sh), sat((ndl + .22f) / 1.22f) * mixf(.10f, 1, sh), sat((ndl + .15f) / 1.15f) * mixf(.07f, 1, sh)); else { float w = sheen > .4f ? .3f : .05f; float k2 = sat((ndl + w) / (1 + w)) * sh; dif = V(k2, k2, k2); } (void)cl0;
  float sky = .5f + .5f * n.y, fr = powf(1 - sat(-dot(n, rd)), 3.2f); v3 lit = had(dif, V(1.62f, 1.52f, 1.40f)); lit = add(lit, mul(V(.52f, .57f, .65f), (.26f + .58f * sky) * ao)); lit = add(lit, mul(V(.44f, .36f, .30f), (1 - sky) * .55f * ao)); float front = sat(-dot(n, rd)); lit = add(lit, mul(V(.22f, .22f, .22f), front * ao * (DETAY ? .30f : 1))); if (DETAY) lit = had(lit, mix3(V(.88f, .92f, .99f), V(1.05f, 1.035f, 1.0f), sat(ndl * sh + .25f)));   // tek yönlü ışık: ışıkta sıcak, gölgede serin
  float rl = sat(dot(n, RL)); lit = add(lit, mul(V(.55f, .62f, .72f), rl * (DETAY ? .80f : .55f) * ao));
  v3 o2 = had(c, lit); if (DETAY && m == SKIN) { float fz = powf(1 - sat(-dot(n, rd)), 2.1f); o2 = add(o2, mul(mix3(c, V(.80f, .75f, .74f), .60f), fz * (.04f + .20f * sh) * (.45f + .55f * ao))); o2 = add(o2, mul(had(c, V(.085f, .030f, .020f)), sat(.45f - ndl) * (.30f + .70f * ao))); } if (thin > 0) o2 = add(o2, mul(V(.17f, .045f, .026f), thin * (.40f + .5f * sat(-ndl + .4f))));
  o2 = add(o2, mul(mix3(c, V(.7f, .7f, .72f), .45f), sheen * fr * (.35f + .65f * ao) * (.5f + .5f * sky)));
  if (PENCERE && (m == SKIN || m == WOOL)) { float kenar = powf(1 - sat(-dot(n, rd)), 2.0f) * sat(.55f - n.z); o2 = add(o2, mul(mix3(c, V(.72f, .78f, .88f), .65f), kenar * .62f * (.35f + .65f * ao))); }   // pencereden gelen ışık kenarlarını aydınlatır
  v3 hv = nrm(sub(KL, rd)); float sp = powf(sat(dot(n, hv)), gl) * spec * mixf(.15f, 1, sh) * (m == EYE ? 9.f : 1.5f); if (DETAY && m == SKIN) sp += powf(sat(dot(n, hv)), 48) * .060f * sh * (.3f + 1.4f * noise(mul(p, 60))); o2 = add(o2, V(sp, sp, sp));
  if (DETAY && m == EYE) o2 = add(o2, goz_isik(n, rd));
  if (!DETAY && m == EYE) { v3 rf = mad(rd, n, -2 * dot(rd, n)); float wx = dot(rf, cR), wy = dot(rf, cU); float w = ss(-.52f, -.47f, wx) * (1 - ss(-.20f, -.15f, wx)) * ss(.36f, .41f, wy) * (1 - ss(.72f, .77f, wy)); o2 = add(o2, V(1.0f * w, 1.05f * w, 1.1f * w)); float en = powf(1 - sat(-dot(n, rd)), 3) * .35f + .03f; o2 = add(o2, mul(V(.7f, .8f, .95f), en * sat(.4f + rf.y))); }
  if (HOUSE && p.z < .32f && m != WALL && m != ROOF && m != DONUT && m != CUSH && m != PELUS) { float k = ss(-.24f, .30f, p.z); k = mixf(m == EYE ? .22f : .010f, 1, k * k); o2 = mul(o2, k); }   // evin içi derine doğru kararır, gözleri parlar
  *col = o2; return 1;
}
// ---- from pose to joints ----
static v3 bw(v3 v, float c, float s) { return V(OX + v.x * c - v.z * s, OY + v.y, OZ + v.x * s + v.z * c); }
static v3 dw(v3 v, float c, float s) { return V(v.x * c - v.z * s, v.y, v.x * s + v.z * c); }
static v3 ik(v3 a, v3 b, float l1, float l2, v3 hint) { v3 d = sub(b, a); float L = len(d); if (L > .995f * (l1 + l2)) return mad(a, d, l1 / (l1 + l2)); v3 u = mul(d, 1 / L); float x = (L * L + l1 * l1 - l2 * l2) / (2 * L), y = sqrtf(maxf(l1 * l1 - x * x, 0)); v3 n = nrm(mad(hint, u, -dot(hint, u))); return mad(mad(a, u, x), n, y); }
static v3 bez(v3 a, v3 b, v3 c, v3 d, float t) { float u = 1 - t; return add(add(mul(a, u * u * u), mul(b, 3 * u * u * t)), add(mul(c, 3 * u * t * t), mul(d, t * t * t))); }
void rig(Pose P, int mir) {
  if (mir) { v3 *all[] = {&P.pelvis, &P.chest, &P.neck, &P.head, &P.paw[0], &P.paw[1], &P.paw[2], &P.paw[3], &P.tail[0], &P.tail[1], &P.tail[2]}; for (int i = 0; i < 11; i++) all[i]->z *= -1; P.hyaw *= -1; P.hroll *= -1; P.gaze *= -1; P.broll *= -1; for (int i = 0; i < 4; i++) P.pyaw[i] *= -1; P.byaw = PI - P.byaw; }
  if (DETAY && !HOUSE) {   // gerçek Dobby ince uzun: ayakta ve otururken bacakları, hep boynu biraz daha uzun
    float kh = ss(.20f, .45f, P.pelvis.y), kg = ss(.25f, .50f, P.chest.y); P.pelvis.y += .040f * kh; P.chest.y += .040f * kg; P.neck.y += .048f * kg; P.head.y += .050f * kg; P.head = mad(P.neck, sub(P.head, P.neck), 1.10f); }
  G.mirror = mir; float c = cosf(P.byaw), s = sinf(P.byaw), sd = mir ? -1 : 1; P.pelvis.y += P.lift; P.chest.y += P.lift; P.neck.y += P.lift; P.head.y += P.lift; G.p = P;
  v3 f = dw(V(1, 0, 0), c, s), z = dw(V(0, 0, 1), c, s), up = V(0, 1, 0); G.bf = f; v3 pe = bw(P.pelvis, c, s), ch = bw(P.chest, c, s), nk = bw(P.neck, c, s), sp = nrm(sub(ch, pe));
  v3 lat = nrm(mad(z, sp, -dot(z, sp))), un = cross(lat, sp); un = nrm(un); { float cr = cosf(P.broll), sr = sinf(P.broll); v3 l2 = add(mul(lat, cr), mul(un, -sr)), u2 = add(mul(un, cr), mul(lat, sr)); lat = l2; un = u2; }
  G.lat = lat; G.up = un; G.yerde = P.ppitch[0] < 2 && (!HOUSE || fabsf(c) > .5f); G.duz = ss(.48f, .95f, fabsf(P.broll));
  float ya = P.byaw + P.hyaw, cy = cosf(ya), sy = sinf(ya), cp = cosf(P.hpitch), spn = sinf(P.hpitch), cr = cosf(P.hroll), sr = sinf(P.hroll); v3 hf = V(cy * cp, spn, sy * cp), hr = V(-sy, 0, cy), hu = cross(hr, hf); G.hf = hf; G.hu = add(mul(hu, cr), mul(hr, sr)); G.hr = add(mul(hr, cr), mul(hu, -sr)); G.hc = bw(P.head, c, s);
  G.J[0] = pe; G.J[1] = mad(mix3(pe, ch, .33f), un, P.arch); G.J[2] = mad(mix3(pe, ch, .68f), un, P.arch * .7f - .018f); G.J[3] = ch; G.J[4] = nk; G.J[5] = mad(mad(G.hc, G.hf, -.045f * HS), G.hu, -.050f * HS); float R0[6] = {.142f, .150f, .163f, .152f, .098f, .082f}; if (DETAY) { static const float K[6] = {.93f, .84f, .90f, .93f, .86f, .90f}; for (int i = 0; i < 6; i++) R0[i] *= K[i]; } float b = P.breathe; G.S[0] = 0;
  for (int i = 0; i < 6; i++) { G.R[i] = R0[i] * (i > 0 && i < 4 ? 1 + .028f * b : 1); if (i) G.S[i] = G.S[i - 1] + len(sub(G.J[i], G.J[i - 1])); }
  for (int i = 0; i < 16; i++) { int a = i / 3 > 4 ? 4 : i / 3; float t = i / 3.f - a; v3 A = G.J[a], B = G.J[a + 1], O = a ? G.J[a - 1] : sub(mul(A, 2), B), D = a < 4 ? G.J[a + 2] : sub(mul(B, 2), A), m0 = mul(sub(B, O), .5f), m1 = mul(sub(D, A), .5f); float t2 = t * t, t3 = t2 * t;
    G.C[i] = add(add(mul(A, 2 * t3 - 3 * t2 + 1), mul(m0, t3 - 2 * t2 + t)), add(mul(B, 3 * t2 - 2 * t3), mul(m1, t3 - t2))); G.CS[i] = mixf(G.S[a], G.S[a + 1], t); }
  for (int i = 0; i < 16; i++) G.CT[i] = nrm(sub(G.C[i < 15 ? i + 1 : 15], G.C[i ? i - 1 : 0]));
  v3 cd = nrm(sub(G.J[3], G.J[2])), cu = nrm(cross(lat, cd));
  float kol = 1.f, but = 1.f; if (DETAY && !HOUSE) { kol = 1.f + .08f * ss(.25f, .50f, P.chest.y); but = 1.f + .08f * ss(.22f, .45f, P.pelvis.y); }   // ayaktayken uzun bacaklar
  for (int i = 0; i < 4; i++) { float sg = (i % 2 ? -1 : 1) * sd; v3 pw = bw(P.paw[i], c, s); float py = P.byaw + P.pyaw[i], a = P.ppitch[i]; v3 pf = V(cosf(py), 0, sinf(py)); int hang = a > 2; if (hang) a -= 3;
    v3 PF = pf, PU = up; if (hang) { PF = nrm(add(mul(pf, sinf(.35f)), V(0, -cosf(.35f), 0))); PU = nrm(add(mul(pf, cosf(.35f)), V(0, sinf(.35f), 0))); }
    G.pf[i] = PF; G.pu[i] = PU; G.pl[i] = cross(PF, PU);
    if (i < 2) { v3 sh = mad(mad(mad(ch, cd, .025f), cu, -.050f), lat, .084f * sg), wr = hang ? mad(mad(pw, PF, -.070f), PU, .02f) : add(mad(pw, pf, -.062f * cosf(a)), V(0, .012f + .062f * sinf(a), 0)); v3 el = ik(sh, wr, .230f * kol, .245f * kol, add(add(mul(f, -1), mul(z, .25f * sg)), mul(up, hang ? .6f : pw.y - OY > .22f ? -2.2f : HOUSE && fabsf(c) < .5f ? .7f : 0))); { float ta = HOUSE ? .112f : PENCERE ? PENY : CIHAZ ? OY : 0; if (el.y < ta + .074f && !hang && P.lift > -.1f && G.yerde) el.y = ta + .074f; }   // dirseği yerin altına girmesin
       G.leg[i][0] = sh; G.leg[i][1] = el; G.leg[i][2] = wr; }
    else { v3 hp = mad(mad(mad(pe, sp, .015f), un, -.020f), lat, .080f * sg * (1 - .60f * G.duz)), hk = hang ? mad(mad(pw, PF, -.150f), PU, .02f) : add(mad(pw, pf, -.150f * cosf(a)), V(0, .022f + .150f * sinf(a), 0)); { float alt = (CIHAZ ? OY : 0) + .036f; if (hk.y < alt && !hang) hk.y = alt; } v3 kn = ik(hp, hk, .225f * but, .235f * but, add(add(f, mul(up, .35f)), mul(z, .35f * sg))); G.leg[i][0] = hp; G.leg[i][1] = kn; G.leg[i][2] = hk; }
    G.leg[i][3] = pw; v3 mn = G.leg[i][0], mx = mn; for (int j = 1; j < 4; j++) { v3 v = G.leg[i][j]; mn = V(minf(mn.x, v.x), minf(mn.y, v.y), minf(mn.z, v.z)); mx = V(maxf(mx.x, v.x), maxf(mx.y, v.y), maxf(mx.z, v.z)); } G.lc[i] = mul(add(mn, mx), .5f); float r = 0; for (int j = 0; j < 4; j++) r = maxf(r, len(sub(G.leg[i][j], G.lc[i])) + (j == 0 ? .13f : .085f)); G.lr[i] = r; }
  v3 t0 = mad(mad(pe, sp, -.115f), un, .035f), t1 = bw(P.tail[0], c, s), t2 = bw(P.tail[1], c, s), t3 = bw(P.tail[2], c, s); v3 mn = t0, mx = t0; for (int i = 0; i < 13; i++) { v3 v = bez(t0, t1, t2, t3, i / 12.f); if (P.tcurl > 0) { float k = i / 12.f; k = ss(.55f, 1, k) * P.tcurl; v.y += k * .10f * sinf(k * 3); } G.T[i] = v; mn = V(minf(mn.x, v.x), minf(mn.y, v.y), minf(mn.z, v.z)); mx = V(maxf(mx.x, v.x), maxf(mx.y, v.y), maxf(mx.z, v.z)); } G.tc = mul(add(mn, mx), .5f); G.trr = len(sub(mx, mn)) * .5f + .05f;
}
#include "poses.h"
// ---- picture ----
static void kamera(float cyaw) { float el = .115f, ce = cosf(el), se = sinf(el), cy = cosf(cyaw), sy = sinf(cyaw); cR = V(cy, 0, -sy); v3 bk = V(sy * ce, se, cy * ce); cU = cross(bk, cR); cD = mul(bk, -1); }
// Bir kareyi I'ya (RGBA) çizer. Z: aynı boyda çalışma alanı; S: bir birimin piksel karşılığı; cx, base: görüntünün ortası ve zemin payı
static void kareCiz(const char *an, int fr, int cnt, int dir, int W, int H, float S, float cx, float base, int spp, unsigned char *I, float *Z) {
    HOUSE = 0; CATON = 1; PENCERE = 0; CIHAZ = 0; OX = OY = OZ = 0; Pose P = pose(an, fr, cnt); if (WIDE) { P.eye *= 1.16f; P.pupil = maxf(P.pupil, .95f); } rig(P, dir < 0);
    unsigned char *MA = DETAY ? calloc((size_t)W * H, 1) : 0; float *TA = DETAY ? calloc((size_t)W * H, sizeof(float)) : 0;
    enum { AD = 4 }; int kw = W / AD + 1, kh = H / AD + 1; unsigned char *kaba = calloc((size_t)kw * kh, 1), *dolu = calloc((size_t)kw * kh, 1);   // önce seyrek bir bakış: boş yerler hiç hesaplanmaz
#pragma omp parallel for schedule(dynamic, 2)
    for (int y = 0; y < kh; y++) for (int x = 0; x < kw; x++) { float u = (x * AD + 2 - W * .5f) / S + cx, v = (H - base - y * AD - 2) / S, t = 0; v3 o = add(add(mul(cR, u), mul(cU, v)), mul(cD, -3)); for (int i = 0; i < 70 && t < 6; i++) { int m; float d = map(mad(o, cD, t), 0, &m); if (d < 1.5f / S) { kaba[y * kw + x] = 1; break; } t += d * .82f; } }
    for (int y = 0; y < kh; y++) for (int x = 0; x < kw; x++) if (kaba[y * kw + x]) for (int j = -2; j < 3; j++) for (int i = -2; i < 3; i++) if (x + i >= 0 && y + j >= 0 && x + i < kw && y + j < kh) dolu[(y + j) * kw + x + i] = 1;
#pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { if (!dolu[y / AD * kw + x / AD]) { memset(I + 4 * (y * W + x), 0, 4); Z[y * W + x] = 1e9f; continue; }
      float r = 0, g = 0, b = 0, a = 0, zz = 1e9f;
      static const int order[9] = {0, 2, 6, 8, 4, 1, 3, 5, 7}; int n = spp * spp, done = 0; float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9};
      int deri = 0; float tohum = 0;
      for (int j = 0; j < n; j++) {   // the corners of a pixel first: where they agree, the rest is not needed
        if (j == 4 && spp == 3 && !DETAY && (a == 0 || (a == 4 && hi[0] - lo[0] < .045f && hi[1] - lo[1] < .045f && hi[2] - lo[2] < .045f))) break;
        int k = spp == 3 ? order[j] : j; done++; float u = (x + (k % spp + .5f) / spp - W * .5f) / S + cx, v = (H - base - y - (k / spp + .5f) / spp) / S; v3 o = add(add(mul(cR, u), mul(cU, v)), mul(cD, -3)); v3 c; float d;
        if (trace(o, cD, &c, &d)) { if (DETAY && SON_M == SKIN) { deri = 1; tohum = SON_TOHUM; } c = mul(c, 1.02f); float q[3] = {c.x, c.y, c.z}; for (int m = 0; m < 3; m++) { q[m] = powf(sat(q[m] * (1 + q[m] * .12f) / (1 + q[m] * .42f)), 1 / 2.2f); if (DETAY) q[m] = mixf(q[m], q[m] * q[m] * (3 - 2 * q[m]), .22f); lo[m] = minf(lo[m], q[m]); hi[m] = maxf(hi[m], q[m]); } r += q[0]; g += q[1]; b += q[2]; a += 1; if (d < zz) zz = d; } }
      unsigned char *o = I + 4 * (y * W + x);  if (a > 0) { o[0] = 255 * sat(r / a) + .5f; o[1] = 255 * sat(g / a) + .5f; o[2] = 255 * sat(b / a) + .5f; } else o[0] = o[1] = o[2] = 0; o[3] = 255 * a / done + .5f; Z[y * W + x] = zz; if (DETAY) { MA[y * W + x] = deri; TA[y * W + x] = tohum; } }
    free(kaba); free(dolu);
    if (CATON) for (int sd = -1; sd < 2; sd += 2) for (int k = 0; k < 6; k++) {   // whiskers: thin lines over the picture, hidden behind the head
      int br = k > 3; float a0 = br ? .080f : .172f, y0 = br ? .072f + .004f * (k - 4) : -.045f - .008f * k, z0 = br ? .060f + .008f * (k - 4) : .048f - .003f * k; float px = 0, py = 0;
      if (DETAY && (k == 3 || k == 5)) continue;   // sfenkste bıyık seyrek, kısa ve kıvırcık
      for (int i = 0; i <= 26; i++) { float t = i / 26.f, L = (br ? .055f : .125f - .008f * k) * (DETAY ? .70f : 1); v3 q = V(a0 + (br ? .020f : -.030f) * t, y0 + (br ? .050f : (.030f - .022f * k)) * t - (br ? .02f : .045f) * t * t, sd * (z0 + L * t * (br ? .35f : 1))); if (DETAY) q.y += .007f * sinf(t * 7.5f + k) * t; v3 w = add(G.hc, mul(add(add(mul(G.hf, q.x), mul(G.hu, q.y)), mul(G.hr, q.z)), HS)); float X = (dot(w, cR) - cx) * S + W * .5f, Y = H - base - dot(w, cU) * S, D = dot(w, cD) + 3, kr = HOUSE ? ss(-.24f, .30f, w.z) : 1; kr *= kr; if (i) { int n = (int)(hypotf(X - px, Y - py) * 2) + 1; for (int j = 0; j < n; j++) { float xx = px + (X - px) * j / n, yy = py + (Y - py) * j / n; int ix = (int)floorf(xx - .5f), iy = (int)floorf(yy - .5f); float fx = xx - .5f - ix, fy = yy - .5f - iy; for (int m = 0; m < 4; m++) { int ax = ix + (m & 1), ay = iy + (m >> 1); if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue; if (Z[ay * W + ax] < D - .012f) continue; float cv = ((m & 1) ? fx : 1 - fx) * ((m >> 1) ? fy : 1 - fy) * (br ? .22f : .34f) * (1 - .6f * t) * kr * (DETAY ? .70f : 1); unsigned char *o = I + 4 * (ay * W + ax); float oa = o[3] / 255.f, na = cv + oa * (1 - cv); for (int c = 0; c < 3; c++) { float v = (235 * cv + o[c] * oa * (1 - cv)) / (na + 1e-6f); o[c] = cl(v, 0, 255); } o[3] = 255 * na; } } } px = X; py = Y; } }
    if (DETAY) { kenar_tuyu(W, H, S, base, I, MA, TA); if (CATON && !HOUSE && !PENCERE && strcmp(an, "held") && strcmp(an, "drape")) { float oy = OY; if (CIHAZ) OY = 0; yer_golgesi(W, H, S, cx, base, I); OY = oy; }   /* cihaz varken gölgeyi o yere düşürür */ free(MA); free(TA); }
}
#include "pixelart.h"
#ifndef KUTUPHANE
int main(int ac, char **av) {   // satırlar: hareket kare toplam yön dosya ; seçenekler: en boy ölçek orta zemin örnek [kamera açısı]
  if (ac < 7) return 1; if (getenv("KIYAFET")) OUT = atoi(getenv("KIYAFET")); kedioku(getenv("KEDI")); if (getenv("YUMUSAK")) { TILT = .07f; WIDE = 1; } if (DETAY) { TILT = .115f; WIDE = 0; }
  int W = atoi(av[1]), H = atoi(av[2]); char an[64], out[256]; int fr, cnt, dir; kamera(ac > 7 ? atof(av[7]) : 0); unsigned char *I = malloc(W * H * 4); float *Z = malloc(W * H * sizeof(float));
  while (scanf("%63s %d %d %d %255s", an, &fr, &cnt, &dir, out) == 5) { if (getenv("PIXELART")) pixelart(an, fr, cnt, dir, W, H, atof(av[3]), atof(av[4]), atof(av[5]), I); else kareCiz(an, fr, cnt, dir, W, H, atof(av[3]), atof(av[4]), atof(av[5]), atoi(av[6]), I, Z); FILE *f = fopen(out, "wb"); if (!f) return 1; fwrite(I, 1, W * H * 4, f); fclose(f); fprintf(stderr, "."); }
  return 0;
}
#endif
