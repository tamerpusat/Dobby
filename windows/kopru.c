// Windows'ta ortak beyin (ortak/beyin.c) küçük bir DLL olarak derlenir; C# tarafı (kaynak/Brain.cs) yalnız bunları çağırır.
#include "beyin.h"
#include <stdlib.h>
#ifdef _WIN32
#define DISARI __declspec(dllexport)
#else
#define DISARI __attribute__((visibility("default")))
#endif
typedef struct { double x, y; int yon, durus, no, evde, pencerede, uyuyor; const char *klip; } Durum;   // Brain.cs'deki State ile aynı sırada

DISARI Beyin *dobby_yeni(unsigned tohum, int (*kare)(const char *), double (*hiz)(const char *), bool (*hazir)(const char *, int), int (*saat)(void), bool (*var)(const char *)) {
  Beyin *b = malloc(sizeof *b); if (!b) return NULL; beyin_basla(b, tohum); b->kare = kare; b->hiz = hiz; b->hazir = hazir; b->saat = saat; b->var = var; return b;
}
DISARI void dobby_yer(Beyin *b, double sol, double sag, double zemin, double olcek, double kapi, int evVar, int sarkabilir) { b->sol = sol; b->sag = sag; b->zemin = zemin; b->olcek = olcek; b->kapi = kapi; b->evVar = evVar != 0; b->sarkabilir = sarkabilir != 0; }
DISARI void dobby_konum(Beyin *b, double x, double y) { b->x = x; b->y = y; }
DISARI void dobby_fare(Beyin *b, int var, double x, double y) { b->fareVar = var != 0; b->fareX = x; b->fareY = y; }
DISARI void dobby_adim(Beyin *b, double saniye) { beyin_adim(b, saniye); }
DISARI void dobby_komut(Beyin *b, int ne) {   // sıra: Brain.cs'deki Command
  static void (*const is[])(Beyin *) = { beyin_selamla, beyin_sev, beyin_odul, beyin_uyut, beyin_uyandir, beyin_evine, beyin_cagir, beyin_saldir, beyin_tut, beyin_birak, beyin_pencere, beyin_yenile, beyin_sicak, beyin_kus, beyin_mola };
  if (ne >= 0 && ne < (int)(sizeof is / sizeof *is)) is[ne](b);
}
DISARI void dobby_sessiz(Beyin *b, int acik) { beyin_sessiz(b, acik != 0); }
DISARI void dobby_haber(Beyin *b, int ne) { beyin_haber(b, ne); }
DISARI void dobby_yogun(Beyin *b, int evet) { b->yogun = evet != 0; }
DISARI int dobby_calisma(Beyin *b, double bos, double gecen) { return beyin_calisma(b, bos, gecen); }
DISARI void dobby_durum(const Beyin *b, Durum *d) { d->x = b->x; d->y = b->y; d->yon = b->yon; d->durus = b->durus; d->no = b->no; d->evde = beyin_evde(b); d->pencerede = beyin_pencerede(b); d->uyuyor = beyin_uyuyor(b); d->klip = b->klip; }
