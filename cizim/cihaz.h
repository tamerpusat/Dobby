// Sıcak cihaz: videolarından birinde ses arayüzünün üstüne kıvrılmış uyukluyordu. Koyu metal bir kutu,
// ön yüzünde yavaşça parlayıp sönen mavi-mor bir ışık ve iki küçük düğme. Üstü CIHAZY yüksekliğinde.
#pragma once
static float cihazd(v3 p, int *m) {
  float d = kutu(p, -.040f, CIHAZY * .5f, -.010f, .560f, CIHAZY * .5f, .300f, .030f); *m = CGOVDE;
  if (d > .08f) return d;
  float led = kutu(p, -.110f, CIHAZY * .40f, .288f, .360f, .015f, .010f, .008f); if (led < d) { d = led; *m = CLED; }
  for (int i = 0; i < 2; i++) { float x = .355f + .085f * i, r = hypotf(p.x - x, p.y - CIHAZY * .48f) - .024f, k = maxf(r, fabsf(p.z - .300f) - .022f); if (k < d) { d = k; *m = CDUGME; } }
  return d;
}
static v3 cihazRenk(v3 p, int m, float *spec, float *gl, float *sheen) {
  if (m == CLED) { float t = ss(-.45f, .22f, p.x); return mul(mix3(hex(0x3f6dff), hex(0xa452ff), t), .95f + .30f * sinf(CIHAZFAZ + p.x * 3)); }
  if (m == CDUGME) { *spec = .45f; *gl = 40; return hex(0xbdbac4); }
  *spec = .22f; *gl = 30; *sheen = .10f; float n = noise(V(p.x * 8, p.y * 300, p.z * 300));
  return mul(p.y > CIHAZY - .012f ? hex(0x4a4852) : hex(0x35333b), .92f + .16f * n);
}
