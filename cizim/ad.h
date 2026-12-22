// Evin duvarındaki adı: kalbi ve penceresi gibi siyah kumaştan. Kare çizildikten sonra duvarın üstüne işlenir.
#pragma once
#define ADX .680f   // ortası, taban çizgisi ve harf boyu
#define ADY .754f
#define ADB .122f
#define ADZ .290f   // duvarın önü
static float adUzaklik(float x, float y) {   // yuvarlak uçlu, tek kalınlıkta harflere uzaklık
  float u = (x - ADX) / ADB + 1.79f, v = (y - ADY) / ADB, d = 9, h; v += .045f * (u - 1.79f) * (u - 1.79f); if (u < -.4f || u > 4 || v < -.8f || v > 1.5f) return 9;   // hafif bir yay: çatının eğimine uyar
#define CIZ(ax, ay, bx, by) d = minf(d, seg(V(u, v, 0), V(ax, ay, 0), V(bx, by, 0), 0, 0, &h))
#define HALKA(cx) d = minf(d, fabsf(sqrtf((u - (cx)) * (u - (cx)) + (v - .30f) * (v - .30f)) - .25f))
  CIZ(.09f, .05f, .09f, .97f); for (int i = 0; i < 12; i++) { float t = i / 12.f, k = (i + 1) / 12.f, a = 1 - t, b = 1 - k; CIZ(.09f + .76f * 3 * a * t, .05f + .92f * (a * a * a + 3 * a * a * t), .09f + .76f * 3 * b * k, .05f + .92f * (b * b * b + 3 * b * b * k)); }   // D
  HALKA(1.11f); CIZ(1.62f, .05f, 1.62f, .97f); HALKA(1.87f); CIZ(2.38f, .05f, 2.38f, .97f); HALKA(2.63f); CIZ(3.10f, .55f, 3.32f, .05f); CIZ(3.54f, .55f, 3.24f, -.17f); CIZ(3.24f, -.17f, 3.11f, -.26f);   // o b b y
  return (d - .092f) * ADB;
}
static void adGercek(unsigned char *I, int W, int H, float S, float cx, float base) {
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float k = 0; for (int j = 0; j < 16; j++) { float u = (x + (j % 4 + .5f) / 4 - W * .5f) / S + cx, v = (H - base - y - (j / 4 + .5f) / 4) / S; v3 o = add(mul(cR, u), mul(cU, v)); v3 p = mad(o, cD, (ADZ - o.z) / cD.z); k += adUzaklik(p.x, p.y) < 0; }
    if (k > 0) { unsigned char *q = I + 4 * (y * W + x); static const float r[3] = {.185f, .188f, .225f}; for (int c = 0; c < 3; c++) q[c] = q[c] * (1 - k / 16 * (1 - r[c])) + .5f; } }
}
// piksel görünümlerinde harfler elle dizildi
static const char *const ADI[] = {
  "######..        ##.... ##....       ",
  "##..###.        ##.... ##....       ",
  "##...##.        ##.... ##....       ",
  "##...##. .####. #####. #####. ##..##",
  "##...##. ##..## ##..## ##..## ##..##",
  "##...##. ##..## ##..## ##..## ##..##",
  "##...##. ##..## ##..## ##..## ##..##",
  "##..###. ##..## ##..## ##..## .#####",
  "######.. .####. #####. #####. ....##",
  "                              ##..##",
  "                              .####."};
static void adPiksel(unsigned char *I, int W, int H, float S, float cx, float base, const unsigned char *renk) {
  v3 p = V(ADX, ADY, ADZ); int x0 = (int)floorf((dot(p, cR) - cx) * S + W * .5f) - 18, y0 = (int)floorf(H - base - dot(p, cU) * S) - 8;
  for (int j = 0; j < 11; j++) for (int i = 0; ADI[j][i]; i++) if (ADI[j][i] == '#') { int x = x0 + i, y = y0 + j; if (x < 0 || y < 0 || x >= W || y >= H) continue; unsigned char *q = I + 4 * (y * W + x); q[0] = renk[0]; q[1] = renk[1]; q[2] = renk[2]; q[3] = 255; }
}
