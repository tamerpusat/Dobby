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
static bool tunekte(const Beyin *b) { return b->mesgul ? b->simdi.sonra == PENCEREDE : b->durus == PENCEREDE; }   // tüneğe zıplarken orada, inerken değil
static bool yanda(const Beyin *b) { return b->mesgul ? b->simdi.sonra == YANDA : b->durus == YANDA; }
static bool sicakta(const Beyin *b) { return b->mesgul ? b->simdi.sonra == SICAKTA : b->durus == SICAKTA; }
static bool varmi(const Beyin *b, const char *klip) { return b->var && b->var(klip); }
static bool pencereOlur(const Beyin *b) { return varmi(b, "window") && varmi(b, "wup") && varmi(b, "wsit") && varmi(b, "wlook") && varmi(b, "wback"); }
static bool yanOlur(const Beyin *b) { return varmi(b, "flop") && varmi(b, "side"); }
static bool sicakOlur(const Beyin *b) { return varmi(b, "window") && varmi(b, "kup") && varmi(b, "kuyku") && varmi(b, "kbak"); }
bool pencere_klibi(const char *k) { return ayni(k, "wsit") || ayni(k, "wlook") || ayni(k, "wback") || ayni(k, "wkus") || ayni(k, "kuyku") || ayni(k, "kbak"); }
bool sicak_klibi(const char *k) { return ayni(k, "kup") || ayni(k, "kuyku") || ayni(k, "kbak"); }
bool beyin_uyuyor(const Beyin *b) { return b->durus == UYUYOR || b->durus == YANDA; }

// ---- plan ----
static void ekle(Beyin *b, const char *klip, int tekrar, Durus sonra, bool ters) { if (b->planSayisi >= 64) return; Adim a = {klip, ters, tekrar, sonra, false, 0, 0, false, false, false}; b->plan[b->planSayisi++] = a; }
static void son(Beyin *b, char ne) { if (b->planSayisi) b->plan[b->planSayisi - 1].bitince = ne; }
static void yuru(Beyin *b, double x) { ekle(b, "walk", INT_MAX, AYAKTA, false); if (b->planSayisi) { b->plan[b->planSayisi - 1].yuru = true; b->plan[b->planSayisi - 1].hedef = fmax(b->sol, fmin(b->sag, x)); } }
static Adim siradaki(Beyin *b) { Adim a = b->plan[0]; memmove(b->plan, b->plan + 1, sizeof(Adim) * (size_t)(--b->planSayisi)); return a; }
static void sil(Beyin *b) { b->planSayisi = 0; if (b->mesgul && ayni(b->simdi.klip, "wlook")) b->sure = 0;   // başı yana dönükken kesilmez, önce önüne döner
  if (b->mesgul && b->simdi.yuru) { b->mesgul = false; b->durus = AYAKTA; } else if (b->mesgul && (b->simdi.tekrar > 1 || ayni(b->simdi.klip, "stalk"))) b->mesgul = false;
  if (b->pusuda) ekle(b, "crouch", 1, AYAKTA, true); else if (b->havada) ekle(b, "land", 1, AYAKTA, false); }   // av yarım kalırsa önce doğrulur
static Durus sonDurus(Beyin *b) { return b->planSayisi ? b->plan[b->planSayisi - 1].sonra : b->mesgul ? b->simdi.sonra : b->durus; }
// Ayaktan uykuya zıplamaz: her yol oturmaktan ve yatmaktan geçer.
static void gec(Beyin *b, Durus hedef) {
  int d = sonDurus(b); if (d == EVDE) return;
  if (d == PENCEREDE) { ekle(b, "wup", 1, AYAKTA, true); d = AYAKTA; }   // tünekteyse önce iner
  if (d == SICAKTA) { ekle(b, "kup", 1, AYAKTA, true); d = AYAKTA; }   // kaloriferin yatağındaysa önce iner
  if (d == YANDA) { if (hedef == UYUYOR) return; ekle(b, "flop", 1, YATIYOR, true); d = YATIYOR; }   // yan yatarken zaten uyuyor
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

// ---- pencere ----
// Tünek ekrana sığmalı, evin de önüne gelmemeli. Resmi kedinin yerinden sola 180, sağa 167 birim; ev kapısından sola 190, sağa 450 taşar.
static double tunekYeri(const Beyin *b) {
  double k = b->olcek, a = b->sol + 135 * k, u = b->sag - 122 * k; if (u < a) a = u = (b->sol + b->sag) / 2;
  double x = fmax(a, fmin(u, b->x));   // olduğu yere en yakını: seslenince hemen çıksın
  if (b->evVar) { double e1 = b->kapi - 380 * k, e2 = b->kapi + 650 * k; if (x > e1 && x < e2) { bool sola = e1 >= a, saga = e2 <= u; if (sola && (!saga || x - e1 <= e2 - x)) x = e1; else if (saga) x = e2; } }
  return x;
}
static void pencereyeCik(Beyin *b) { gec(b, AYAKTA); yuru(b, tunekYeri(b)); ekle(b, "wup", 1, PENCEREDE, false); ekle(b, "wsit", 1, PENCEREDE, false); ekle(b, "wlook", 1, PENCEREDE, false); }   // çıkınca önce etrafa bakar

// ---- sıcak yer: kaloriferin yatağında uyur; bilgisayar yoğunken daha sık çıkar ----
static void sicagaGit(Beyin *b) { gec(b, AYAKTA); yuru(b, tunekYeri(b)); ekle(b, "kup", 1, SICAKTA, false); ekle(b, "kuyku", 2 + at_zar(b, 3), SICAKTA, false); }

// ---- kuş: pencerede otururken dışarıya serçe konar (arada kendiliğinden, en erken bir dakikaya yakın sonra yine) ----
static void kusGelsin(Beyin *b) { ekle(b, "wkus", 1, PENCEREDE, false); b->kus = 45 + at_zar(b, 60); }
void beyin_kus(Beyin *b) {   // pencerede değilse önce çıkar
  if (!varmi(b, "wkus") || !pencereOlur(b)) return;
  if (sonDurus(b) != PENCEREDE) { evdenCik(b); pencereyeCik(b); }   // pencerede değil (ya da iniyor)
  else if (b->mesgul && ayni(b->simdi.klip, "wkus")) return;
  kusGelsin(b);
}
// ---- insanların yaptıkları ----
void beyin_sev(Beyin *b) {
  if (iceride(b)) { sil(b); evdeDogrul(b); ekle(b, "hpeek", 2, EVDE, false); return; }
  if (tunekte(b)) { sil(b); if (!(b->mesgul && ayni(b->simdi.klip, "wback"))) ekle(b, "wback", 1, PENCEREDE, false); return; }   // tünekte omzunun üstünden dönüp bakar
  if (sicakta(b)) { sil(b); if (!(b->mesgul && ayni(b->simdi.klip, "kbak"))) ekle(b, "kbak", 1, SICAKTA, false); return; }   // yataktan başını kaldırıp bakar
  if (b->durus == UYUYOR || yanda(b)) { sil(b); gec(b, YATIYOR); ekle(b, "loaf", 1, YATIYOR, false); return; }
  sil(b); gec(b, OTURUYOR); int z = at_zar(b, 3); ekle(b, z == 0 && varmi(b, "knead") ? "knead" : z == 1 && varmi(b, "rub") ? "rub" : "happy", 1, OTURUYOR, false); ekle(b, "sit", 1, OTURUYOR, false);   // sevilince bazen hamur yoğurur
}
void beyin_odul(Beyin *b) { evdenCik(b); gec(b, OTURUYOR); ekle(b, "treat", 9, OTURUYOR, false); ekle(b, "happy", 1, OTURUYOR, false); }
void beyin_uyut(Beyin *b) { bool ev = iceride(b), yan = !ev && yanda(b); sil(b); if (ev) { evdeDogrul(b); evdeUyu(b); return; } if (yan) { ekle(b, "side", 12, YANDA, false); return; } gec(b, UYUYOR); ekle(b, "sleep", 14, UYUYOR, false); }
void beyin_uyandir(Beyin *b) { evdenCik(b); gec(b, AYAKTA); ekle(b, "stretch", 1, AYAKTA, false); }
void beyin_evine(Beyin *b) { if (iceride(b) || !b->evVar) return; sil(b); gec(b, AYAKTA); yuru(b, b->kapi); ekle(b, "hin", 1, EVDE, false); evdeUyu(b); }
void beyin_cagir(Beyin *b) { if (iceride(b)) evdenCik(b); else if (b->planSayisi) sil(b); }
static bool tunegeGidiyor(const Beyin *b) { for (int i = 0; i < b->planSayisi; i++) if ((ayni(b->plan[i].klip, "wup") || ayni(b->plan[i].klip, "kup")) && !b->plan[i].ters) return true; return false; }
bool beyin_pencerede(const Beyin *b) { return tunekte(b) || sicakta(b) || tunegeGidiyor(b); }   // yatakta uyurken de penceredir: "insin" der
void beyin_pencere(Beyin *b) {
  if (beyin_pencerede(b)) { sil(b); gec(b, AYAKTA); return; }
  if (!pencereOlur(b)) return;
  evdenCik(b); pencereyeCik(b);
}
void beyin_sicak(Beyin *b) {
  if (sicakta(b)) { sil(b); gec(b, OTURUYOR); return; }
  if (!sicakOlur(b)) return;
  evdenCik(b); sicagaGit(b);
}
// ---- rahatsız etme ve haber ----
static void sessizeGec(Beyin *b) {   // evine gidip uyur; evi yoksa olduğu yerde
  if (iceride(b)) { sil(b); evdeDogrul(b); evdeUyu(b); return; }
  if (b->evVar) { beyin_evine(b); return; }
  bool yan = yanda(b); sil(b); if (yan) { ekle(b, "side", 12, YANDA, false); return; } gec(b, UYUYOR); ekle(b, "sleep", 20, UYUYOR, false);
}
void beyin_sessiz(Beyin *b, bool acik) {
  if (acik == b->sessiz) return; b->sessiz = acik; if (b->tutuluyor || b->dusuyor) return;
  if (acik) sessizeGec(b); else if (iceride(b) || beyin_uyuyor(b)) beyin_uyandir(b);
}
void beyin_haber(Beyin *b, int ne) {   // ortaya gelip haber verir
  if (b->sessiz || b->tutuluyor || b->dusuyor) return;
  if (iceride(b)) evdenCik(b); else sil(b);
  gec(b, AYAKTA); yuru(b, (b->sol + b->sag) / 2);
  if (ne == HABER_GECTI) { ekle(b, "crouch", 1, AYAKTA, false); ekle(b, "leap", 1, AYAKTA, false); b->plan[b->planSayisi - 1].zipla = b->plan[b->planSayisi - 1].yerinde = true; ekle(b, "land", 1, AYAKTA, false); gec(b, OTURUYOR); ekle(b, "happy", 2, OTURUYOR, false); }
  else if (ne == HABER_KALDI) { gec(b, OTURUYOR); ekle(b, "swat", 3, OTURUYOR, false); }
  else { gec(b, OTURUYOR); if (varmi(b, "paw")) ekle(b, "paw", 1, OTURUYOR, false); if (varmi(b, "slowblink")) ekle(b, "slowblink", 1, OTURUYOR, false); ekle(b, "happy", 1, OTURUYOR, false); }
  ekle(b, "sit", 2, OTURUYOR, false); b->dinlen = 20;
}
// ---- mola: ara vermeden uzun çalışılınca ortaya gelip gerinir, esner, patisini uzatır ----
#define MOLA_CALISMA (50 * 60.0)   // bu kadar aralıksız çalışınca
#define MOLA_ARA (5 * 60.0)        // bu kadar dokunulmazsa ara verilmiş sayılır
void beyin_mola(Beyin *b) {
  if (b->sessiz || b->tutuluyor || b->dusuyor) return;
  if (iceride(b)) evdenCik(b); else sil(b);
  gec(b, AYAKTA); yuru(b, (b->sol + b->sag) / 2); ekle(b, "stretch", 1, AYAKTA, false); gec(b, OTURUYOR); ekle(b, "yawn", 1, OTURUYOR, false);
  if (varmi(b, "paw")) ekle(b, "paw", 1, OTURUYOR, false); if (varmi(b, "slowblink")) ekle(b, "slowblink", 1, OTURUYOR, false); ekle(b, "sit", 3, OTURUYOR, false); b->dinlen = 30;
}
bool beyin_calisma(Beyin *b, double bos, double gecen) {   // bos: klavye ve fareye dokunulmayan süre; gecen: son çağrıdan beri (saniye)
  if (bos < 0) return false;
  if (bos >= MOLA_ARA || gecen > 120) { b->calisma = 0; return false; }   // ara verdi, ya da bilgisayar uyumuştu
  b->calisma += gecen; if (b->calisma < MOLA_CALISMA || b->sessiz || b->tutuluyor || b->dusuyor) return false;
  b->calisma = 0; beyin_mola(b); return true;
}
// ---- av: imlece pusar, atlar, pati atar ----
static bool avda(const Beyin *b) { return b->fareVar && fabs(b->fareX - b->x) < 760 * b->olcek && b->zemin - b->fareY < 560 * b->olcek && b->fareY < b->zemin + 30 && b->fareX > b->sol && b->fareX < b->sag; }
static void avlan(Beyin *b) {
  double uzak = b->fareX - b->x, menzil = 330 * b->olcek; gec(b, AYAKTA); if (fabs(uzak) > menzil + 60 * b->olcek) yuru(b, b->fareX - (uzak < 0 ? -menzil : menzil));
  ekle(b, "crouch", 1, AYAKTA, false); b->plan[b->planSayisi - 1].fareye = true; ekle(b, "stalk", 1 + at_zar(b, 2), AYAKTA, false); ekle(b, "leap", 1, AYAKTA, false); b->plan[b->planSayisi - 1].zipla = true; ekle(b, "land", 1, AYAKTA, false); b->dinlen = 35 + at_zar(b, 50);
}
void beyin_saldir(Beyin *b) { evdenCik(b); if (b->fareVar) avlan(b); }
static void goster(Beyin *b, const char *klip, int no) { b->klip = klip; b->no = no; }
void beyin_tut(Beyin *b) { if (iceride(b)) return; b->tutuluyor = true; b->dusuyor = false; b->planSayisi = 0; b->mesgul = b->pusuda = b->havada = false; b->durus = AYAKTA; b->zaman = 0; goster(b, "held", 0); }
void beyin_birak(Beyin *b) { if (!b->tutuluyor) return; b->tutuluyor = false; b->dusuyor = true; b->hizY = 0; }

// ---- kendi seçtikleri: zar atar ----
static void karar(Beyin *b) {
  int d = at_zar(b, 100); bool uykulu = gece(b);
  if (b->sessiz) {   // rahatsız etme: yalnız uyur
    if (b->durus == EVDE) evdeUyu(b); else if (b->durus == UYUYOR) ekle(b, "sleep", 20, UYUYOR, false); else if (b->durus == YANDA) ekle(b, "side", 12, YANDA, false); else sessizeGec(b);
    return;
  }
  if (b->dinlen <= 0 && avda(b) && (b->durus == AYAKTA || b->durus == OTURUYOR) && at_zar(b, 100) < 45) { avlan(b); return; }
  switch (b->durus) {
    case EVDE: evdenCik(b); break;
    case AYAKTA:
      if (pencereOlur(b) && b->camAra <= 0 && at_zar(b, 100) < (uykulu ? 4 : 12)) pencereyeCik(b);
      else if (sicakOlur(b) && at_zar(b, 100) < (b->yogun ? 55 : 4)) sicagaGit(b);
      else if (b->evVar && d < (uykulu ? 45 : 12)) beyin_evine(b);
      else if (d < 60) { double k = 130 * b->olcek, en = b->sag - b->sol - 2 * k; if (en < 1) en = 1; yuru(b, b->sol + k + en * at_zar(b, 1000) / 1000.0); }
      else if (d < 70) ekle(b, "stretch", 1, AYAKTA, false); else gec(b, OTURUYOR);
      break;
    case OTURUYOR: {
      int y = b->var ? at_zar(b, 100) : 100;   // videolarındaki hareketler: koklar, yalanır, gözlerini yavaşça kırpar, patisini uzatır
      const char *yeni = y < 7 ? "sniff" : y < 13 ? "groom" : y < 20 ? "slowblink" : y < 23 ? "paw" : NULL;
      if (b->yogun && sicakOlur(b) && at_zar(b, 100) < 40) sicagaGit(b);
      else if (yeni && varmi(b, yeni)) ekle(b, yeni, 1, OTURUYOR, false);
      else if (d < 34) ekle(b, "sit", 1 + at_zar(b, 3), OTURUYOR, false); else if (d < 44) ekle(b, "yawn", 1, OTURUYOR, false); else if (d < 58) ekle(b, "lick", 1 + at_zar(b, 2), OTURUYOR, false);
      else { bool yat = d < (uykulu ? 86 : 74); if (yat && varmi(b, "knead") && at_zar(b, 100) < 45) ekle(b, "knead", 1, OTURUYOR, false);   /* yatmadan önce yerini yoğurur */ gec(b, yat ? YATIYOR : AYAKTA); }
      break; }
    case YATIYOR:
      if (b->sarkabilir && d < 28) ekle(b, "drape", 3 + at_zar(b, 4), YATIYOR, false); else if (d < 50) ekle(b, "loaf", 2 + at_zar(b, 3), YATIYOR, false);
      else if (d < (uykulu ? 88 : 72)) {
        if (yanOlur(b) && at_zar(b, 100) < 40) { ekle(b, "flop", 1, YANDA, false); ekle(b, "side", (uykulu ? 9 : 4) + at_zar(b, 5), YANDA, false); }   // yana devrilip uyur
        else { gec(b, UYUYOR); ekle(b, "sleep", (uykulu ? 16 : 7) + at_zar(b, 8), UYUYOR, false); }
      } else gec(b, OTURUYOR);
      break;
    case UYUYOR: gec(b, YATIYOR); ekle(b, "loaf", 1, YATIYOR, false); break;
    case YANDA:
      if (d < (uykulu ? 75 : 45)) ekle(b, "side", 3 + at_zar(b, 6), YANDA, false); else { gec(b, YATIYOR); ekle(b, "loaf", 1, YATIYOR, false); }
      break;
    case PENCEREDE:   // uzun uzun oturur, sağa sola bakar, arada omzunun üstünden sana döner
      if (d < (uykulu ? 14 : 9)) { gec(b, AYAKTA); b->camAra = 60; }   // inince bir süre geri çıkmaz
      else if (d < 40) ekle(b, "wlook", 1, PENCEREDE, false);
      else if (d < 52 && !ayni(b->klip, "wback")) ekle(b, "wback", 1, PENCEREDE, false);
      else if (d < 68 && b->kus <= 0 && varmi(b, "wkus")) kusGelsin(b);
      else ekle(b, "wsit", 1 + at_zar(b, 3), PENCEREDE, false);
      break;
    case SICAKTA:   // bilgisayar yoğunken uzun uzun uyuklar, arada başını kaldırıp bakar; soğuyunca iner
      if (d < (b->yogun ? 4 : 30)) gec(b, OTURUYOR); else if (d > 84) ekle(b, "kbak", 1, SICAKTA, false); else ekle(b, "kuyku", 1 + at_zar(b, 3), SICAKTA, false);
      break;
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
// tünekteyken imleç hemen yanında mı?
static bool yaninda(const Beyin *b) { return b->fareVar && fabs(b->fareX - b->x) < 300 * b->olcek && b->fareY > b->y - 420 * b->olcek && b->fareY < b->y + 60; }
// Tünekte sağa sola bakar: bir yana döner, biraz bakar, öbür yana; imleç yakındaysa onu izler. Sonunda yine önüne döner.
static void disariBak(Beyin *b, double dt) {
  int n = b->kare("wlook"), orta = n / 2; if (!b->hazir("wlook", b->yon)) return;
  if (!ayni(b->klip, "wlook")) { goster(b, "wlook", orta); b->zaman = 0; return; }
  b->sure -= dt;
  if (b->sure <= 0) b->bak = orta;
  else if (yaninda(b)) {   // kare 0 sola, son kare sağa bakar
    double u = (b->fareX - b->x) / (200 * b->olcek + 40) * .5 + .5; b->bak = (int)lround(fmax(0, fmin(1, u)) * (n - 1));
  } else if (b->no == b->bak && (b->bekle -= dt) <= 0) {   // bir o yana bir bu yana
    b->bak = b->no <= orta ? n - 1 - at_zar(b, n / 4 + 1) : at_zar(b, n / 4 + 1); if (at_zar(b, 100) < 20) b->bak = orta; b->bekle = .8 + at_zar(b, 220) / 100.0;
  }
  if (b->no == b->bak) { b->zaman = 0; if (b->sure <= 0 && b->no == orta) bitir(b); return; }
  b->zaman += dt; if (b->zaman >= 1 / b->hiz("wlook")) { b->zaman = 0; goster(b, "wlook", b->no + (b->bak > b->no ? 1 : -1)); }
}
void beyin_yenile(Beyin *b) {
  if (!b->var) return;
  bool eksik = !varmi(b, b->klip) || (b->mesgul && !varmi(b, b->simdi.klip)) || (b->durus == PENCEREDE && !pencereOlur(b)) || (b->durus == YANDA && !yanOlur(b)) || (b->durus == SICAKTA && !sicakOlur(b));
  for (int i = 0; i < b->planSayisi; i++) if (!varmi(b, b->plan[i].klip)) eksik = true;
  if (!eksik) return;
  b->planSayisi = 0; b->mesgul = b->pusuda = b->havada = false; b->zaman = 0; if (b->durus != EVDE) b->durus = AYAKTA; goster(b, b->durus == EVDE ? "house" : "stand", 0);
}
void beyin_basla(Beyin *b, unsigned tohum) { memset(b, 0, sizeof *b); b->zar = tohum | 1; b->yon = 1; b->kus = 20; b->olcek = .6; b->klip = "stand"; b->evVar = b->sarkabilir = true; }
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
  if (b->kus > 0) b->kus -= dt;
  if (b->camAra > 0) b->camAra -= dt;
  if (b->durus != EVDE) { b->y = b->zemin; b->x = fmax(b->sol, fmin(b->sag, b->x)); }
  if (!b->mesgul) {
    if (!b->planSayisi) karar(b);
    if (!b->planSayisi) return;
    Adim a = b->plan[0]; int yon = a.yuru ? (a.hedef < b->x ? -1 : 1) : (ayni(a.klip, "wup") || ayni(a.klip, "kup")) && !a.ters ? 1 : a.fareye && b->fareVar && fabs(b->fareX - b->x) > 30 * b->olcek ? (b->fareX < b->x ? -1 : 1) : b->yon;   // tüneğe hep sağa dönük çıkar
    if (a.yuru && fabs(a.hedef - b->x) < 6) { siradaki(b); return; }
    if (yon != b->yon) { if (!b->hazir("turn", 1) || !b->hazir(a.klip, yon)) return; Adim d = {"turn", yon > 0, 1, AYAKTA, false, 0, 'D', false, false, false}; b->simdi = d; b->donus = yon; }
    else { if (!b->hazir(a.klip, b->yon)) return; b->simdi = siradaki(b); }
    b->mesgul = true; b->zaman = 0; b->tur = 0; const char *k = b->simdi.klip; if (ayni(k, "crouch")) b->pusuda = !b->simdi.ters; else if (ayni(k, "leap")) { b->pusuda = false; b->havada = true; } else if (ayni(k, "land")) b->havada = false;
    if (ayni(k, "wlook")) { b->bak = b->kare("wlook") / 2; b->bekle = .2; b->sure = 5 + at_zar(b, 600) / 100.0; }
    if (b->simdi.zipla && b->simdi.yerinde) { b->hedefX = b->zx = b->x; b->zh = 150 * b->olcek; }   // sevinçten olduğu yerde zıplar
    else if (b->simdi.zipla) {   // nereye: patileri imlece değsin
      double e = b->fareVar ? b->fareX - b->yon * 130 * b->olcek : b->x + b->yon * 200 * b->olcek, en = 460 * b->olcek; b->hedefX = b->x; b->zx = fmax(b->sol, fmin(b->sag, fmax(b->x - en, fmin(b->x + en, e)))); if ((b->zx - b->x) * b->yon < 0) b->zx = b->x;
      b->zh = fmax(45 * b->olcek, fmin(340 * b->olcek, b->fareVar ? b->zemin - b->fareY - 165 * b->olcek : 0));
    }
  }
  if (b->simdi.yuru) {
    double s = YURUME * b->olcek * dt, kalan = b->simdi.hedef - b->x; if (fabs(kalan) <= s) { b->x = b->simdi.hedef; bitir(b); return; }
    b->x += kalan < 0 ? -s : s; ilerle(b, dt, "walk", false, true); return;
  }
  if (ayni(b->simdi.klip, "wsit") && yaninda(b)) { b->simdi.klip = "wlook"; b->bak = b->kare("wlook") / 2; b->bekle = 0; b->sure = 4; }   // yanına gelince ona döner
  if (ayni(b->simdi.klip, "wlook")) { disariBak(b, dt); return; }
  if (ayni(b->simdi.klip, "sit") && !b->sessiz && b->fareVar && fabs(b->fareX - b->x) < 420 * b->olcek + 120 && b->fareY > b->y - 620 * b->olcek - 160 && b->hazir("watch", b->yon)) {   // biri yakında: gözleriyle takip eder
    int n = b->kare("watch"); double u = (b->fareX - b->x) / (300 * b->olcek + 80) * .5 + .5; if (b->yon < 0) u = 1 - u; int k = (int)lround(fmax(0, fmin(1, u)) * (n - 1)), su = ayni(b->klip, "watch") ? b->no : k;
    goster(b, "watch", su + (k > su) - (k < su)); b->zaman += dt; if (b->zaman < 3) return; bitir(b);
    if (b->dinlen <= 0 && avda(b) && at_zar(b, 100) < 60) { double ileri = (b->fareX - b->x) * b->yon; if (ileri > 0 && ileri < 250 * b->olcek && b->zemin - b->fareY < 330 * b->olcek) { b->planSayisi = 0; ekle(b, "swat", 1 + at_zar(b, 2), OTURUYOR, false); b->dinlen = 12; } else { b->planSayisi = 0; avlan(b); } }
    else if (!b->planSayisi && varmi(b, "paw") && (b->fareX - b->x) * b->yon > 0 && fabs(b->fareX - b->x) < 300 * b->olcek && at_zar(b, 100) < 25) ekle(b, "paw", 1, OTURUYOR, false);
    return;
  }
  if (b->simdi.zipla && ayni(b->klip, "leap")) { double u = fmax(0, fmin(1, (b->zaman * b->hiz("leap") / b->kare("leap") - .20) / .66)); b->x = b->hedefX + (b->zx - b->hedefX) * u; b->y = b->zemin - b->zh * 4 * u * (1 - u); }
  if (ilerle(b, dt, b->simdi.klip, b->simdi.ters, false) && ++b->tur >= b->simdi.tekrar) bitir(b);
}
