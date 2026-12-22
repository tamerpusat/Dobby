#include "beyin.h"
#include <math.h>
#include <string.h>
#include <limits.h>
#define YURUME 194.0     // saniyede kaç birim: patileri kaymasın diye adımıyla aynı
#define YERCEKIMI 2600.0

static bool ayni(const char *a, const char *b) { return a && b && !strcmp(a, b); }
static int at_zar(Beyin *b, int n) { b->zar ^= b->zar << 13; b->zar ^= b->zar >> 17; b->zar ^= b->zar << 5; return (int)((b->zar >> 4) % (unsigned)n); }
static bool gece(Beyin *b) { int s = b->saat(); return s >= 23 || s < 7; }
bool ev_klibi(const char *k) { return ayni(k, "house") || ayni(k, "hin") || ayni(k, "hpeek") || ayni(k, "hchin") || ayni(k, "harm") || ayni(k, "hside") || ayni(k, "hcene") || ayni(k, "hyan") || ayni(k, "hdon"); }
bool beyin_evde(const Beyin *b) { return b->durus == EVDE; }
static bool iceride(const Beyin *b) { return b->mesgul ? b->simdi.sonra == EVDE : b->durus == EVDE; }   // girerken içeride, çıkarken dışarıda sayılır

// ---- plan ----
static void ekle(Beyin *b, const char *klip, int tekrar, Durus sonra, bool ters) { if (b->planSayisi >= 64) return; Adim a = {klip, ters, tekrar, sonra, false, 0, 0, false, false}; b->plan[b->planSayisi++] = a; }
static void son(Beyin *b, char ne) { if (b->planSayisi) b->plan[b->planSayisi - 1].bitince = ne; }
static void yuru(Beyin *b, double x) { ekle(b, "walk", INT_MAX, AYAKTA, false); if (b->planSayisi) { b->plan[b->planSayisi - 1].yuru = true; b->plan[b->planSayisi - 1].hedef = fmax(b->sol, fmin(b->sag, x)); } }
static Adim siradaki(Beyin *b) { Adim a = b->plan[0]; memmove(b->plan, b->plan + 1, sizeof(Adim) * (size_t)(--b->planSayisi)); return a; }
static void sil(Beyin *b) { b->planSayisi = 0; if (b->mesgul && b->simdi.yuru) { b->mesgul = false; b->durus = AYAKTA; } else if (b->mesgul && (b->simdi.tekrar > 1 || ayni(b->simdi.klip, "stalk"))) b->mesgul = false;
  if (b->pusuda) ekle(b, "crouch", 1, AYAKTA, true); else if (b->havada) ekle(b, "land", 1, AYAKTA, false); }   // av yarım kalırsa önce doğrulur
static Durus sonDurus(Beyin *b) { return b->planSayisi ? b->plan[b->planSayisi - 1].sonra : b->mesgul ? b->simdi.sonra : b->durus; }
// Ayaktan uykuya zıplamaz: her yol oturmaktan ve yatmaktan geçer.
static void gec(Beyin *b, Durus hedef) {
  int d = sonDurus(b); if (d == EVDE) return;
  for (; d < (int)hedef; d++) { if (d == AYAKTA) ekle(b, "sitdown", 1, OTURUYOR, false); else if (d == OTURUYOR) ekle(b, "liedown", 1, YATIYOR, false); else ekle(b, "doze", 1, UYUYOR, false); }
  for (; d > (int)hedef; d--) { if (d == UYUYOR) ekle(b, "doze", 1, YATIYOR, true); else if (d == YATIYOR) ekle(b, "liedown", 1, OTURUYOR, true); else ekle(b, "sitdown", 1, AYAKTA, true); }
}
// Evin içinde de pozdan poza zıplamaz: başını indirir, yana devrilir ya da içeri girip döner; kalkarken aynısını tersine yapar.
static const char *evGecisi(const char *hal) { return ayni(hal, "hchin") ? "hcene" : ayni(hal, "harm") ? "hyan" : ayni(hal, "hside") ? "hdon" : NULL; }
static void evdeDogrul(Beyin *b) {   // sil'den sonra: nasıl yatıyorsa oradan kapıya kalkar
  const char *k = b->mesgul ? b->simdi.klip : b->klip, *g = evGecisi(k); if (!g && !b->simdi.ters && (ayni(k, "hcene") || ayni(k, "hyan") || ayni(k, "hdon"))) g = k; if (g) ekle(b, g, 1, EVDE, true);
}
static void evdeUyu(Beyin *b) {
  static const char *hal[] = {"harm", "hchin", "hside"}; ekle(b, "hpeek", 2, EVDE, false);
  for (int i = 0, n = 2 + at_zar(b, 3); i < n; i++) { const char *h = hal[at_zar(b, 3)]; ekle(b, evGecisi(h), 1, EVDE, false); ekle(b, h, (gece(b) ? 14 : 6) + at_zar(b, 8), EVDE, false); ekle(b, evGecisi(h), 1, EVDE, true); ekle(b, "hpeek", 1 + at_zar(b, 2), EVDE, false); }
}
static void evdenCik(Beyin *b) { bool ev = iceride(b); sil(b); if (!ev) return; evdeDogrul(b); ekle(b, "hin", 1, AYAKTA, true); son(b, 'C'); ekle(b, "stand", 1, AYAKTA, false); }

// ---- insanların yaptıkları ----
void beyin_sev(Beyin *b) {
  if (iceride(b)) { sil(b); evdeDogrul(b); ekle(b, "hpeek", 2, EVDE, false); return; }
  if (b->durus == UYUYOR) { sil(b); gec(b, YATIYOR); ekle(b, "loaf", 1, YATIYOR, false); return; }
  sil(b); gec(b, OTURUYOR); ekle(b, "happy", 1, OTURUYOR, false); ekle(b, "sit", 1, OTURUYOR, false);
}
void beyin_odul(Beyin *b) { evdenCik(b); gec(b, OTURUYOR); ekle(b, "treat", 9, OTURUYOR, false); ekle(b, "happy", 1, OTURUYOR, false); }
void beyin_uyut(Beyin *b) { bool ev = iceride(b); sil(b); if (ev) { evdeDogrul(b); evdeUyu(b); return; } gec(b, UYUYOR); ekle(b, "sleep", 14, UYUYOR, false); }
void beyin_uyandir(Beyin *b) { evdenCik(b); gec(b, AYAKTA); ekle(b, "stretch", 1, AYAKTA, false); }
void beyin_evine(Beyin *b) { if (iceride(b) || !b->evVar) return; sil(b); gec(b, AYAKTA); yuru(b, b->kapi); ekle(b, "hin", 1, EVDE, false); evdeUyu(b); }
void beyin_cagir(Beyin *b) { if (iceride(b)) evdenCik(b); else if (b->planSayisi) sil(b); }
// ---- av: imlece pusar, atlar, pati atar ----
static bool avda(const Beyin *b) { return b->fareVar && fabs(b->fareX - b->x) < 760 * b->olcek && b->zemin - b->fareY < 560 * b->olcek && b->fareY < b->zemin + 30 && b->fareX > b->sol && b->fareX < b->sag; }
static void avlan(Beyin *b) {
  double uzak = b->fareX - b->x, menzil = 330 * b->olcek; gec(b, AYAKTA); if (fabs(uzak) > menzil + 60 * b->olcek) yuru(b, b->fareX - (uzak < 0 ? -menzil : menzil));
  ekle(b, "crouch", 1, AYAKTA, false); b->plan[b->planSayisi - 1].fareye = true; ekle(b, "stalk", 1 + at_zar(b, 2), AYAKTA, false); ekle(b, "leap", 1, AYAKTA, false); b->plan[b->planSayisi - 1].zipla = true; ekle(b, "land", 1, AYAKTA, false); b->dinlen = 35 + at_zar(b, 50);
}
void beyin_saldir(Beyin *b) { evdenCik(b); if (b->fareVar) avlan(b); }
static void goster(Beyin *b, const char *klip, int no) { b->klip = klip; b->no = no; }
void beyin_tut(Beyin *b) { if (iceride(b)) return; b->tutuluyor = true; b->dusuyor = false; b->planSayisi = 0; b->mesgul = b->pusuda = b->havada = false; b->zaman = 0; goster(b, "held", 0); }
void beyin_birak(Beyin *b) { if (!b->tutuluyor) return; b->tutuluyor = false; b->dusuyor = true; b->hizY = 0; }

// ---- kendi seçtikleri: zar atar ----
static void karar(Beyin *b) {
  int d = at_zar(b, 100); bool uykulu = gece(b);
  if (b->dinlen <= 0 && avda(b) && (b->durus == AYAKTA || b->durus == OTURUYOR) && at_zar(b, 100) < 45) { avlan(b); return; }
  switch (b->durus) {
    case EVDE: evdenCik(b); break;
    case AYAKTA:
      if (b->evVar && d < (uykulu ? 45 : 12)) beyin_evine(b);
      else if (d < 60) { double k = 130 * b->olcek, en = b->sag - b->sol - 2 * k; if (en < 1) en = 1; yuru(b, b->sol + k + en * at_zar(b, 1000) / 1000.0); }
      else if (d < 70) ekle(b, "stretch", 1, AYAKTA, false); else gec(b, OTURUYOR);
      break;
    case OTURUYOR:
      if (d < 34) ekle(b, "sit", 1 + at_zar(b, 3), OTURUYOR, false); else if (d < 44) ekle(b, "yawn", 1, OTURUYOR, false); else if (d < 58) ekle(b, "lick", 1 + at_zar(b, 2), OTURUYOR, false);
      else gec(b, d < (uykulu ? 86 : 74) ? YATIYOR : AYAKTA);
      break;
    case YATIYOR:
      if (b->sarkabilir && d < 28) ekle(b, "drape", 3 + at_zar(b, 4), YATIYOR, false); else if (d < 50) ekle(b, "loaf", 2 + at_zar(b, 3), YATIYOR, false);
      else if (d < (uykulu ? 88 : 72)) { gec(b, UYUYOR); ekle(b, "sleep", (uykulu ? 16 : 7) + at_zar(b, 8), UYUYOR, false); } else gec(b, OTURUYOR);
      break;
    case UYUYOR: gec(b, YATIYOR); ekle(b, "loaf", 1, YATIYOR, false); break;
  }
}

// ---- zaman ----
static void bitir(Beyin *b) { Adim a = b->simdi; b->mesgul = false; b->durus = a.sonra; if (a.zipla) { b->x = b->zx; b->y = b->zemin; } if (a.bitince == 'C') { b->x = b->kapi; b->y = b->zemin; b->yon = b->x > (b->sol + b->sag) / 2 ? -1 : 1; } else if (a.bitince == 'D') b->yon = b->donus; }
static bool ilerle(Beyin *b, double dt, const char *klip, bool ters, bool surekli) {
  if (!ayni(b->klip, klip) && !b->hazir(klip, b->yon)) return false;
  if (surekli && !ayni(b->klip, klip)) b->zaman = 0;
  int n = b->kare(klip); double sure = n / b->hiz(klip); b->zaman += dt; int k = (int)(b->zaman * b->hiz(klip)); bool doldu = k >= n;
  if (doldu) { b->zaman -= sure; if (b->zaman < 0) b->zaman = 0; k %= n; if (!surekli && b->tur + 1 >= b->simdi.tekrar) k = n - 1; }
  goster(b, klip, ters ? n - 1 - k : k); return doldu;
}
void beyin_basla(Beyin *b, unsigned tohum) { memset(b, 0, sizeof *b); b->zar = tohum | 1; b->yon = 1; b->olcek = .6; b->klip = "stand"; b->evVar = b->sarkabilir = true; }
void beyin_selamla(Beyin *b) {
  b->planSayisi = 0; b->mesgul = false; b->y = b->zemin;
  if (b->evVar) { b->durus = EVDE; b->x = b->kapi; goster(b, "house", 0); ekle(b, "hpeek", 1, EVDE, false); ekle(b, "hin", 1, AYAKTA, true); son(b, 'C'); } else { b->durus = AYAKTA; b->x = b->sol; }
  yuru(b, (b->sol + b->sag) / 2); gec(b, OTURUYOR); ekle(b, "sit", 1, OTURUYOR, false); ekle(b, "happy", 2, OTURUYOR, false); ekle(b, "sit", 2, OTURUYOR, false);
}
void beyin_adim(Beyin *b, double dt) {
  if (b->tutuluyor) { ilerle(b, dt, "held", false, true); return; }
  if (b->dusuyor) {
    b->hizY += YERCEKIMI * b->olcek * dt; b->y += b->hizY * dt; ilerle(b, dt, "held", false, true);
    if (b->y >= b->zemin) { b->y = b->zemin; b->dusuyor = false; b->durus = AYAKTA; b->mesgul = false; b->planSayisi = 0; ekle(b, "stand", 1, AYAKTA, false); }
    return;
  }
  if (b->dinlen > 0) b->dinlen -= dt;
  if (b->durus != EVDE) { b->y = b->zemin; b->x = fmax(b->sol, fmin(b->sag, b->x)); }
  if (!b->mesgul) {
    if (!b->planSayisi) karar(b);
    if (!b->planSayisi) return;
    Adim a = b->plan[0]; int yon = a.yuru ? (a.hedef < b->x ? -1 : 1) : a.fareye && b->fareVar && fabs(b->fareX - b->x) > 30 * b->olcek ? (b->fareX < b->x ? -1 : 1) : b->yon;
    if (a.yuru && fabs(a.hedef - b->x) < 6) { siradaki(b); return; }
    if (yon != b->yon) { if (!b->hazir("turn", 1) || !b->hazir(a.klip, yon)) return; Adim d = {"turn", yon > 0, 1, AYAKTA, false, 0, 'D', false, false}; b->simdi = d; b->donus = yon; }
    else { if (!b->hazir(a.klip, b->yon)) return; b->simdi = siradaki(b); }
    b->mesgul = true; b->zaman = 0; b->tur = 0; const char *k = b->simdi.klip; if (ayni(k, "crouch")) b->pusuda = !b->simdi.ters; else if (ayni(k, "leap")) { b->pusuda = false; b->havada = true; } else if (ayni(k, "land")) b->havada = false;
    if (b->simdi.zipla) {   // nereye: patileri imlece değsin
      double e = b->fareVar ? b->fareX - b->yon * 130 * b->olcek : b->x + b->yon * 200 * b->olcek, en = 460 * b->olcek; b->hedefX = b->x; b->zx = fmax(b->sol, fmin(b->sag, fmax(b->x - en, fmin(b->x + en, e)))); if ((b->zx - b->x) * b->yon < 0) b->zx = b->x;
      b->zh = fmax(45 * b->olcek, fmin(340 * b->olcek, b->fareVar ? b->zemin - b->fareY - 165 * b->olcek : 0));
    }
  }
  if (b->simdi.yuru) {
    double s = YURUME * b->olcek * dt, kalan = b->simdi.hedef - b->x; if (fabs(kalan) <= s) { b->x = b->simdi.hedef; bitir(b); return; }
    b->x += kalan < 0 ? -s : s; ilerle(b, dt, "walk", false, true); return;
  }
  if (ayni(b->simdi.klip, "sit") && b->fareVar && fabs(b->fareX - b->x) < 420 * b->olcek + 120 && b->fareY > b->y - 620 * b->olcek - 160 && b->hazir("watch", b->yon)) {   // biri yakında: gözleriyle takip eder
    int n = b->kare("watch"); double u = (b->fareX - b->x) / (300 * b->olcek + 80) * .5 + .5; if (b->yon < 0) u = 1 - u; int k = (int)lround(fmax(0, fmin(1, u)) * (n - 1)), su = ayni(b->klip, "watch") ? b->no : k;
    goster(b, "watch", su + (k > su) - (k < su)); b->zaman += dt; if (b->zaman < 3) return; bitir(b);
    if (b->dinlen <= 0 && avda(b) && at_zar(b, 100) < 60) { double ileri = (b->fareX - b->x) * b->yon; if (ileri > 0 && ileri < 250 * b->olcek && b->zemin - b->fareY < 330 * b->olcek) { b->planSayisi = 0; ekle(b, "swat", 1 + at_zar(b, 2), OTURUYOR, false); b->dinlen = 12; } else { b->planSayisi = 0; avlan(b); } }
    return;
  }
  if (b->simdi.zipla && ayni(b->klip, "leap")) { double u = fmax(0, fmin(1, (b->zaman * b->hiz("leap") / b->kare("leap") - .20) / .66)); b->x = b->hedefX + (b->zx - b->hedefX) * u; b->y = b->zemin - b->zh * 4 * u * (1 - u); }
  if (ilerle(b, dt, b->simdi.klip, b->simdi.ters, false) && ++b->tur >= b->simdi.tekrar) bitir(b);
}
