// Bir kedinin bütün hareketlerini bu bilgisayarda çizer ve sprite sheet yapar. İnternete çıkmaz.
//   kediyap onizle "<kedi>" <kıyafet> <hareket> <kare> <dosya.png> [ölçek]
//   kediyap yap "<kedi>" <kıyafet> <klasör> <parça> <toplam>        aynı anda birkaç parça çalıştırılır, hepsi bitince parca-*.txt birleştirilir
// <kedi>: "tuy=1 desen=2 kulak=.74 k1=a08a70 k2=3d3128 k3=c77a35 goz=9aa84a burun=b9736a" (boşsa Dobby)
#define KUTUPHANE
#include "dobby.c"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO_HDR
#include "stb_image_write.h"
enum { OLCEK = 240, TEK = 120, KE = 500, KB = 424, KT = 88, EE = 672, EB = 432, ET = 27, P = 4, AS = 72, AE = 156, AB = 128, AT = 26, AEE = 202, AEB = 130, AET = 8 };   // A..: pixel art, bir birim 72 piksel
#define KX -.075f
#define EVX -.012f
static const struct { const char *ad; int n, fps, dongu, ev, yer; } HAREKET[] = {   // yer: 1 pencere ve kalorifer yatağı (yalnız sağa dönük)
  {"walk",16,18,1,0},{"stand",12,8,1,0},{"turn",6,14,0,0},{"sitdown",7,14,0,0},{"sit",28,9,1,0},{"watch",9,1,0,0},{"yawn",16,10,0,0},{"happy",16,11,0,0},{"lick",20,11,0,0},{"treat",10,12,1,0},{"stretch",18,10,0,0},{"liedown",7,12,0,0},{"loaf",20,8,1,0},{"doze",8,8,0,0},{"sleep",16,7,1,0},{"drape",20,8,1,0},{"held",10,10,1,0},{"crouch",5,14,0,0},{"stalk",16,14,1,0},{"leap",12,22,0,0},{"land",6,14,0,0},{"swat",18,14,0,0},{"house",1,1,0,1},{"hin",17,13,0,1},{"hpeek",20,8,1,1},{"hchin",16,7,1,1},{"harm",14,7,1,1},{"hside",18,7,1,1},{"hcene",8,10,0,1},{"hyan",10,10,0,1},{"hdon",20,12,0,1},
  {"sniff",20,10,0,0},{"groom",24,11,0,0},{"rub",20,11,0,0},{"paw",18,12,0,0},{"slowblink",16,8,0,0},{"flop",12,10,0,0},{"side",20,8,1,0},
  {"window",1,1,0,0,1},{"wup",18,14,0,0,1},{"wsit",20,5,1,0,1},{"wlook",15,10,0,0,1},{"wback",22,10,0,0,1},{"knead",24,8,0,0},{"wkus",32,7,0,0,1},{"kup",24,16,0,0,1},{"kuyku",16,4,1,0,1},{"kbak",16,8,0,0,1}};
enum { HSAY = sizeof HAREKET / sizeof *HAREKET };
typedef unsigned char u8;

// ---- piksel hâli: dörtte bire iner, renkleri palete çeker, çevresine koyu bir çizgi koyar ----
typedef struct { float l, a, b; } Lab;
static float lf(float t) { return t > .008856f ? cbrtf(t) : 7.787f * t + 16 / 116.f; }
static Lab lab(v3 c) { float x = (.412453f * c.x + .357580f * c.y + .180423f * c.z) / .950456f, y = .212671f * c.x + .715160f * c.y + .072169f * c.z, z = (.019334f * c.x + .119193f * c.y + .950227f * c.z) / 1.088754f; Lab o = {y > .008856f ? 116 * cbrtf(y) - 16 : 903.3f * y, 500 * (lf(x) - lf(y)), 200 * (lf(y) - lf(z))}; return o; }
static v3 rgb(Lab c) { float fy = (c.l + 16) / 116, fx = fy + c.a / 500, fz = fy - c.b / 200, x = fx > .2069f ? fx * fx * fx : (fx - 16 / 116.f) / 7.787f, y = c.l > 8 ? fy * fy * fy : c.l / 903.3f, z = fz > .2069f ? fz * fz * fz : (fz - 16 / 116.f) / 7.787f; x *= .950456f; z *= 1.088754f; return V(3.240479f * x - 1.53715f * y - .498535f * z, -.969256f * x + 1.875991f * y + .041556f * z, .055648f * x - .204043f * y + 1.057311f * z); }
static float dog(float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); } static float egr(float v) { v = sat(v); return v <= .0031308f ? v * 12.92f : 1.055f * powf(v, 1 / 2.4f) - .055f; }
static Lab ton(v3 g) { Lab o = lab(V(dog(g.x), dog(g.y), dog(g.z))); o.l = cl((o.l - 52) * 1.16f + 53, 0, 100); o.a *= 1.22f; o.b *= 1.22f; return o; }   // g: ekran renkleri
static void kucult(const u8 *I, int W, int H, v3 *c, float *m) {
  int w = W / P, h = H / P; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { v3 t = V(0, 0, 0); float a = 0; for (int j = 0; j < P; j++) for (int i = 0; i < P; i++) { const u8 *q = I + 4 * ((y * P + j) * W + x * P + i); float k = q[3] / 255.f; t = add(t, mul(V(powf(q[0] / 255.f, 2.2f), powf(q[1] / 255.f, 2.2f), powf(q[2] / 255.f, 2.2f)), k)); a += k; }
    m[y * w + x] = a / (P * P); t = mul(t, 1 / maxf(a, 1e-3f)); c[y * w + x] = V(powf(sat(t.x), 1 / 2.2f), powf(sat(t.y), 1 / 2.2f), powf(sat(t.z), 1 / 2.2f)); }
}
static Lab PAL[96]; static int PSAY;
static void ortala(const Lab *x, int n, int k) {   // k-means, hep aynı tohumla: bütün parçalar aynı paleti bulsun
  Lab *c = PAL + PSAY; unsigned z = 12345; if (n < k) return; c[0] = x[n / 2];
  for (int j = 1; j < k; j++) { float best = -1; for (int t = 0; t < 400; t++) { z = z * 1664525u + 1013904223u; const Lab *q = x + (z >> 4) % (unsigned)n; float d = 1e9f; for (int i = 0; i < j; i++) { float a = q->l - c[i].l, b = q->a - c[i].a, e = q->b - c[i].b; d = minf(d, a * a + 1.3f * (b * b + e * e)); } if (d > best) { best = d; c[j] = *q; } } }
  for (int tur = 0; tur < 14; tur++) { double s[64][4] = {{0}}; for (int i = 0; i < n; i++) { int e = 0; float d = 1e9f; for (int j = 0; j < k; j++) { float a = x[i].l - c[j].l, b = x[i].a - c[j].a, g = x[i].b - c[j].b, q = a * a + 1.3f * (b * b + g * g); if (q < d) { d = q; e = j; } } s[e][0] += x[i].l; s[e][1] += x[i].a; s[e][2] += x[i].b; s[e][3]++; } for (int j = 0; j < k; j++) if (s[j][3] > 0) { c[j].l = s[j][0] / s[j][3]; c[j].a = s[j][1] / s[j][3]; c[j].b = s[j][2] / s[j][3]; } }
  PSAY += k;
}
static void ayarla(int ev) { kamera(ev ? .20f : 0); }
static void kare(int h, int i, int yon, int ornek, u8 *I, float *Z) { ayarla(HAREKET[h].ev); if (HAREKET[h].ev) kareCiz(HAREKET[h].ad, i, HAREKET[h].n, 1, EE, EB, OLCEK, EVX, ET, ornek, I, Z); else kareCiz(HAREKET[h].ad, i, HAREKET[h].n, yon, KE, KB + (HAREKET[h].yer == 1 ? TEK : 0), OLCEK, KX * yon, KT, ornek, I, Z); }   // pencere daha yüksek
// tüneğin renkleri yalnız pencere hareketlerinde palete eklenir
static void paletEkle(const char *bos, int k, u8 *I, float *Z) { int boy = KB + (!strcmp(bos, "window") ? TEK : 0), w = KE / P, h = boy / P, n = 0; v3 *c = malloc(sizeof(v3) * w * h); float *m = malloc(sizeof(float) * w * h); Lab *x = malloc(sizeof(Lab) * w * h); ayarla(0); kareCiz(bos, 0, 1, 1, KE, boy, OLCEK, KX, KT, 1, I, Z); kucult(I, KE, boy, c, m); for (int i = 0; i < w * h; i++) if (m[i] > .95f) x[n++] = ton(c[i]); ortala(x, n, k); free(c); free(m); free(x); }
static void fark(u8 *f, const u8 *ev, int W, int H, float S, float alt, int esik, int kapi) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++, f += 4, ev += 4) { int d = 0; for (int c = 0; c < 4; c++) d |= abs(f[c] - ev[c]) > esik; if (!d || (kapi && (y < H - alt - .92f * S || x < W / 2 - 1.10f * S || x > W / 2 + .14f * S))) memset(f, 0, 4); else if (f[3] < 3) f[3] = 3; } }   // boş evden (ya da tünekten) farklı yerler saklanır; evde yalnız kapının çevresi
// tünek yavaşça belirir: tam kare ile yalnız kedinin karışımı (paketle.py'deki gibi)
static float gorunurluk(int i, int n, float bas, float son) { float t = sat(((float)i / (n - 1) - bas) / (son - bas)); return t * t * (3 - 2 * t); }
static void karistir(u8 *f, const u8 *kedi, int n, float a) { for (int i = 0; i < n; i++, f += 4, kedi += 4) { float fa = f[3] / 255.f, ka = kedi[3] / 255.f, al = a * fa + (1 - a) * ka; for (int c = 0; c < 3; c++) f[c] = cl((a * f[c] * fa + (1 - a) * kedi[c] * ka) / maxf(al, 1e-4f) + .5f, 0, 255); f[3] = cl(al * 255 + .5f, 0, 255); } }
static void serp(u8 *f, const u8 *kedi, int W, int H, float a) { static const u8 B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (!(a > (B[(y % 4) * 4 + x % 4] + .5f) / 16)) memcpy(f + 4 * (y * W + x), kedi + 4 * (y * W + x), 4); }   // piksel görünümlerde serpme desenle
static int pencere_klibi_ad(const char *a) { return !strcmp(a, "wsit") || !strcmp(a, "wlook") || !strcmp(a, "wback") || !strcmp(a, "wkus") || !strcmp(a, "kuyku") || !strcmp(a, "kbak"); }   // boş tüneğin üstüne konanlar
static int bul(const char *ad) { for (int i = 0; i < HSAY; i++) if (!strcmp(HAREKET[i].ad, ad)) return i; return -1; }
static void paletYap(u8 *I, float *Z) {
  static const struct { const char *ad; int i; } O[] = {{"walk", 3}, {"sit", 4}, {"yawn", 8}, {"lick", 8}, {"sleep", 3}, {"stand", 5}}; int en = EE / P * (EB / P), n = 0; v3 *c = malloc(sizeof(v3) * en); float *m = malloc(sizeof(float) * en); Lab *x = malloc(sizeof(Lab) * en * 8);
  for (unsigned k = 0; k < sizeof O / sizeof *O; k++) { kare(bul(O[k].ad), O[k].i, k & 1 ? -1 : 1, 1, I, Z); kucult(I, KE, KB, c, m); for (int i = 0; i < KE / P * (KB / P); i++) if (m[i] > .95f) x[n++] = ton(c[i]); }
  ortala(x, n, 40); n = 0; kare(bul("hpeek"), 3, 1, 1, I, Z); kucult(I, EE, EB, c, m); for (int i = 0; i < en; i++) if (m[i] > .95f) x[n++] = ton(c[i]); ortala(x, n, 12);
  static const u8 ek[][3] = {{230, 240, 248}, {20, 16, 20}, {245, 238, 230}, {210, 110, 110}}; for (int i = 0; i < 4; i++) PAL[PSAY++] = lab(V(dog(ek[i][0] / 255.f), dog(ek[i][1] / 255.f), dog(ek[i][2] / 255.f))); if (KD.desen != DOBBY) { PAL[PSAY++] = lab(KD.goz); PAL[PSAY++] = lab(mul(KD.goz, .45f)); } free(c); free(m); free(x);
}
static void pikselle(const u8 *I, int W, int H, u8 *o) {
  int w = W / P, h = H / P, n = w * h; v3 *c = malloc(sizeof(v3) * n); float *m = malloc(sizeof(float) * n); kucult(I, W, H, c, m); memset(o, 0, n * 4);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int i = y * w + x; u8 *q = o + 4 * i;
    if (m[i] > .5f) { v3 g = c[i], b = V(0, 0, 0); float t = 0; for (int j = -2; j < 3; j++) for (int k = -2; k < 3; k++) { int a = y + j, e = x + k; if (a < 0 || e < 0 || a >= h || e >= w || m[a * w + e] < .5f) continue; float s = expf(-(j * j + k * k) / 2.4f); b = add(b, mul(c[a * w + e], s)); t += s; } b = mul(b, 1 / t); if (m[i] > .9f) g = V(sat(g.x + (g.x - b.x) * .75f), sat(g.y + (g.y - b.y) * .75f), sat(g.z + (g.z - b.z) * .75f));
      Lab l = ton(g); int e = 0; float d = 1e9f; for (int j = 0; j < PSAY; j++) { float a = l.l - PAL[j].l, f = l.a - PAL[j].a, r = l.b - PAL[j].b, s = a * a + 1.3f * (f * f + r * r); if (s < d) { d = s; e = j; } } v3 r = rgb(PAL[e]); q[0] = 255 * egr(r.x) + .5f; q[1] = 255 * egr(r.y) + .5f; q[2] = 255 * egr(r.z) + .5f; q[3] = 255; }
    else if ((x && m[i - 1] > .5f) || (x < w - 1 && m[i + 1] > .5f) || (y && m[i - w] > .5f) || (y < h - 1 && m[i + w] > .5f)) { q[0] = 38; q[1] = 31; q[2] = 36; q[3] = 255; } }
  free(c); free(m);
}
// ---- kırpılmış sprite sheet ----
static int yapistir(u8 **f, int n, int W, int H, int px, int py, int pay, const char *dosya, FILE *liste, const char *bas) {
  int x0 = W, x1 = 0, y0 = H, y1 = 0; for (int k = 0; k < n; k++) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (f[k][4 * (y * W + x) + 3] > 2) { if (x < x0) x0 = x; if (x >= x1) x1 = x + 1; if (y < y0) y0 = y; if (y >= y1) y1 = y + 1; }
  if (x1 <= x0) { x0 = px; x1 = px + 1; y0 = py; y1 = py + 1; } /* hepsi boşsa tek nokta */ x0 = x0 > pay ? x0 - pay : 0; y0 = y0 > pay ? y0 - pay : 0; x1 = x1 + pay < W ? x1 + pay : W; y1 = y1 + pay < H ? y1 + pay : H; int w = x1 - x0, h = y1 - y0, st = (int)ceil(sqrt(n * (double)h / w)); if (st < 1) st = 1; if (st > n) st = n; int sr = (n + st - 1) / st;
  u8 *S = calloc((size_t)st * w * sr * h, 4); for (int k = 0; k < n; k++) for (int y = 0; y < h; y++) memcpy(S + 4 * ((size_t)(k / st * h + y) * st * w + (size_t)(k % st) * w), f[k] + 4 * ((y + y0) * W + x0), 4 * (size_t)w);
  int iyi = stbi_write_png(dosya, st * w, sr * h, 4, S, st * w * 4); free(S); fprintf(liste, "%s %d %d %d %d %d\n", bas, st, w, h, px - x0, py - y0); return iyi;
}
int main(int ac, char **av) {
  if (ac < 7) { fprintf(stderr, "kullanım: kediyap.c dosyasının başına bak\n"); return 1; } TILT = .07f; WIDE = 1; kedioku(av[2]); OUT = atoi(av[3]); u8 *I = malloc(EE * EB * 4); float *Z = malloc(sizeof(float) * EE * EB * 16);
  if (!strcmp(av[1], "onizle")) { float o = ac > 7 ? atof(av[7]) : 1; int h = bul(av[4]), W = KE * o, H = (KB + (h >= 0 && HAREKET[h].yer == 1 ? TEK : 0)) * o; if (h < 0 || o < .2f || o > 4) return 1; free(I); I = malloc((size_t)W * H * 4); free(Z); Z = malloc(sizeof(float) * W * H); int ev = HAREKET[h].ev; ayarla(ev); if (ev) return 1; kareCiz(av[4], atoi(av[5]), HAREKET[h].n, 1, W, H, OLCEK * o, KX, KT * o, 2, I, Z); return !stbi_write_png(av[6], W, H, 4, I, W * 4); }
  const char *kls = av[4]; int parca = atoi(av[5]), toplam = atoi(av[6]), sira = 0; char yol[1024], bas_[128]; snprintf(yol, sizeof yol, "%s/parca-%d.txt", kls, parca); FILE *liste = fopen(yol, "w"); snprintf(yol, sizeof yol, "%s/ilerleme-%d", kls, parca); FILE *iler = fopen(yol, "w"); if (!liste || !iler) return 1; paletYap(I, Z);
  u8 *evF = malloc(EE * EB * 4), *evG = malloc(EE / P * (EB / P) * 4), *evA = malloc(AEE * AEB * 4); { int h = bul("house"); kare(h, 0, 1, getenv("DOBBY_HIZLI") ? 1 : 3, evF, Z); pikselle(evF, EE, EB, evG); pixelart("house", 0, 1, 1, AEE, AEB, AS, -1.f / AS, AET, evA); }
  int hizli = getenv("DOBBY_HIZLI") != NULL;   // DOBBY_HIZLI: denemeler için, her hareketin tek karesi
  for (int h = 0; h < HSAY; h++) for (int y = 1; y > -2; y -= 2) {
    int ev = HAREKET[h].ev, yer = HAREKET[h].yer, n = HAREKET[h].n; const char *ad = HAREKET[h].ad;
    if (y < 0 && (ev || yer || !strcmp(ad, "turn"))) continue; if (sira++ % toplam != parca) continue;
    int W = ev ? EE : KE, H = ev ? EB : KB + (yer == 1 ? TEK : 0), px = ev ? EE / 2 : (int)lroundf(KE / 2 - KX * y * OLCEK), py = H - (ev ? ET : KT); u8 *f[32], *g[32], *a[32]; int aw = ev ? AEE : AE, ah = ev ? AEB : AB + (yer == 1 ? TEK * AS / OLCEK : 0); float ax = ev ? -1.f / AS : -6.f / AS * y; char yn = y > 0 ? 'r' : 'l';
    int renk = PSAY; if (yer) paletEkle("window", 14, I, Z);
    int beliren = !strcmp(ad, "wup") || !strcmp(ad, "kup"); float bas = 0, son = ad[0] == 'w' ? .45f : .28f;   // yalnız kedi (wupk, kupk) ile karıştırılır
    u8 *kf = malloc((size_t)W * H * 4), *kg = malloc(W / P * (H / P) * 4), *ka = malloc(aw * ah * 4);
    for (int i = 0; i < n; i++) { f[i] = malloc(W * H * 4); g[i] = malloc(W / P * (H / P) * 4); if (i && hizli) memcpy(f[i], f[0], W * H * 4); else kare(h, hizli ? n / 2 : i, y, hizli ? 1 : 3, f[i], Z);
      a[i] = malloc(aw * ah * 4); if (i && hizli) memcpy(a[i], a[0], aw * ah * 4); else pixelart(ad, hizli ? n / 2 : i, n, y, aw, ah, AS, ax, ev ? AET : AT, a[i]);
      pikselle(f[i], W, H, g[i]);
      if (beliren) { char k[8]; snprintf(k, sizeof k, "%sk", ad); float al = gorunurluk(i, n, bas, son); int q = hizli ? n / 2 : i; ayarla(0); kareCiz(k, q, n, y, W, H, OLCEK, KX * y, KT, hizli ? 1 : 3, kf, Z); pikselle(kf, W, H, kg); pixelart(k, q, n, y, aw, ah, AS, ax, AT, ka);
        karistir(f[i], kf, W * H, al); serp(g[i], kg, W / P, H / P, al); serp(a[i], ka, aw, ah, al); }
      fputc('.', iler); fflush(iler); }
    free(kf); free(kg); free(ka);
    if (ev && strcmp(ad, "house")) for (int i = 0; i < n; i++) { fark(f[i], evF, W, H, OLCEK, ET, 3, 1); fark(g[i], evG, W / P, H / P, OLCEK / (float)P, ET / (float)P, 0, 1); fark(a[i], evA, aw, ah, AS, AET, 0, 1); }
    if (pencere_klibi_ad(ad)) {   // yalnız boş tünekten farklı yerler
      u8 *tf = malloc((size_t)W * H * 4), *tg = malloc(W / P * (H / P) * 4), *ta = malloc(aw * ah * 4); ayarla(0); kareCiz("window", 0, 1, 1, W, H, OLCEK, KX, KT, hizli ? 1 : 3, tf, Z); pikselle(tf, W, H, tg); pixelart("window", 0, 1, 1, aw, ah, AS, -6.f / AS, AT, ta);
      for (int i = 0; i < n; i++) { fark(f[i], tf, W, H, OLCEK, 0, 3, 0); fark(g[i], tg, W / P, H / P, 0, 0, 0, 0); fark(a[i], ta, aw, ah, 0, 0, 0, 0); } free(tf); free(tg); free(ta); }
    PSAY = renk;
    snprintf(yol, sizeof yol, "%s/gercekci/%s_%c.png", kls, ad, yn); snprintf(bas_, sizeof bas_, "gercekci %s %c %d %d %d", ad, yn, n, HAREKET[h].fps, HAREKET[h].dongu); if (!yapistir(f, n, W, H, px, py, 2, yol, liste, bas_)) return 1;
    snprintf(yol, sizeof yol, "%s/piksel/%s_%c.png", kls, ad, yn); snprintf(bas_, sizeof bas_, "piksel %s %c %d %d %d", ad, yn, n, HAREKET[h].fps, HAREKET[h].dongu); if (!yapistir(g, n, W / P, H / P, (int)lroundf(px / (float)P), (int)lroundf(py / (float)P), 0, yol, liste, bas_)) return 1;
    snprintf(yol, sizeof yol, "%s/pixelart/%s_%c.png", kls, ad, yn); snprintf(bas_, sizeof bas_, "pixelart %s %c %d %d %d", ad, yn, n, HAREKET[h].fps, HAREKET[h].dongu); if (!yapistir(a, n, aw, ah, ev ? (int)lroundf(aw / 2 + (EVX - ax) * AS) : (int)lroundf(aw / 2 - ax * AS), ah - (ev ? AET : AT), 0, yol, liste, bas_)) return 1;
    for (int i = 0; i < n; i++) { free(f[i]); free(g[i]); free(a[i]); } fflush(liste);
  }
  fputs("tamam\n", liste); fclose(liste); fclose(iler); return 0;
}
