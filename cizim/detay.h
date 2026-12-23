// "Daha gerçekçi" görünüm (gcc -DDETAYLI). Diğer görünümler derlenirken DETAY 0'dır; onların kareleri değişmez.
// Derinin kıvrımları, benekli süet deri, kedi gözü, kenardaki ince tüy ve yere düşen gölge burada.
#pragma once

static __thread float SON_TOHUM;   // son vurulan noktanın, hayvanın üstüne yapışık tohumu (tüyler titremesin)

// yumuşak bir deri katı: dipte dar ve yumuşak bir oluk, arada yuvarlak sırt. Dönen -0.7..0.3; *dip 0..1 oluğun dibi
INL float kat(float ph, float *dip) { float f = sqrtf(fabsf(sinf(ph)) + .035f) - .187f; f = sat(f * 1.17f); *dip = (1 - f) * (1 - f); return f - .72f; }

// Kıvrımlar. Dönen değer yalnızca ışıkta kullanılan yükseklik (dışarı artı); *cukur 0..1 oluk dibi (renk orada biraz koyulaşır)
static float kirisik(v3 p, float *cukur) {
  v3 q = headq(p); float az = fabsf(q.z), r = 0, c = 0, d0;
  if (len(q) < .30f) {
    float m = ss(.045f, .080f, q.y) * (1 - ss(.090f, .130f, az)) * ss(-.12f, -.02f, q.x) * (1 - ss(.125f, .158f, q.x));   // alın: burnun üstünden yelpaze gibi açılan katlar
    if (m > 0) { float w = noise(V(q.x * 17, q.y * 17, q.z * 17)) * 4.2f + noise(mul(q, 52)) * .8f; float k = kat(atan2f(q.z, q.y + .030f) * 13.5f + w, &d0), v = .35f + .65f * ss(.34f, .66f, noise(V(q.x * 24 + 5, q.y * 24, q.z * 30))); r += m * v * .0050f * k; c += m * v * d0 * 1.1f; }
    m = ss(.102f, .125f, q.x) * (1 - ss(.165f, .190f, q.x)) * (1 - ss(.014f, .032f, az)) * ss(-.002f, .018f, q.y);   // burun kökünde iki üç ince kat
    if (m > 0) { float k = kat(q.y * 175 - q.x * 50 + noise(mul(q, 40)) * 2.4f, &d0); r += m * .0016f * k; c += m * d0 * .5f; }
    float e = len(V(q.x - EX, q.y - EY, az - EZ));
    m = ss(.061f, .070f, e) * (1 - ss(.090f, .115f, e)) * (1 - ss(-.040f, -.012f, q.y - EY));   // göz altında yaylar
    if (m > 0) { float k = kat(e * 175 + noise(mul(q, 30)) * 2.6f, &d0); r += m * .0016f * k; c += m * d0 * .45f; }
    m = ss(.072f, .100f, az) * (1 - ss(-.005f, .035f, q.y)) * ss(-.11f, -.05f, q.x) * (1 - ss(.070f, .110f, q.x));   // yanaktan ağız köşesine
    if (m > 0) { float k = kat((q.y + q.x * .45f) * 115 + noise(mul(q, 19)) * 4.2f, &d0), v = ss(.35f, .65f, noise(mul(q, 12))); r += m * v * .0026f * k; c += m * v * d0 * .6f; }
  }
  float s = 0; int sg = 0; float d = torso(p, &s, &sg);
  if (d < .06f) {
    v3 R = giysiyeri(p); s = R.x; float L = G.S[5];
    float nk = ss(G.S[3] + .02f, G.S[4] + .03f, s) * (1 - ss(L - .030f, L, s));   // boyun: kalın, yumuşak boğumlar
    if (nk > 0) { float v = .25f + .75f * ss(.40f, .66f, noise(V(R.x * 9 + 3, R.y * 9, R.z * 9))); float k = kat(s * 112 + noise(V(R.x * 15, R.y * 13, R.z * 13)) * 7.6f + R.y * 27, &d0); r += nk * v * .0030f * k; c += nk * v * d0 * .6f; }
    float yama = ss(.58f, .80f, noise(V(R.x * 7 + 11, R.y * 7, R.z * 7))) * (1 - nk) * (1 - .8f * ss(-.02f, .09f, R.y));   // göğüs, yan, karın: yer yer
    if (yama > 0) { float k = kat((R.x * 1.35f + R.y * .9f) * 66 + noise(mul(R, 11)) * 9.5f + noise(mul(R, 27)) * 2.6f, &d0); r += yama * .0024f * k; c += yama * d0 * .45f; }
    r += .0009f * (noise(mul(R, 70)) - .5f) * 2;   // derinin hafif dalgası
  }
  for (int i = 0; i < 4; i++) {
    float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .05f) continue; float t, lk = legd(p, i, &t); if (lk > .03f) continue;
    v3 w = sub(p, G.leg[i][1]); v3 bk = V(t * 6 + i * 3, dot(w, G.lat) * 24, dot(w, G.up) * 24);
    float j = fabsf(t - 1); if (j < .36f) { float k = kat(t * 30 + noise(bk) * 3.4f, &d0), m = (1 - ss(.08f, .36f, j)) * ss(.28f, .62f, noise(mul(bk, .7f))); r += m * .0025f * k; c += m * d0 * .5f; }   // dirsek, diz
    j = fabsf(t - 2); if (j < .24f) { float k = kat(t * 42 + noise(mul(bk, 1.3f)) * 3.0f, &d0), m = 1 - ss(.05f, .24f, j); r += m * .0017f * k; c += m * d0 * .45f; }   // bilek
    if (pawd(p, i) < .006f) { v3 f = sub(p, G.leg[i][3]); float x = dot(f, G.pf[i]); float g = 1 - ss(0, .0042f, fabsf(x - .047f - .002f * sinf(dot(f, G.pl[i]) * 290))); r -= .0014f * g; c += g * .40f; }   // parmak boğumu
  }
  float tt; if (len(sub(p, G.tc)) < G.trr + .05f && taild(p, &tt) < .010f && tt < .42f) { float k = kat(tt * 105 + noise(mul(p, 30)) * 2.5f, &d0), m = 1 - ss(.18f, .42f, tt); r += m * .0022f * k; c += m * d0 * .45f; }   // kuyruk kökü
  if (cukur) *cukur = sat(c);
  return r;
}

// kulak içinin ince damarları ve patilerin soluk rengi
static v3 ayrinti_renk(v3 p, v3 c) {
  v3 q = headq(p);
  if (len(q) < .46f) { float n, a, l, e = eard(q, &n, &a, &l); if (e < .018f && a > .02f && n > 0) { float s = q.z < 0 ? 3 : 11, w = noise(V(a * 9, l * 4, s)) * .8f; float ana = 1 - ss(0, .030f, fabsf(noise(V(a * 3.2f + w, l * 6.5f, s + 1)) - .5f)), ince = 1 - ss(0, .022f, fabsf(noise(V(a * 9 + w, l * 13, s + 5)) - .5f)); float m = ss(.02f, .20f, a) * (1 - ss(.55f, .92f, a)) * (1 - ss(.60f, .95f, fabsf(l))); c = mix3(c, hex(0x8c4640), m * (ana * .42f + ince * .20f)); } }
  for (int i = 0; i < 4; i++) { if (len(sub(p, G.lc[i])) - G.lr[i] > .05f || pawd(p, i) > .004f) continue; v3 f = sub(p, G.leg[i][3]); float x = dot(f, G.pf[i]), z = dot(f, G.pl[i]), y = dot(f, G.pu[i]);
    c = mix3(c, mul(had(c, V(.92f, .93f, .98f)), .93f), .8f); float ara = fabsf(z / .0215f - floorf(z / .0215f + .5f)); if (x > .030f) c = mix3(c, mul(c, .55f), 1 - ss(.0f, .13f, ara)); if (x > .076f && y < .015f) c = hex(0x5e3a36); break; }
  return c;
}

// Süet deri: pembe ve boz alacalar, çiller, ince tane. Koordinat vücuda yapışık olduğu için yürürken kaymaz. n de hafifçe pürtüklenir.
static v3 suet(v3 p, v3 c, v3 *n) {
  Tuy h = tuyyeri(p); v3 k = h.yer == 0 ? h.r : h.yer == 1 ? h.r : h.yer == 6 ? V(h.t * 1.1f, p.y - G.tc.y, 0) : V(h.r.x * .2f, h.r.y, h.r.z); k = add(k, V(h.yer * 7.3f, h.yer * 3.1f, 0));
  float a = fbm(mul(k, 15)), b = fbm(add(mul(k, 9), V(5, 2, 8))), cil = ss(.72f, .82f, noise(mul(k, 95))) * ss(.46f, .66f, noise(add(mul(k, 11), V(3, 3, 3)))), tane = noise(mul(k, 230)), iri = noise(mul(k, 46));
  float yuz = h.yer == 1 ? ss(.08f, .15f, k.x - 7.3f) : 0;   // burun ve ağız çevresi sade kalsın
  c = had(c, mix3(V(1, 1, 1), V(1.035f, .97f, .96f), ss(.50f, .74f, a) * (1 - yuz)));
  c = had(c, mix3(V(1, 1, 1), V(.86f, .85f, .88f), ss(.56f, .80f, b) * (1 - .7f * yuz)));
  c = mul(c, (1 - .15f * cil * (1 - .6f * yuz)) * (.94f + .12f * tane) * (.965f + .07f * iri));
  SON_TOHUM = ih((int)floorf(k.x * 130), (int)floorf(k.y * 130), (int)floorf(k.z * 130));
  float e = .13f; v3 kk = mul(k, 175); *n = nrm(add(*n, V(e * (noise(kk) - .5f), e * (noise(add(kk, V(31, 17, 5))) - .5f), e * (noise(add(kk, V(7, 61, 43))) - .5f))));
  return c;
}

// Kedi gözü: ışınsal lifli iris, ince bilezik, koyu dış halka, dikey göz bebeği, kapağın gölgesi
static v3 goz_detay(v3 p) {
  v3 q = headq(p); float s = q.z < 0 ? -1 : 1; v3 c = nrm(V(q.x - EX, q.y - EY, q.z - s * EZ)); float gy = G.p.gaze, gp = G.p.gazey; v3 g = nrm(V(.93f, .02f + gp, s * .33f + gy)); v3 L = nrm(cross(V(0, 1, 0), g)), U = cross(g, L);
  float x = dot(c, L), y = dot(c, U), z = dot(c, g), r = sqrtf(x * x + y * y), an = atan2f(y, x); float pw = G.p.pupil, pd = len(V(x / (.092f + .27f * pw), y / (.44f + .09f * pw), 0));
  float lif = noise(V(cosf(an) * 22, sinf(an) * 22, r * 4)) * .55f + noise(V(cosf(an) * 55, sinf(an) * 55, r * 9)) * .45f;
  v3 ic = hex(0xd8e9ef), orta = hex(0xaecbe0), dis = hex(0x7c9dbb), kenar = hex(0x2a3a48);
  if (KD.desen != DOBBY) { v3 E = KD.goz; ic = mix3(E, V(1, 1, .7f), .35f); orta = E; dis = mul(E, .50f); kenar = mul(E, .08f); }
  v3 o = mix3(ic, orta, ss(.20f, .46f, r)); o = mix3(o, dis, ss(.48f, .80f, r)); o = mul(o, .62f + .76f * lif);
  float bil = 1 - ss(0, .085f, fabsf(r - .36f - .09f * (noise(V(cosf(an) * 8, sinf(an) * 8, 2)) - .5f))); o = mix3(o, mix3(o, V(.82f, .80f, .62f), .7f), bil * .55f);
  o = mix3(o, kenar, .85f * ss(.78f, .92f, r)); o = mix3(o, hex(0x6f5a56), ss(.93f, 1.0f, r)); if (z < 0) o = hex(0x6f5a56);
  o = mix3(hex(0x0f151d), o, ss(.82f, 1.14f, pd));
  float u, l, a; eyeframe(q, &u, &l, &a); float k = l / (.047f * OR_GOZ), w = maxf(1 - k * k, 0), H1 = (.0262f + .0050f * k) * OR_GOZ * G.p.eye * powf(w, .55f);
  o = mul(o, .40f + .60f * ss(-.001f, .014f, H1 - u)); o = mul(o, .68f + .32f * ss(.0f, .007f, .019f * w + u));
  return o;
}

// gözde yuvarlak iki küçük ışık yansıması (dikdörtgen pencere yerine)
static v3 goz_isik(v3 n, v3 rd) {
  v3 rf = mad(rd, n, -2 * dot(rd, n)); v3 a = nrm(add(add(mul(cR, -.40f), mul(cU, .52f)), mul(cD, -.75f))), b = nrm(add(add(mul(cR, .34f), mul(cU, -.20f)), mul(cD, -.92f)));
  float w = ss(.966f, .990f, dot(rf, a)) * 1.35f + ss(.991f, .998f, dot(rf, b)) * .22f; float gok = ss(.05f, .75f, dot(rf, cU)) * .10f;
  return V(w + gok * .75f, w + gok * .88f, w * 1.03f + gok);
}

// ---- Dobby'nin kendi boyası (fotoğraflarından): soluk, hafif pembe ten; boz-leylak sırt; boz maske; sol dudağının
// üstünde beyaz leke; sol kalçasında küçük beyaz benek; ön kollarında düzensiz boz yamalar ----
static v3 bas_detay(v3 p, v3 q, float *spec, float *gl, float *thin) {
  float az = fabsf(q.z), zl = -q.z, f = noise(mul(q, 30)), f2 = noise(mul(q, 90));
  v3 SOLUK = hex(0xb3a6a2), BOZ = hex(0x766e6c), KOYU = hex(0x463d3c), ORTA = hex(0x625856), PEMBE = hex(0xbba5a0);
  v3 c = mix3(SOLUK, hex(0xa89c99), ss(.35f, .75f, f));
  // alın: gözlerin arasından kulaklara doğru açılan boz üçgen
  float alin = ss(.02f, .06f, q.y) * (1 - ss(.064f - .22f * maxf(q.y - .05f, 0), .098f - .22f * maxf(q.y - .05f, 0), az + (f - .5f) * .030f)) * ss(-.03f, .03f, q.x);
  c = mix3(c, BOZ, alin * (.92f - .40f * ss(.10f, .17f, q.y)));
  // gözlerin çevresi ve burun kemiği: en koyu yer
  float goz = 1 - ss(.048f, .086f, len(V((q.x - EX) * .55f, (q.y - EY + .006f) * 1.12f, (az - EZ) * .90f)) + (f - .5f) * .020f);
  float h, kemik = 1 - ss(.016f, .040f, seg(q, V(.212f, -.012f, 0), V(.120f, .048f, 0), .002f, .006f, &h) + (f2 - .5f) * .008f);
  c = mix3(c, ORTA, goz * .92f * ss(.02f, .09f, q.x)); c = mix3(c, KOYU, maxf(kemik * .92f, goz * (1 - ss(.040f, .070f, len(V(q.x - EX, (q.y - EY) * 1.2f, az - EZ + .022f)))) * .8f) * ss(.04f, .10f, q.x));
  // burnun iki yanı (bıyık yastıkları) ve çene
  float yastik = 1 - ss(.026f, .050f, len(V((q.x - .165f) * .8f, q.y + .040f, az - .028f)) + (f - .5f) * .014f), cene = 1 - ss(.028f, .046f, len(V(q.x - .140f, q.y + .100f, q.z * .8f)));
  c = mix3(c, ORTA, yastik * .88f * ss(.09f, .13f, q.x)); c = mix3(c, ORTA, cene * .75f * ss(.08f, .12f, q.x));
  c = mix3(c, PEMBE, .85f * ss(.055f, .100f, -q.y) * (1 - ss(.07f, .13f, q.x)));   // gerdan
  // beyaz leke: sol bıyık yastığından dudağa, burnun yanından sol göze doğru sivrilir
  float n1 = (noise(mul(q, 75)) - .5f) * .0075f, l1 = len(V((zl - .034f) / .031f, (q.y + .052f) / .024f, 0)) - 1, l2 = seg(V(zl, q.y, 0), V(.032f, -.046f, 0), V(.028f, .016f, 0), .0208f, .0030f, &h);
  float leke = minf(l1 * .024f, l2) + n1; leke = maxf(leke, .0042f - zl + .10f * maxf(q.y + .030f, 0)); float beyaz = (1 - ss(-.0016f, .0016f, leke)) * ss(.10f, .14f, q.x);
  c = mix3(c, hex(0xe8e1db), beyaz);
  float tane = noise(mul(q, 360)); c = mul(c, .955f + .09f * tane);
  // kulaklar
  float n, a, l, e = eard(q, &n, &a, &l);
  if (e < .022f && a > -.04f) {
    float w = ss(-.04f, .12f, a) * (1 - ss(.003f, .020f, e)); v3 sirt = mix3(hex(0x8a7c79), hex(0x625654), ss(.45f, 1.f, a));
    if (n > 0) { v3 ic = mix3(hex(0xa89794), hex(0xb5a3a1), ss(.05f, .6f, a)); ic = mix3(ic, hex(0x7f6563), (1 - ss(.08f, .55f, a)) * (1 - ss(.2f, .8f, fabsf(l)))); ic = mix3(ic, hex(0x6f6260), ss(.58f, .96f, fabsf(l)) * .9f); ic = mix3(ic, hex(0x645856), ss(.70f, 1.f, a) * .7f); sirt = ic; *thin = w * .48f * (1 - ss(.8f, 1.f, fabsf(l)) * .5f); }
    else *thin = w * .16f;
    c = mix3(c, sirt, w);
  }
  // burun
  if (ell(V(q.x - .2085f, q.y + .0200f, q.z), .0135f, .0135f, .0205f) < .0022f) {
    c = hex(0x2a2120); float t = noise(mul(q, 330)); c = mul(c, .70f + 1.0f * t); c = mix3(c, hex(0x5a4240), .30f * ss(.004f, .010f, q.y + .024f)); *spec = .34f; *gl = 26;
    if (len(V(q.x - .219f, (q.y + .0245f) * 1.25f, (az - .0098f) * .8f)) < .0066f) c = hex(0x050303); if (az < .0012f && q.y < -.018f) c = hex(0x0b0808); }
  // ağız: burundan inen çizgi, iki yana hafif aşağı; bıyık yastıklarında noktalar
  if (q.x > .13f) {
    float yl = -.0668f - .0040f * sinf(PI * sat(az / .046f)) - .26f * maxf(az - .030f, 0), dl = fabsf(q.y - yl), w = (1 - ss(.0006f, .0026f, dl)) * (1 - ss(.044f, .058f, az));
    if (G.p.jaw < .1f) { c = mix3(c, hex(0x3b2a28), w * .80f); c = mix3(c, hex(0x8f625c), .30f * (1 - ss(.002f, .008f, yl - q.y)) * ss(.0f, .002f, yl - q.y) * (1 - ss(.030f, .050f, az))); }
    if (q.y < -.034f && q.y > yl) c = mix3(c, hex(0x2c2322), (1 - ss(.0005f, .0020f, az)) * .75f);
    for (int j = 0; j < 3; j++) for (int i = 0; i < 4; i++) { float d = hypotf(q.y - (-.040f - .0085f * j - .0022f * i), az - (.017f + .0095f * i + .002f * j)); c = mix3(c, mul(c, .62f), 1 - ss(.0008f, .0020f, d)); }
  }
  // göz kenarı: ince koyu sürme
  float u, lz, ax; eyeframe(q, &u, &lz, &ax); float el = len(V(q.x - EX, q.y - EY, az - EZ)); if (el < .060f * OR_GOZ && ax > 0) { float ap = aperture(u, lz); c = mix3(c, hex(0x342b2b), (1 - ss(.0007f, .0040f, fabsf(ap))) * .88f); }
  return c;
}
static v3 govde_detay(v3 p) {
  float s = 0, t, tb; int sg = 0; float dT = torso(p, &s, &sg); v3 R = giysiyeri(p); s = R.x; float f = fbm(V(R.x * 8 + 3, R.y * 8, R.z * 8));
  v3 PEMBE = hex(0xbca9a4), SOLUK = hex(0xb3a8a7), BOZ = hex(0x968d8e), YAMA = hex(0x8c8283), PATI = hex(0xbd9f98), c;
  c = mix3(SOLUK, BOZ, ss(-.01f, .11f, R.y) * ss(.30f, .66f, f + .10f));          // sırt ve yanlar boz-leylak
  c = mix3(c, PEMBE, ss(-.02f, -.11f, R.y + (f - .5f) * .05f));                      // karın
  if (s > G.S[4] - .02f) c = mix3(c, mix3(PEMBE, SOLUK, ss(.0f, .07f, R.y)), ss(G.S[4] - .02f, G.S[4] + .03f, s));   // boyun
  float om = ss(.60f, .70f, noise(V(R.x * 10, R.y * 10, R.z * 10 + 3))) * ss(G.S[2], G.S[3], s) * (1 - ss(G.S[4], G.S[4] + .03f, s)) * ss(-.07f, .02f, R.y); c = mix3(c, YAMA, om * .75f);   // omuzda yama
  float kal = hypotf(s - (G.S[0] + .075f), R.y - .030f) + (noise(V(R.x * 70, R.y * 70, R.z * 70)) - .5f) * .030f;                  // sol kalçadaki beyaz benek
  if (R.z < -.06f) c = mix3(c, hex(0xcdc5c4), 1 - ss(.012f, .030f, kal));
  int bi = -1; float bd = dT, bt = 0; for (int i = 0; i < 4; i++) { float b = len(sub(p, G.lc[i])) - G.lr[i]; if (b > .1f) continue; float k = legd(p, i, &t); if (k < bd) { bd = k; bi = i; bt = t; } }
  if (bi >= 0) {
    v3 w = sub(p, G.leg[bi][1]); float n = fbm(V(w.x * 19 + bi * 7, w.y * 13, w.z * 19)), g; v3 b = mix3(PEMBE, SOLUK, noise(V(bt * 5, bi, 2)));
    if (bi < 2) g = ss(.50f, .60f, n) * ss(.55f, 1.35f, bt) * (1 - ss(1.60f, 2.25f, bt)); else g = ss(.55f, .66f, n) * ss(1.10f, 1.80f, bt) * (1 - ss(2.20f, 2.70f, bt));
    b = mix3(b, YAMA, g * .9f); b = mix3(b, PATI, ss(2.25f, 2.75f, bt) * .80f); if (bi >= 2 && bt < 1) b = mix3(c, b, ss(.2f, 1.f, bt));
    float pw = pawd(p, bi); if (pw < .004f) { v3 q = sub(p, G.leg[bi][3]); float x = dot(q, G.pf[bi]), z = dot(q, G.pl[bi]); b = mix3(b, PATI, .7f); float gp = fabsf(fmodf(z / .0225f + 10.f, 1.f)); gp = minf(gp, 1 - gp); if (x > .022f && fabsf(z) < .035f) b = mix3(b, hex(0x8a6260), (1 - ss(.0f, .16f, gp)) * .55f); }
    c = mix3(c, b, ss(-.005f, .055f, dT - bd));
  }
  float td = taild(p, &tb); if (td < bd) c = mix3(mix3(c, BOZ, .6f), hex(0x8a7d7b), ss(.0f, .25f, tb));
  return mul(c, .96f + .08f * noise(mul(p, 140)));
}

// Kenarlardaki ince tüy: sfenksin derisi şeftali gibidir. M: piksel derisi mi (1), T: vücuda yapışık tohum
static void kenar_tuyu(int W, int H, float S, float base, unsigned char *I, const unsigned char *M, const float *T) {
  unsigned char *A = malloc((size_t)W * H); for (int i = 0; i < W * H; i++) A[i] = I[4 * i + 3];
  float boy = S / 480.f;
  int yson = (int)(H - base - .035f * S); if (yson > H - 3) yson = H - 3;   // yere değen kenarda tüy gölgeyi kirletmesin
  for (int y = 3; y < yson; y++) for (int x = 3; x < W - 3; x++) {
    int i = y * W + x; if (A[i] < 190 || !M[i]) continue;
    float gx = (float)A[i - 2] - A[i + 2], gy = (float)A[i - 2 * W] - A[i + 2 * W], g = sqrtf(gx * gx + gy * gy); if (g < 110) continue;
    float t = T[i], h1 = ih((int)(t * 9973), 1, 2), h2 = ih((int)(t * 7919), 3, 4), h3 = ih((int)(t * 6101), 5, 6); if (h1 > .55f) continue;
    float an = atan2f(gy, gx) + (h2 - .5f) * 1.5f, L = (2.0f + 3.6f * h3) * boy, dx = cosf(an), dy = sinf(an); float renk[3]; for (int c = 0; c < 3; c++) renk[c] = I[4 * i + c] * .68f + (c == 0 ? 238 : c == 1 ? 222 : 212) * .32f;
    int n = (int)(L * 2) + 1;
    for (int j = 1; j <= n; j++) {
      float s = (float)j / n, px = x + dx * L * s, py = y + dy * L * s; int ix = (int)floorf(px), iy = (int)floorf(py); float fx = px - ix, fy = py - iy;
      for (int m = 0; m < 4; m++) { int ax = ix + (m & 1), ay = iy + (m >> 1); if (ax < 0 || ay < 0 || ax >= W || ay >= H || A[ay * W + ax] > 200) continue;
        float cv = ((m & 1) ? fx : 1 - fx) * ((m >> 1) ? fy : 1 - fy) * .19f * (1 - .7f * s); unsigned char *o = I + 4 * (ay * W + ax); float oa = o[3] / 255.f, na = cv + oa * (1 - cv); if (na < 1e-4f) continue;
        for (int c = 0; c < 3; c++) o[c] = cl((renk[c] * cv + o[c] * oa * (1 - cv)) / na, 0, 255); o[3] = 255 * na + .5f; }
    }
  }
  free(A);
}

// Yere düşen yumuşak gölge: kedinin altında kalan zemin ne kadar kapalıysa o kadar koyu, saydam
static void yer_golgesi(int W, int H, float S, float cx, float base, unsigned char *I) {
  if (cD.y > -1e-3f) return; enum { AD = 4 }; int y0 = (int)(H - base - .05f * S), y1 = (int)(H - base + .13f * S); if (y0 < 0) y0 = 0; if (y1 > H) y1 = H; if (y1 <= y0) return;
  int kw = W / AD + 2, kh = (y1 - y0) / AD + 2; float *G_ = calloc((size_t)kw * kh, sizeof(float));
#pragma omp parallel for schedule(dynamic, 2)
  for (int j = 0; j < kh; j++) for (int i = 0; i < kw; i++) {
    float u = (i * AD - W * .5f) / S + cx, v = (H - base - (y0 + j * AD)) / S; v3 o = add(add(mul(cR, u), mul(cU, v)), mul(cD, -3)); float t = (OY - o.y) / cD.y; v3 g = mad(o, cD, t);
    float occ = 0, top = 0, w = 1; int m; for (int k = 1; k <= 5; k++) { float h = .010f + .0075f * k * k; float d = map(V(g.x, OY + h, g.z), 0, &m); occ += sat((h * 1.25f - d) / h) * w; top += w; w *= .78f; }
    G_[j * kw + i] = sat(occ / top * 1.25f - .08f) * .36f;
  }
  for (int y = y0; y < y1; y++) for (int x = 0; x < W; x++) {
    float fx = (float)x / AD, fy = (float)(y - y0) / AD; int i = (int)fx, j = (int)fy; fx -= i; fy -= j;
    float a = mixf(mixf(G_[j * kw + i], G_[j * kw + i + 1], fx), mixf(G_[(j + 1) * kw + i], G_[(j + 1) * kw + i + 1], fx), fy); a *= ss(0, .05f * S, (float)(y1 - y)); if (a < .006f) continue;
    unsigned char *o = I + 4 * (y * W + x); float oa = o[3] / 255.f, sa = a * (1 - oa), na = oa + sa; if (na < 1e-4f) continue; static const float R[3] = {44, 30, 26};
    for (int c = 0; c < 3; c++) o[c] = cl((o[c] * oa + R[c] * sa) / na, 0, 255); o[3] = 255 * na + .5f;
  }
  free(G_);
}
