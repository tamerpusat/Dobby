#include "tahmin.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
enum { K = 4 };
static float uzak(const float *a, const float *b) { float t = 0; for (int c = 0; c < 3; c++) t += (a[c] - b[c]) * (a[c] - b[c]); return t; }
static float isik(const float *m) { return .3f * m[0] + .59f * m[1] + .11f * m[2]; }
static float doygun(const float *m) { return fmaxf(m[0], fmaxf(m[1], m[2])) - fminf(m[0], fminf(m[1], m[2])); }
static unsigned onalti(const float *m) { return (unsigned)m[0] << 16 | (unsigned)m[1] << 8 | (unsigned)m[2]; }
int kedi_tahmin(float (*x)[3], int n, char *cikti, int boy) {
  if (n < 200) return 0; float m[K][3]; int say[K] = {0}, s[K] = {0, 1, 2, 3};
  for (int k = 0; k < K; k++) { float en = -1; for (int t = 0; t < n; t += 7) { float d = k ? 1e9f : fabsf(x[t][0] + x[t][1] + x[t][2] - 380); for (int j = 0; j < k; j++) d = fminf(d, uzak(x[t], m[j])); if (d > en) { en = d; memcpy(m[k], x[t], sizeof m[k]); } } }
  for (int tur = 0; tur < 20; tur++) { double t[K][4] = {{0}}; for (int i = 0; i < n; i++) { int e = 0; for (int k = 1; k < K; k++) if (uzak(x[i], m[k]) < uzak(x[i], m[e])) e = k; for (int c = 0; c < 3; c++) t[e][c] += x[i][c]; t[e][3]++; } for (int k = 0; k < K; k++) if ((say[k] = (int)t[k][3])) for (int c = 0; c < 3; c++) m[k][c] = t[k][c] / t[k][3]; }
  for (int i = 0; i < K; i++) for (int j = i + 1; j < K; j++) if (say[s[j]] > say[s[i]]) { int t = s[i]; s[i] = s[j]; s[j] = t; }
  int ak = -1, kara = -1, turuncu = -1; for (int k = 0; k < K; k++) if (say[k] > n * .10) { if (isik(m[k]) > 175 && doygun(m[k]) < 60) ak = k; if (isik(m[k]) < 75) kara = k; if (m[k][0] > m[k][2] + 60 && isik(m[k]) > 80 && isik(m[k]) < 185) turuncu = k; }
  int d = 1, a = s[0], k1 = a, k2 = s[1], k3 = s[2]; for (int k = 0; k < K; k++) if (k != a && say[k] > n * .05 && isik(m[k]) < isik(m[k2]) && isik(m[k]) < isik(m[a]) - 22) k2 = k;   // çizgiler çoğu zaman en koyu, ama az yer tutan renktir
  if (ak >= 0 && kara >= 0 && turuncu >= 0) { d = 4; k1 = ak; k2 = kara; k3 = turuncu; } else if (ak >= 0 && kara >= 0) { d = 3; k1 = kara; k2 = ak; } else if (isik(m[a]) > 150 && kara >= 0 && say[kara] < n * .35) { d = 5; k2 = kara; } else if (fabsf(isik(m[a]) - isik(m[k2])) > 22) { d = 2; if (isik(m[k2]) > isik(m[k1])) { int t = k1; k1 = k2; k2 = t; } }
  snprintf(cikti, (size_t)boy, "tuy=1 desen=%d kulak=0.74 k1=%06x k2=%06x k3=%06x goz=9aa84a burun=b9736a", d, onalti(m[k1]), onalti(m[k2]), onalti(m[k3])); return 1;
}
