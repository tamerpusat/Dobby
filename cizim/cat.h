// small vector and noise toolkit + the pose of Dobby
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265f
#define INL static inline __attribute__((always_inline))
typedef struct { float x, y, z; } v3;
INL v3 V(float x, float y, float z) { v3 r = {x, y, z}; return r; }
INL v3 add(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
INL v3 sub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
INL v3 mul(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
INL v3 had(v3 a, v3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
INL v3 mad(v3 a, v3 b, float s) { return V(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
INL float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
INL v3 cross(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
INL float len(v3 a) { return sqrtf(dot(a, a)); }
INL v3 nrm(v3 a) { return mul(a, 1.f / (len(a) + 1e-9f)); }
INL float minf(float a, float b) { return a < b ? a : b; }
INL float maxf(float a, float b) { return a > b ? a : b; }
INL float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
INL float sat(float x) { return cl(x, 0, 1); }
INL float mixf(float a, float b, float t) { return a + (b - a) * t; }
INL v3 mix3(v3 a, v3 b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
INL float ss(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
INL float smin(float a, float b, float k) { float h = maxf(k - fabsf(a - b), 0) / k; return minf(a, b) - h * h * k * .25f; }
INL float smax(float a, float b, float k) { return -smin(-a, -b, k); }
INL float ih(int x, int y, int z) { unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)z * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffffff) / 16777216.f; }
static float noise(v3 p) {
  float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z); int X = (int)fx, Y = (int)fy, Z = (int)fz;
  float u = p.x - fx, v = p.y - fy, w = p.z - fz; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); w = w * w * (3 - 2 * w);
  return mixf(mixf(mixf(ih(X, Y, Z), ih(X + 1, Y, Z), u), mixf(ih(X, Y + 1, Z), ih(X + 1, Y + 1, Z), u), v),
              mixf(mixf(ih(X, Y, Z + 1), ih(X + 1, Y, Z + 1), u), mixf(ih(X, Y + 1, Z + 1), ih(X + 1, Y + 1, Z + 1), u), v), w);
}
INL float fbm(v3 p) { return noise(p) * .55f + noise(mul(p, 2.03f)) * .28f + noise(mul(p, 4.1f)) * .17f; }
static float worley(v3 p) {   // distance to the nearest point: tufts of wool
  int X = (int)floorf(p.x), Y = (int)floorf(p.y), Z = (int)floorf(p.z); float m = 9;
  for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) for (int k = -1; k < 2; k++) {
    int a = X + i, b = Y + j, c = Z + k; v3 q = V(a + ih(a, b, c) - p.x, b + ih(a + 57, b, c) - p.y, c + ih(a, b + 113, c) - p.z);
    float d = dot(q, q); if (d < m) m = d; }
  return sqrtf(m);
}
INL v3 hex(unsigned c) { float r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f; return V(powf(r, 2.2f), powf(g, 2.2f), powf(b, 2.2f)); }

typedef struct {   // all floats, so that two poses can be blended
  v3 pelvis, chest, neck, head; float arch;
  float hyaw, hpitch, hroll;          // the head, against the body
  v3 paw[4]; float ppitch[4], pyaw[4]; // front near, front far, hind near, hind far ("near" = z > 0)
  v3 tail[3]; float tcurl;
  float eye, jaw, tongue, earback, earfold, eartw, gaze, gazey, pupil, breathe, byaw, lift, broll, treat;
} Pose;
typedef struct {
  v3 J[6]; float R[6], S[6]; v3 up, lat;
  v3 C[16], CT[16]; float CS[16];     // omurganın yumuşak eğrisi: giysinin deseni buna göre yerleşir, eğilince kaymaz
  v3 leg[4][4], pf[4], pu[4], pl[4], lc[4]; float lr[4];
  v3 T[13]; v3 hc, hf, hu, hr; v3 tc; float trr;
  v3 bf, bu, bl;
  Pose p; int mirror, yerde; float duz;   // duz: yan yatarken yere değen yer düzleşir
} Rig;
typedef struct { float skin, wool, eye, house; } Dist;
// "Daha gerçekçi" görünüm ayrı derlenir (gcc -DDETAYLI): gerçek Dobby'nin oranları. Diğer görünümler derlenirken
// bunların hepsi 1'dir ve DETAY dalları koda hiç girmez, o yüzden eski kareler aynen kalır.
#ifdef DETAYLI
#define HS 1.08f          // baş gövdeye göre küçük
#define OR_GOZ .90f       // göz boyu
#define OR_KULAK 1.07f    // kulak boyu
#define OR_KULAKEN 1.05f  // kulak eni
#define OR_BACAK .90f     // ön bacak kalınlığı
#define OR_BUT .97f       // arka bacak (butlar kaslı)
#define OR_KUYRUK .84f    // kuyruk kalınlığı
#else
#define HS 1.16f
#define OR_GOZ 1.f
#define OR_KULAK 1.f
#define OR_KULAKEN 1.f
#define OR_BACAK 1.f
#define OR_BUT 1.f
#define OR_KUYRUK 1.f
#endif
