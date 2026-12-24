// Gerçek pixel art: kare küçültülmez. Her piksel için önce "burası ne" (deri, mavi, burun, kazağın hangi rengi) oylanır, sonra ışığı üç dört tona
// yuvarlanır, en sonda tek piksel koyu çizgi çekilir. Ara renk, bulanıklık ve saydam kenar yoktur.
#pragma once
enum { G_DERI = 1, G_YUN, G_EV, G_OZEL, G_KULAK, G_PEN, G_CIHAZ };
enum { O_CIZGI, O_BURUN, O_GOZBEBEK, O_IRIS, O_IRISKOYU, O_AKI, O_AGIZ, O_DIL, O_DIS, O_ODUL1, O_ODUL2, O_ODUL3, O_KREM, O_DUDAK, OZELSAY };
typedef struct { v3 c; int grup; } Malzeme;
static Malzeme MZ[96]; static int MZN = 0;
static void mz(unsigned h, int g) { MZ[MZN].c = hex(h); MZ[MZN++].grup = g; }
static void mzc(v3 c, int g) { MZ[MZN].c = c; MZ[MZN++].grup = g; }
typedef struct { float l, a, b; } Ok;
static Ok okl(v3 c) { float l = cbrtf(.4122214708f * c.x + .5363325363f * c.y + .0514459929f * c.z), m = cbrtf(.2119034982f * c.x + .6806995451f * c.y + .1073969566f * c.z), s = cbrtf(.0883024619f * c.x + .2817188376f * c.y + .6299787005f * c.z); Ok o = {.2104542553f * l + .7936177850f * m - .0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + .4505937099f * s, .0259040371f * l + .7827717662f * m - .8086757660f * s}; return o; }
static v3 oklrgb(Ok o) { float l = o.l + .3963377774f * o.a + .2158037573f * o.b, m = o.l - .1055613458f * o.a - .0638541728f * o.b, s = o.l - .0894841775f * o.a - 1.2914855480f * o.b; l = l * l * l; m = m * m * m; s = s * s * s; return V(sat(4.0767416621f * l - 3.3077115913f * m + .2309699292f * s), sat(-1.2684380046f * l + 2.6097574011f * m - .3413193965f * s), sat(-.0041960863f * l - .7034186147f * m + 1.7076147010f * s)); }
static int enyakin(v3 c, int g) { Ok o = okl(c); int e = OZELSAY; float d = 9; for (int i = OZELSAY; i < MZN; i++) if (MZ[i].grup == g) { Ok q = okl(MZ[i].c); float a = q.l - o.l, b = q.a - o.a, f = q.b - o.b, k = a * a + 2.2f * (b * b + f * f); if (k < d) { d = k; e = i; } } return e; }
static void paletKur(void) {
  static const unsigned oz[OZELSAY] = {0x241b22, 0x2a2127, 0x100c14, 0x9cc4e4, 0x5b86b4, 0xf4f6fb, 0x5e2833, 0xe58f98, 0xf8f1e6, 0x5aa3a8, 0xf2ede2, 0xd9825a, 0xe9c98f, 0x43353b}; MZN = 0; for (int i = 0; i < OZELSAY; i++) mz(oz[i], G_OZEL);
  if (KD.desen == DOBBY) { static const unsigned d[] = {0x655a5d, 0x7c7071, 0x9b8d8a, 0xb8a59f, 0xd6b8ac, 0xf8ebe4, 0xcf8c80, 0xa0605e, 0xeaac9d}; for (unsigned i = 0; i < sizeof d / sizeof *d; i++) mz(d[i], G_DERI); }   // göz çevresi, maske, gri, açık gri, pembe, burnunun yanındaki beyaz, kulak içi, kulak dibi, pati
  else { v3 AK = mix3(KD.k1, V(.92f, .88f, .82f), .55f); MZ[O_BURUN].c = KD.burun; MZ[O_IRIS].c = mix3(KD.goz, V(1, 1, .9f), .12f); MZ[O_IRISKOYU].c = mul(KD.goz, .48f); mzc(KD.k1, G_DERI); mzc(KD.k2, G_DERI); if (KD.desen == UCRENK) mzc(KD.k3, G_DERI); if (KD.desen == TEKIR || KD.desen == DUZ) mzc(AK, G_DERI); mz(0xcf8c80, G_KULAK); }
  static const unsigned pn[] = {0x3a2015, 0x57331f, 0x7a4a2c, 0xd2a46c, 0xa97844, 0xe6ddcd, 0xcfc4b2, 0x978281, 0x55504c, 0xc9c6bd, 0xf3f5f7, 0xd5dde6, 0xeceae4, 0xc4bdb1, 0x7d8b9d, 0xae7a62, 0x7d9658, 0x3d5433, 0x5b714b, 0x9aab8b}; for (unsigned i = 0; i < sizeof pn / sizeof *pn; i++) mz(pn[i], G_PEN);   // tünek: pencere, tahta, halı, minder, demir, stor, dışarısı
  static const unsigned cz[] = {0x2a2930, 0x3b3943, 0x4e4c57, 0x3f6dff, 0x7a5cf5, 0xa452ff, 0xbdbac4}; for (unsigned i = 0; i < sizeof cz / sizeof *cz; i++) mz(cz[i], G_CIHAZ);   // sıcak cihaz
  static const unsigned y[] = {0x25222c, 0xe9dfca, 0x3f858c, 0x93b89f, 0x255263, 0xd0681f, 0xe6a437, 0xbd2c6d, 0x70338c}, v[] = {0xc6c1ad, 0x9a9484, 0x242126}, k[] = {0x5d5c44, 0x4a4934, 0x242126}, o[] = {0xf0e9d9, 0xc3d1e0, 0x88a4cb, 0xceb688, 0xa1875b, 0xc4b8a2, 0x9aabc0, 0x63809f, 0xa28b5f, 0x75603d};
  if (OUT == 0) for (int i = 0; i < 9; i++) mz(y[i], G_YUN); else if (OUT == 1) for (int i = 0; i < 3; i++) mz(v[i], G_YUN); else if (OUT == 2) for (int i = 0; i < 3; i++) mz(k[i], G_YUN); else if (OUT == 4) for (int i = 0; i < 10; i++) mz(o[i], G_YUN);   // son beşi ilmek aralarının gölgesi
  
  static const unsigned e[] = {0x978b85, 0xaaa39d, 0xf1ece3, 0x1b191f, 0x141218, 0xb9b3ae}; for (int i = 0; i < 6; i++) mz(e[i], G_EV);
}
static v3 tonu(int id, int b) {   // b: 0 gölge .. 3 ışık. Gölge mora, ışık sarıya kayar
  if (id < OZELSAY) { if (id == O_IRIS || id == O_IRISKOYU || id == O_GOZBEBEK || id == O_CIZGI || id == O_AKI || id == O_DUDAK) return MZ[id].c; }
  static const float dl[4] = {-.170f, -.075f, 0, .045f}, da[4] = {.012f, .006f, 0, -.002f}, db[4] = {-.026f, -.012f, 0, .004f}; Ok o = okl(MZ[id].c); float k = o.l < .35f ? .55f : 1; o.l = cl(o.l + dl[b] * k * (o.l > .85f ? .95f : 1), .10f, .985f); o.a += da[b]; o.b += db[b]; return oklrgb(o);
}
typedef struct { int id, yer; float isik, z, k; } Orn;   // yer: hangi parça (iç çizgiler için); k: evin içindeki karanlık
enum { D_GOZ, D_MASKE, D_GRI, D_ACIK, D_PEMBE, D_BEYAZ, D_KULAK, D_KULAKDIP, D_PATI };
static int dobbyteni(v3 p, v3 q, int bas, int yer) {   // Dobby'nin rengi sade bölgelere ayrılır, tüysüz teninde benek kalmaz
  float s, t; int sg; if (!bas) { torso(p, &s, &sg); v3 R = torsoRest(p, s, sg);
    if (yer == 6) return D_GRI; if (yer >= 2 && yer < 6) { legd(p, yer - 2, &t); if (pawd(p, yer - 2) < .006f) return D_PATI; if (yer < 4) return t > 1.36f && t < 1.92f ? D_GRI : D_PEMBE; return t > 1.72f && t < 2.5f ? D_ACIK : D_PEMBE; }
    if (s > G.S[4] - .02f) return R.y > .035f ? D_ACIK : D_PEMBE; return R.y > .055f ? D_ACIK : D_PEMBE; }
  float az = fabsf(q.z); if (whitep(q) * ss(.09f, .13f, q.x) > .5f || (q.x > .10f && q.y < -.072f && q.z < 0)) return D_BEYAZ;
  float g = len(V((q.x - EX) * .6f, q.y - EY + .004f, (az - EZ) * .92f)), b = len(V((q.x - .115f) * .5f, (q.y + .008f) * .88f, az * .66f)); if (q.x > .02f && g < .047f) return D_GOZ; if (q.x > .03f && (b < .062f || g < .058f)) return D_MASKE;
  if (q.y < -.062f && q.x < .12f) return D_PEMBE; if (az > .088f && q.y < .02f && q.x < .10f) return D_ACIK; return D_GRI;
}
static int ornekle(v3 o, v3 rd, Orn *r) {
  float t = 0; int m = 0, hit = 0; for (int i = 0; i < 110; i++) { float d = map(mad(o, rd, t), 0, &m); if (d < .0012f) { hit = 1; break; } t += d * .85f; if (t > 6) break; } if (!hit) return 0;
  v3 p = mad(o, rd, t); int q; static const float k[4][3] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}}; v3 n = V(0, 0, 0); float e = .006f; for (int i = 0; i < 4; i++) { v3 K = V(k[i][0], k[i][1], k[i][2]); n = mad(n, K, map(mad(p, K, e), 0, &q)); } n = nrm(n);
  ISIKTA = PENCERE; v3 KL = nrm(V(-.42f, .80f, .56f)); float ndl = dot(n, KL), sh = ndl > -.1f ? shadow(mad(p, n, .012f), KL) : 0, ao = occl(p, n); ISIKTA = 0; r->isik = .62f * sat((ndl + .30f) / 1.30f) * mixf(.30f, 1, sh) + .38f * ao * (.55f + .45f * n.y) + .06f; r->z = t; r->k = 1;
  if (HOUSE && p.z < .32f && m != WALL && m != ROOF && m != DONUT && m != CUSH && m != PELUS) { float a = ss(-.24f, .30f, p.z); r->k = a * a; }
  v3 hq = headq(p); r->yer = 0; float s, x; int sg; float bd = torso(p, &s, &sg); for (int i = 0; i < 4; i++) if (len(sub(p, G.lc[i])) < G.lr[i] + .06f) { float d = legd(p, i, &x); if (d < bd - .004f && x > (i < 2 ? .35f : .15f)) { bd = d; r->yer = 2 + i; } } { float d = taild(p, &x); if (d < bd && x > .08f) { bd = d; r->yer = 6; } }
  float kn = 9, ka = 0, kl = 0; int bas = 0; if (len(hq) < .50f) { int hm; float hd = headd(p, &hm, 0); if (hd < bd + .006f) { bas = 1; float ke = eard(hq, &kn, &ka, &kl); r->yer = ke < .02f && ka > .12f ? (hq.z < 0 ? 8 : 9) : 7; if (ke > .02f) ka = -1; } }
  if (m == SKIN) {
    v3 c = V(0, 0, 0); int dob = KD.desen == DOBBY, dn = dob ? dobbyteni(p, hq, bas, r->yer) : 0; if (!bas) { if (!dob) c = bodycol(p); }
    else { float sp, gl, th = 0; if (!dob) c = headcol(p, hq, &sp, &gl, &th); float az = fabsf(hq.z);
      if (ka > .10f) { if (kn > 0 && fabsf(kl) < .74f && ka < .90f) { dn = ka < .34f && fabsf(kl) < .45f ? D_KULAKDIP : D_KULAK; c = hex(0xc98878); } else { dn = D_GRI; if (!dob) c = posta(p, tuyyeri(p)); } }
      float u, l, a; eyeframe(hq, &u, &l, &a); float el = len(V(hq.x - EX, hq.y - EY, az - EZ)), ap = aperture(u, l);
      if (ell(V(hq.x - .2085f, hq.y + .0200f, hq.z), .0135f, .0135f, .0205f) < .0040f) { r->id = O_BURUN; return 1; }
      if (el < .064f && a > 0 && G.p.eye < .30f && fabsf(u + .004f) < .0075f && fabsf(l) < .046f) { r->id = O_CIZGI; return 1; }   // kapalı göz: tek çizgi
      if (el < .066f && a > 0 && G.p.eye >= .30f && ap > 0 && ap < .0085f && u > -.004f) { r->id = O_CIZGI; return 1; }           // üst göz kapağı
      if (hq.x > .13f && G.p.jaw < .1f) { float yl = -.0660f - .0095f * sinf(PI * sat(az / .062f)); if (az < .046f && fabsf(hq.y - yl) < .0052f) { r->id = O_DUDAK; return 1; } } }
    r->id = dob ? OZELSAY + dn : enyakin(c, dn == D_KULAK || dn == D_KULAKDIP ? G_KULAK : G_DERI); return 1; }
  if (m == WOOL) { v3 R; float tk; int tr; float dT = torso(p, &s, &sg); woold(p, dT, &R, &tk, &tr, 1); float ph = atan2f(R.z, R.y); v3 c;
    if (OUT == 1) c = tr ? hex(0x242126) : fmodf(fabsf(ph) * 20 / (2 * PI) + 100.25f, 1.f) < .5f ? hex(0xc6c1ad) : hex(0x9a9484);
    else if (OUT == 2) c = tr && (tk < .055f || tk > .93f) ? hex(0x242126) : tr ? hex(0x4a4934) : hex(0x5d5c44);
    else if (OUT == 4) { float u = (R.x - .9f * sqrtf(R.y * R.y + R.z * R.z)) / .044f, row = floorf(u), v = floorf(ph * 22 / (2 * PI) + .5f * fmodf(fabsf(row), 2)); float q1 = noise(V(row * .62f + 7.3f, v * .55f + 3.1f, 3.5f)), q2 = noise(V(row * 1.7f + 40.2f, v * 1.9f + 8.4f, 9.5f)), t1 = q1 * .6f + q2 * .4f; int no = t1 > .62f ? 2 : t1 > .545f ? 1 : t1 < .36f ? 4 : t1 < .43f ? 3 : 0; r->id = MZN - 16 + no + (u - row < .34f ? 5 : 0); if (r->yer >= 7) r->yer = 0; return 1; }   // iri ilmekler
    else c = tr ? hex(0x25222c) : wool(tk, ph, R);
    r->id = enyakin(c, G_YUN); if (tk >= 2 && r->yer == 0) r->yer = 2; if (tk < 2 && r->yer >= 7) r->yer = 0; return 1; }
  if (m == EYE) { float az = hq.z < 0 ? -1 : 1; v3 c = nrm(V(hq.x - EX, hq.y - EY, hq.z - az * EZ)), g = nrm(V(.93f, .02f + G.p.gazey, az * .33f + G.p.gaze)), L = nrm(cross(V(0, 1, 0), g)), U = cross(g, L); float x1 = dot(c, L), y1 = dot(c, U), z1 = dot(c, g), rr = sqrtf(x1 * x1 + y1 * y1), pw = .75f + .25f * G.p.pupil, pd = len(V(x1 / (.12f + .30f * pw), y1 / (.32f + .12f * pw), 0)); r->yer = 7; r->id = z1 > 0 && pd < 1 ? O_GOZBEBEK : rr > .80f || y1 > .30f ? O_IRISKOYU : O_IRIS; return 1; }
  if (m == MOUTH) { r->id = hq.x > .10f && G.p.tongue > .2f ? O_DIL : O_AGIZ; r->yer = 7; return 1; } if (m == TOOTH) { r->id = O_DIS; r->yer = 7; return 1; }
  if (m == STICK) { int tp; stickd(p, &tp); r->id = tp == 1 ? O_KREM : tp == 2 ? O_ODUL2 : tp == 3 ? O_ODUL3 : O_ODUL1; r->yer = 10; return 1; }
  r->yer = 20 + (m > 90 ? 9 : m); float sheen, sp = 0, gl = 0;
  if (m >= CGOVDE && m <= CDUGME) { r->id = enyakin(cihazRenk(p, m, &sp, &gl, &sheen), G_CIHAZ); if (m == CLED) r->isik = .80f; return 1; }
  if ((m >= PCERCEVE && m <= PMANZARA) || m == PKALORIFER || m == PASKI) { if (m == PMANZARA) { r->id = enyakin(manzara(p.x, p.y - TH), G_PEN); r->isik = .62f; return 1; } r->id = enyakin(pencereRenk(p, m, &sp, &gl, &sheen), G_PEN); return 1; }   // manzara kendi ışığıyla: tonu değişmez
  v3 c = housecol(p, m, &sheen); int E = MZN - 6;
  if (m == WALL || m == CUSH) r->id = okl(c).l < .42f ? E + 3 : E; else if (m == ROOF) { r->id = E + 1; r->isik += .34f * (.55f - worley(V(p.x * 9, p.y * 9, p.z * 9))); } else if (m == DONUT) { r->id = okl(c).l < .35f ? E + 3 : E + 2; r->isik += .16f * (.5f - worley(V(p.x * 14, p.y * 14, p.z * 14))); } else if (m == PELUS) { r->id = E + 2; r->isik = .62f + (p.y > CMY ? .30f : .0f) * (maxf(fabsf(p.x - CMX), fabsf(p.y - CMY)) > CMR - .02f); } else if (m == INSIDE) r->id = E + 4; else r->id = E + 5;
  return 1;
}
static void pixelart(const char *an, int fr, int cnt, int dir, int W, int H, float S, float cx, float base, unsigned char *I) {
  enum { SS = 4 }; HOUSE = 0; CATON = 1; PENCERE = 0; CIHAZ = 0; OX = OY = OZ = 0; SADE = 1; Pose P = pose(an, fr, cnt); P.eye *= 1.30f; if (P.eye > .30f) P.eye = maxf(P.eye, .85f); P.pupil = maxf(P.pupil, .55f); rig(P, dir < 0); if (!MZN) paletKur();
  int n = W * H, *id = malloc(n * sizeof(int)), *yer = malloc(n * sizeof(int)), *b = malloc(n * sizeof(int)), *y2 = malloc(n * sizeof(int)); float *isik = malloc(n * sizeof(float)), *z = malloc(n * sizeof(float)), *kr = malloc(n * sizeof(float));
#pragma omp parallel for schedule(dynamic, 2)
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int i = y * W + x; id[i] = -1; z[i] = 1e9f; yer[i] = -1; isik[i] = 0; kr[i] = 1;
    { float u = (x + .5f - W * .5f) / S + cx, v = (H - base - y - .5f) / S, t = 0; v3 o = add(add(mul(cR, u), mul(cU, v)), mul(cD, -3)); int var = 0; for (int j = 0; j < 80 && t < 6; j++) { int m; float d = map(mad(o, cD, t), 0, &m); if (d < .9f / S) { var = 1; break; } t += d * .85f; } if (!var) continue; }
    Orn s[SS * SS]; int k = 0; for (int j = 0; j < SS * SS; j++) { float u = (x + (j % SS + .5f) / SS - W * .5f) / S + cx, v = (H - base - y - (j / SS + .5f) / SS) / S; v3 o = add(add(mul(cR, u), mul(cU, v)), mul(cD, -3)); if (ornekle(o, cD, s + k)) k++; }
    if (k * 2 < SS * SS) continue;
    float en = -1; int e = -1; for (int j = 0; j < k; j++) { float oy = 0; for (int q = 0; q < k; q++) if (s[q].id == s[j].id) oy += s[q].id == O_CIZGI || s[q].id == O_BURUN || s[q].id == O_GOZBEBEK ? 1.7f : s[q].id == O_DUDAK ? 1.4f : s[q].id == O_IRIS || s[q].id == O_IRISKOYU ? 1.3f : 1; if (oy > en) { en = oy; e = s[j].id; } }
    int c = 0; float zz = 1e9f; int say[40] = {0}, py = 0; kr[i] = 0; for (int j = 0; j < k; j++) if (s[j].id == e) { isik[i] += s[j].isik; kr[i] += s[j].k; c++; zz = minf(zz, s[j].z); if (++say[s[j].yer] > say[py]) py = s[j].yer; } id[i] = e; isik[i] /= c; kr[i] /= c; z[i] = zz; yer[i] = py; }
  for (int i = 0; i < n; i++) { float l = isik[i]; b[i] = l < .34f ? 0 : l < .53f ? 1 : l < .88f ? 2 : 3; }
#define KOM(i, x, y, d) const int yy = (y) + ((d) / 3) - 1, xx = (x) + ((d) % 3) - 1; if ((d) == 4 || xx < 0 || yy < 0 || xx >= W || yy >= H) continue; const int i = yy * W + xx
  for (int tur = 0; tur < 2; tur++) {   // tek kalan pikseller komşusuna katılır
    memcpy(y2, id, n * sizeof(int)); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; if (id[i] < OZELSAY) continue; int ay = 0, en = 0, e = id[i]; for (int d = 0; d < 9; d++) { KOM(j, x, y, d); if (id[j] == id[i]) ay++; else if (id[j] >= OZELSAY && MZ[id[j]].grup == MZ[id[i]].grup) { int c = 0; for (int f = 0; f < 9; f++) { KOM(q, x, y, f); c += id[q] == id[j]; } if (c > en) { en = c; e = id[j]; } } } if (ay < 2 && en > 2) y2[i] = e; } memcpy(id, y2, n * sizeof(int));
    memcpy(y2, b, n * sizeof(int)); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; if (id[i] < 0) continue; int c[4] = {0}, t = 0; for (int d = 0; d < 9; d++) { KOM(j, x, y, d); if (id[j] >= 0) { c[b[j]]++; t++; } } if (c[b[i]] < 3) { int e = b[i]; for (int q = 0; q < 4; q++) if (c[q] > c[e]) e = q; y2[i] = e; } } memcpy(b, y2, n * sizeof(int)); }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; y2[i] = b[i]; if (id[i] >= OZELSAY && (MZ[id[i]].grup == G_DERI || MZ[id[i]].grup == G_KULAK) && b[i] > 0) for (int d = 0; d < 9; d++) { KOM(j, x, y, d); if (!(d & 1)) continue; if (id[j] >= OZELSAY && MZ[id[j]].grup == G_YUN) y2[i] = b[i] - 1; } } memcpy(b, y2, n * sizeof(int));   // giysinin tene düşen gölgesi
  memset(I, 0, n * 4);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; unsigned char *o = I + 4 * i; v3 c; static const int kx[4] = {-1, 1, 0, 0}, ky[4] = {0, 0, -1, 1};
    if (id[i] < 0) { int var = 0; for (int d = 0; d < 4; d++) { int xx = x + kx[d], yy = y + ky[d]; if (xx >= 0 && yy >= 0 && xx < W && yy < H && id[yy * W + xx] >= 0) var = 1; } if (!var) continue; c = MZ[O_CIZGI].c; }   // dış çizgi
    else { int ic = 0; for (int d = 0; d < 4; d++) { int xx = x + kx[d], yy = y + ky[d]; if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue; int j = yy * W + xx; if (id[j] >= 0 && yer[j] != yer[i] && z[i] - z[j] > .035f) ic = 1; }   // öndeki parçanın çevresine iç çizgi
      if (id[i] < OZELSAY && id[i] != O_ODUL1) ic = 0; if (ic) { Ok k = okl(tonu(id[i], 0)); k.l = maxf(k.l * .60f, .14f); k.a *= .8f; k.b *= .8f; c = oklrgb(k); } else c = tonu(id[i], b[i]); 
      if (kr[i] < .75f) { float k = kr[i] < .06f ? .10f : kr[i] < .22f ? .30f : kr[i] < .48f ? .55f : .80f; if (id[i] == O_IRIS || id[i] == O_AKI) k = maxf(k, .55f); Ok q = okl(c); q.l = mixf(.13f, q.l, k); q.a *= k; q.b *= k; c = oklrgb(q); } }
    o[0] = 255 * powf(c.x, 1 / 2.2f) + .5f; o[1] = 255 * powf(c.y, 1 / 2.2f) + .5f; o[2] = 255 * powf(c.z, 1 / 2.2f) + .5f; o[3] = 255; }
  if (CATON && G.p.eye > .35f) for (int s = -1; s < 2; s += 2) {   // gözündeki parıltı: hep aynı yerde tek piksel
    v3 g = nrm(V(.93f, .02f + G.p.gazey, s * .33f + G.p.gaze)), q = add(V(EX, EY, s * EZ), mul(g, .046f)), w = add(G.hc, mul(add(add(mul(G.hf, q.x), mul(G.hu, q.y)), mul(G.hr, q.z)), HS)); int x = (int)floorf((dot(w, cR) - cx) * S + W * .5f), y = (int)floorf(H - base - dot(w, cU) * S);
    int en = -1; float d0 = 9; for (int j = -2; j <= 1; j++) for (int i = -2; i <= 1; i++) { int xx = x + i, yy = y + j; if (xx < 1 || yy < 1 || xx >= W || yy >= H) continue; int k = yy * W + xx; if (id[k] == O_GOZBEBEK || id[k] == O_IRISKOYU || id[k] == O_IRIS) { float d = fabsf(i + 1.f) + fabsf(j + 1.f); if (d < d0) { d0 = d; en = k; } } } if (en >= 0) { I[4 * en] = 250; I[4 * en + 1] = 252; I[4 * en + 2] = 255; } }
  if (HOUSE) { unsigned char k[4][3]; for (int j = 0; j < 4; j++) { v3 c = j ? tonu(MZN - 4, j) : tonu(MZN - 6, 0); if (!j) c = mul(c, .62f); k[j][0] = 255 * powf(c.x, 1 / 2.2f) + .5f; k[j][1] = 255 * powf(c.y, 1 / 2.2f) + .5f; k[j][2] = 255 * powf(c.z, 1 / 2.2f) + .5f; } adPiksel(I, W, H, S, cx, base, k); }
  SADE = 0; free(id); free(yer); free(b); free(y2); free(isik); free(z); free(kr);
}
