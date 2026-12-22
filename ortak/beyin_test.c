// saatlerce sürecek davranışı birkaç saniyede dener: yanlış geçiş, zıplama veya ekrandan çıkma olmamalı
#include "beyin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static const struct { const char *k; int n; char bas, son; } T[] = {{"walk",16,'A','A'},{"stand",12,'A','A'},{"turn",6,'A','A'},{"stretch",18,'A','A'},{"sitdown",7,'A','O'},{"sit",28,'O','O'},{"watch",9,'O','O'},{"yawn",16,'O','O'},{"happy",16,'O','O'},{"lick",20,'O','O'},{"treat",10,'O','O'},{"liedown",7,'O','Y'},{"loaf",20,'Y','Y'},{"drape",20,'Y','Y'},{"doze",8,'Y','U'},{"sleep",16,'U','U'},{"held",10,'*','*'},{"crouch",5,'A','P'},{"stalk",16,'P','P'},{"leap",12,'P','L'},{"land",6,'L','A'},{"swat",18,'O','O'},{"hin",13,'A','E'},{"hpeek",20,'E','E'},{"hchin",16,'C','C'},{"harm",14,'H','H'},{"hside",18,'S','S'},{"house",1,'E','E'},{"hcene",8,'E','C'},{"hyan",10,'E','H'},{"hdon",16,'E','S'}};
static int bul(const char *k) { for (unsigned i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i].k, k)) return (int)i; printf("bilinmeyen klip %s\n", k); exit(1); }
static int kare(const char *k) { return T[bul(k)].n; } static double hiz(const char *k) { (void)k; return 10; } static bool hazir(const char *k, int y) { (void)y; bul(k); return true; } static int saatNo; static int saat(void) { return saatNo; }
int main(void) {
  int hata = 0, say[40] = {0};
  for (int t = 0; t < 60; t++) {
    Beyin b; beyin_basla(&b, 7919u * (unsigned)(t + 1)); b.kare = kare; b.hiz = hiz; b.hazir = hazir; b.saat = saat; saatNo = t % 24; b.sol = 50; b.sag = 1870; b.zemin = 1000; b.x = 900; b.kapi = 1500; srand((unsigned)t); if (t % 3) { b.evVar = t % 3 == 1; beyin_selamla(&b); }
    const char *once = b.klip; int onceNo = 0; double ox = b.x; bool elle = false;
    for (int i = 0; i < 144000; i++) {
      elle = false; int e = rand() % 9000; if (e == 0) beyin_sev(&b); if (e == 1) beyin_odul(&b); if (e == 2) beyin_uyut(&b); if (e == 3) beyin_evine(&b); if (e == 4) beyin_cagir(&b); if (e == 5) beyin_uyandir(&b); if (e == 7) beyin_saldir(&b); if (e == 6) { beyin_tut(&b); elle = true; } if (b.tutuluyor && e > 8800) { b.x = 100 + rand() % 1700; b.y = 400; beyin_birak(&b); elle = true; }
      if (rand() % 4000 == 0) { b.fareVar = !b.fareVar; b.fareX = rand() % 3 ? b.x + rand() % 600 - 300 : rand() % 3000 - 600; b.fareY = 900; }
      beyin_adim(&b, .025); if (!(b.x >= 49 && b.x <= 1871) || (!b.tutuluyor && !b.dusuyor && (b.y > 1000.5 || b.y < 600))) { hata++; printf("ekran disi %f\n", b.x); }
      if (!elle && !b.tutuluyor && !b.dusuyor && b.durus != EVDE && strcmp(once, "hin") && fabs(b.x - ox) > (strcmp(b.klip, "leap") && strcmp(once, "leap") ? 8 : 40)) { hata++; printf("zipladi %s>%s %f %f\n", once, b.klip, ox, b.x); }
      if (b.no < 0 || b.no >= kare(b.klip)) { hata++; printf("kare %s %d\n", b.klip, b.no); }
      if (strcmp(once, b.klip)) { int p = bul(once), q = bul(b.klip); say[q]++; char ucP = onceNo > T[p].n / 2 ? T[p].son : T[p].bas, ucQ = b.no > T[q].n / 2 ? T[q].son : T[q].bas; if (ucP != ucQ && ucP != '*' && ucQ != '*' && strcmp(once, "sitdown") && strcmp(once, "liedown") && strcmp(once, "doze") && strcmp(once, "crouch")) { hata++; if (hata < 12) printf("gecis %s(%d)>%s(%d)\n", once, onceNo, b.klip, b.no); } }
      once = b.klip; onceNo = b.no; ox = b.x;
    }
  }
  for (unsigned i = 0; i < sizeof T / sizeof *T; i++) { printf("%s:%d ", T[i].k, say[i]); if (!say[i] && strcmp(T[i].k, "house")) { hata++; printf("(hic oynamadi) "); } } printf("\nhata: %d\n", hata); return hata != 0;
}
