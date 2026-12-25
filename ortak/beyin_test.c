// saatlerce sürecek davranışı birkaç saniyede dener: yanlış geçiş, zıplama veya ekrandan çıkma olmamalı
#include "beyin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static const struct { const char *k; int n; char bas, son; } T[] = {{"walk",16,'A','A'},{"stand",12,'A','A'},{"turn",6,'A','A'},{"stretch",18,'A','A'},{"sitdown",7,'A','O'},{"sit",28,'O','O'},{"watch",9,'O','O'},{"yawn",16,'O','O'},{"happy",16,'O','O'},{"lick",20,'O','O'},{"treat",10,'O','O'},{"liedown",7,'O','Y'},{"loaf",20,'Y','Y'},{"drape",20,'Y','Y'},{"doze",8,'Y','U'},{"sleep",16,'U','U'},{"held",10,'*','*'},{"crouch",5,'A','P'},{"stalk",16,'P','P'},{"leap",12,'P','L'},{"land",6,'L','A'},{"swat",18,'O','O'},{"hin",17,'A','E'},{"hpeek",20,'E','E'},{"hchin",16,'C','C'},{"harm",14,'H','H'},{"hside",18,'S','S'},{"house",1,'E','E'},{"hcene",8,'E','C'},{"hyan",10,'E','H'},{"hdon",20,'E','S'},
  {"sniff",34,'O','O'},{"groom",40,'O','O'},{"rub",32,'O','O'},{"paw",30,'O','O'},{"slowblink",28,'O','O'},{"flop",20,'Y','K'},{"side",32,'K','K'},
  {"window",1,'W','W'},{"wup",30,'A','W'},{"wsit",32,'W','W'},{"wlook",25,'W','W'},{"wback",36,'W','W'},
  {"kup",36,'A','X'},{"kuyku",32,'X','X'},{"kbak",28,'X','X'},{"knead",42,'O','O'},{"wkus",48,'W','W'}};
static int YENI;   // "sniff"ten sonrakiler sonradan eklendi; kendi yaptığın kedide bunlar yok
static int bul(const char *k) { for (unsigned i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i].k, k)) return (int)i; printf("bilinmeyen klip %s\n", k); exit(1); }
static bool eski;   // yeni hareketleri olmayan bir görünüm (kendi kedin gibi)
static int hata;
static int sor(const char *k) { int i = bul(k); if (eski && i >= YENI) { hata++; if (hata < 12) printf("olmayan klip istendi %s\n", k); } return i; }
static bool var(const char *k) { return !(eski && bul(k) >= YENI); }
static bool pencerede(const char *k) { return !strcmp(k, "wup") || pencere_klibi(k) || sicak_klibi(k); }
static int kare(const char *k) { return T[sor(k)].n; } static double hiz(const char *k) { (void)k; return 10; } static bool hazir(const char *k, int y) { (void)y; sor(k); return true; } static int saatNo; static int saat(void) { return saatNo; }
static Beyin yeniBeyin(unsigned tohum) { Beyin b; beyin_basla(&b, tohum); b.kare = kare; b.hiz = hiz; b.hazir = hazir; b.saat = saat; b.var = var; b.sol = 50; b.sag = 1870; b.zemin = 1000; b.x = 300; b.y = 1000; b.kapi = 1500; return b; }
// belli başlı durumlar: rahatsız etme uyutur ve uyandırır; haber ortada, görülür biçimde verilir; yoğunken sıcağa çıkar
static void senaryolar(void) {
  eski = false; saatNo = 12; int iyi = 0;
  for (unsigned t = 1; t <= 200; t++) {
    Beyin b = yeniBeyin(t * 7919u); b.evVar = t % 2; if (t % 3 == 0) beyin_selamla(&b); for (unsigned i = 0; i < t * 37; i++) beyin_adim(&b, .025);
    beyin_sessiz(&b, true); for (int i = 0; i < 4000; i++) beyin_adim(&b, .025);
    bool uyuyor = beyin_evde(&b) || beyin_uyuyor(&b); if (!uyuyor) { hata++; printf("sessizde uyumadi %u durus %d %s\n", t, b.durus, b.klip); }
    if (b.evVar && !beyin_evde(&b)) { hata++; printf("sessizde evine gitmedi %u\n", t); }
    for (int i = 0; i < 40000; i++) { if (i % 900 == 0) beyin_haber(&b, HABER_GECTI); beyin_adim(&b, .025); if (!strcmp(b.klip, "walk") && !b.mesgul) {} if (!strcmp(b.klip, "leap")) { hata++; printf("sessizde zipladi %u\n", t); break; } }
    if (!(beyin_evde(&b) || beyin_uyuyor(&b))) { hata++; printf("sessizde uyanik %u %s\n", t, b.klip); }
    beyin_sessiz(&b, false); for (int i = 0; i < 2000 && (beyin_evde(&b) || beyin_uyuyor(&b)); i++) beyin_adim(&b, .025); if (beyin_evde(&b) || beyin_uyuyor(&b)) { hata++; printf("sessiz bitince uyanmadi %u\n", t); }
    bool zipladi = false, ortada = false; double yuksek = 1000; beyin_haber(&b, HABER_GECTI);
    for (int i = 0; i < 2000; i++) { beyin_adim(&b, .025); if (!strcmp(b.klip, "leap")) { zipladi = true; if (b.y < yuksek) yuksek = b.y; if (fabs(b.x - 960) < 20) ortada = true; } }
    if (!zipladi || !ortada || yuksek > 1000 - 40 * b.olcek) { hata++; printf("haber gelmedi %u zipla %d orta %d %.0f\n", t, zipladi, ortada, yuksek); }
    b.yogun = true; int sicak = 0; for (int i = 0; i < 24000; i++) { beyin_adim(&b, .025); sicak += !strcmp(b.klip, "kuyku"); } if (sicak > 2000) iyi++;
  }
  printf("senaryolar: yogunken kaloriferde gecen %d/200\n", iyi); if (iyi < 150) { hata++; printf("yogunken sicaga az cikiyor\n"); }
  // mola: 50 dakika aralıksız çalışınca bir kez, ortaya gelip gerinerek; ara verince sayaç sıfırlanır; rahatsız etmede susar
  for (unsigned t = 1; t <= 50; t++) {
    Beyin b = yeniBeyin(t * 104729u); b.evVar = t % 2; if (b.evVar) beyin_selamla(&b); for (int i = 0; i < 2000; i++) beyin_adim(&b, .025);
    int kez = 0; for (int i = 0; i < 12 * 49; i++) kez += beyin_calisma(&b, 2, 5); if (kez) { hata++; printf("mola erken %u\n", t); }
    kez += beyin_calisma(&b, 400, 5); for (int i = 0; i < 12 * 49; i++) kez += beyin_calisma(&b, 2, 5); if (kez) { hata++; printf("arada sifirlanmadi %u\n", t); }
    for (int i = 0; i < 12 * 2; i++) kez += beyin_calisma(&b, 2, 5); if (kez != 1) { hata++; printf("mola gelmedi %u %d\n", t, kez); }
    bool gerindi = false; for (int i = 0; i < 1200; i++) { beyin_adim(&b, .025); if (!strcmp(b.klip, "stretch") && fabs(b.x - 960) < 20) gerindi = true; } if (!gerindi) { hata++; printf("molada gerinmedi %u %s %f\n", t, b.klip, b.x); }
    beyin_sessiz(&b, true); for (int i = 0; i < 12 * 120; i++) if (beyin_calisma(&b, 2, 5)) { hata++; printf("sessizde mola %u\n", t); break; }
  }
  // serçe: çağrılınca pencereye çıkar, izler
  for (unsigned t = 1; t <= 50; t++) { Beyin b = yeniBeyin(t * 31u); b.evVar = t % 2; if (b.evVar) beyin_selamla(&b); for (unsigned i = 0; i < t * 53; i++) beyin_adim(&b, .025); beyin_kus(&b); bool izledi = false; for (int i = 0; i < 3000; i++) { beyin_adim(&b, .025); if (!strcmp(b.klip, "wkus")) izledi = true; } if (!izledi) { hata++; printf("kus gelmedi %u\n", t); } }
}
int main(void) {
  int say[64] = {0}, tunek = 0, yan = 0; YENI = bul("sniff");
  senaryolar();
  for (int t = 0; t < 90; t++) {
    eski = t >= 60 && t < 75; bool degisir = t >= 75;   // 60-74: eski görünüm; 75-89: arada görünüm değişir
    Beyin b; beyin_basla(&b, 7919u * (unsigned)(t + 1)); b.kare = kare; b.hiz = hiz; b.hazir = hazir; b.saat = saat; b.var = var; saatNo = t % 24; b.sol = 50; b.sag = 1870; b.zemin = 1000; b.x = 900; b.kapi = 1500; srand((unsigned)t); if (t % 3) { b.evVar = t % 3 == 1; beyin_selamla(&b); }
    const char *once = b.klip; int onceNo = 0; double ox = b.x; bool elle = false;
    for (int i = 0; i < 144000; i++) {
      elle = false; int e = rand() % 9000; if (e == 8) beyin_pencere(&b); if (e == 9) beyin_sicak(&b); if (e == 11) beyin_kus(&b); if (e == 12) beyin_mola(&b); if (e == 13 && rand() % 3 == 0) beyin_calisma(&b, rand() % 600, 5); if (e == 10) beyin_haber(&b, 1 + rand() % 3); if (rand() % 5000 == 0) b.yogun = !b.yogun; if (rand() % (b.sessiz ? 4000 : 30000) == 0) beyin_sessiz(&b, !b.sessiz); if (degisir && rand() % 3000 == 0) { eski = !eski; beyin_yenile(&b); if (strcmp(once, b.klip)) elle = true; } if (e == 0) beyin_sev(&b); if (e == 1) beyin_odul(&b); if (e == 2) beyin_uyut(&b); if (e == 3) beyin_evine(&b); if (e == 4) beyin_cagir(&b); if (e == 5) beyin_uyandir(&b); if (e == 7) beyin_saldir(&b); if (e == 6) { beyin_tut(&b); elle = true; } if (b.tutuluyor && e > 8800) { b.x = 100 + rand() % 1700; b.y = 400; beyin_birak(&b); elle = true; }
      if (rand() % 4000 == 0) { b.fareVar = !b.fareVar; b.fareX = rand() % 3 ? b.x + rand() % 600 - 300 : rand() % 3000 - 600; b.fareY = 900; }
      beyin_adim(&b, .025); if (!(b.x >= 49 && b.x <= 1871) || (!b.tutuluyor && !b.dusuyor && (b.y > 1000.5 || b.y < 600))) { hata++; printf("ekran disi %f\n", b.x); }
      if (!elle && !b.tutuluyor && !b.dusuyor && b.durus != EVDE && strcmp(once, "hin") && fabs(b.x - ox) > (strcmp(b.klip, "leap") && strcmp(once, "leap") ? 8 : 40)) { hata++; printf("zipladi %s>%s %f %f\n", once, b.klip, ox, b.x); }
      if (b.no < 0 || b.no >= kare(b.klip)) { hata++; printf("kare %s %d\n", b.klip, b.no); }
      if (pencerede(b.klip) && b.yon != 1) { hata++; if (hata < 12) printf("tunekte sola donuk %s\n", b.klip); }
      if (pencerede(b.klip) && !b.tutuluyor && (b.x < b.sol + 90 * b.olcek - 7 || b.x > b.sag - 77 * b.olcek + 7)) { hata++; if (hata < 12) printf("tunek ekrandan tasiyor %f\n", b.x); }
      if (pencerede(b.klip) && b.evVar && b.x > b.kapi - 360 * b.olcek + 7 && b.x < b.kapi + 630 * b.olcek - 7) { hata++; if (hata < 12) printf("tunek evin onunde %f\n", b.x); }
      if (!strcmp(b.klip, "window")) { hata++; printf("window tek basina oynadi\n"); }
      if (strcmp(once, b.klip)) { int p = bul(once), q = bul(b.klip); say[q]++; tunek += !strcmp(b.klip, "wsit"); yan += !strcmp(b.klip, "side"); char ucP = onceNo > T[p].n / 2 ? T[p].son : T[p].bas, ucQ = b.no > T[q].n / 2 ? T[q].son : T[q].bas; if (!elle && ucP != ucQ && ucP != '*' && ucQ != '*' && strcmp(once, "sitdown") && strcmp(once, "liedown") && strcmp(once, "doze") && strcmp(once, "crouch")) { hata++; if (hata < 12) printf("gecis %s(%d)>%s(%d)\n", once, onceNo, b.klip, b.no); } }
      once = b.klip; onceNo = b.no; ox = b.x; if (eski && (b.durus == PENCEREDE || b.durus == YANDA)) { hata++; printf("eski gorunumde tunekte\n"); eski = false; }
    }
  }
  for (unsigned i = 0; i < sizeof T / sizeof *T; i++) { printf("%s:%d ", T[i].k, say[i]); if (!say[i] && strcmp(T[i].k, "house") && strcmp(T[i].k, "window")) { hata++; printf("(hic oynamadi) "); } } printf("\ntunek:%d yan:%d\nhata: %d\n", tunek, yan, hata); return hata != 0;
}
