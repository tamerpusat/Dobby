// Evin duvarındaki adı ve penceresi: kapının çevresi gibi beyaz pelüşten işlenmiş
#pragma once
#define ADX .672f   // ortası, taban çizgisi ve harf boyu
#define ADY .672f
#define ADB .150f
#define ADZ .292f   // duvarın önü
#define CMX .665f   // pencerenin ortası ve yarı eni
#define CMY .400f
#define CMR .158f
static float adUzaklik(float x, float y) {   // harflerin orta çizgisine uzaklık
  float u = (x - ADX) / ADB + 1.83f, v = (y - ADY) / ADB, d = 9, h; v += .055f * (u - 1.83f) * (u - 1.83f); if (u < -.8f || u > 4.4f || v < -1 || v > 1.8f) return 9;   // hafif bir yay: çatının eğimine uyar
#define CIZ(ax, ay, bx, by) d = minf(d, seg(V(u, v, 0), V(ax, ay, 0), V(bx, by, 0), 0, 0, &h))
#define HALKA(cx) d = minf(d, fabsf(sqrtf((u - (cx)) * (u - (cx)) + (v - .32f) * (v - .32f)) - .265f))
  CIZ(.09f, .055f, .09f, .97f); for (int i = 0; i < 12; i++) { float t = i / 12.f, k = (i + 1) / 12.f, a = 1 - t, b = 1 - k; CIZ(.09f + .80f * 3 * a * t, .055f + .915f * (a * a * a + 3 * a * a * t), .09f + .80f * 3 * b * k, .055f + .915f * (b * b * b + 3 * b * b * k)); }   // D
  HALKA(1.16f); CIZ(1.66f, .055f, 1.66f, .97f); HALKA(1.925f); CIZ(2.43f, .055f, 2.43f, .97f); HALKA(2.695f); CIZ(3.17f, .58f, 3.40f, .06f); CIZ(3.63f, .58f, 3.32f, -.17f); CIZ(3.32f, -.17f, 3.17f, -.26f);   // o b b y
  return d * ADB;
}
static float camUzaklik(float x, float y) { float a = fabsf(x - CMX), b = fabsf(y - CMY), k = maxf(a, b); float ic = maxf(CMR - k, k - CMR), d = k > CMR ? sqrtf(maxf(a - CMR, 0) * maxf(a - CMR, 0) + maxf(b - CMR, 0) * maxf(b - CMR, 0)) : ic; if (k < CMR) d = minf(d, minf(a, b)); return d; }
static float pelus(v3 p) {   // yazının ve pencerenin kabarık yüzeyi
  if (p.x < .25f || p.x > 1.05f || p.y < .18f || p.y > .95f || p.z < ADZ - .10f) return 9; float z = p.z - ADZ; if (z > .14f) return z - .06f;
  float d = sqrtf(camUzaklik(p.x, p.y) * camUzaklik(p.x, p.y) + z * z) - .0235f; if (!SADE && p.y > ADY - .10f) { float a = adUzaklik(p.x, p.y); d = minf(d, sqrtf(a * a + z * z) - .0195f); }
  if (d < .03f && !SADE) { float w = worley(mul(p, 62)), w1 = worley(mul(p, 135)); d -= .0050f * (1 - w * w * 1.3f) + .0036f * (1 - w1 * w1 * 1.4f) + .003f * noise(mul(p, 230)) - .004f; } return d;
}
// pixel art'ta harfler elle dizildi: beyaz pelüş, altında gölgesi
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
static void adPiksel(unsigned char *I, int W, int H, float S, float cx, float base, const unsigned char renk[4][3]) {   // renk: gölge, alt, orta, üst
  v3 p = V(ADX, ADY, ADZ); int x0 = (int)floorf((dot(p, cR) - cx) * S + W * .5f) - 18, y0 = (int)floorf(H - base - dot(p, cU) * S) - 8;
  for (int tur = 0; tur < 2; tur++) for (int j = 0; j < 11; j++) for (int i = 0; ADI[j][i]; i++) if (ADI[j][i] == '#') for (int e = 0; e < (tur ? 1 : 2); e++) {
    int x = x0 + i + (tur ? 0 : e), y = y0 + j + (tur ? 0 : 1); if (x < 0 || y < 0 || x >= W || y >= H) continue; int alt = j == 10 || ADI[j + 1][i] != '#', ust = !j || ADI[j - 1][i] != '#'; const unsigned char *r = renk[tur ? alt ? 1 : ust ? 3 : 2 : 0]; unsigned char *q = I + 4 * (y * W + x); q[0] = r[0]; q[1] = r[1]; q[2] = r[2]; q[3] = 255; }
}
