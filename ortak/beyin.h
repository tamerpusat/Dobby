// Dobby'nin aklı: bir sonraki hareketi seçer. Pencere ve resim bilmez, sadece yer, zaman ve ruh hâli bilir.
#ifndef BEYIN_H
#define BEYIN_H
#include <stdbool.h>
typedef enum { AYAKTA, OTURUYOR, YATIYOR, UYUYOR, EVDE } Durus;
typedef struct { const char *klip; bool ters; int tekrar; Durus sonra; bool yuru; double hedef; char bitince; bool fareye, zipla; } Adim;   // bitince: 'C' evden çıktı, 'D' döndü, 'Z' atladı; fareye: imlece dönerek başlar
typedef struct {
  int (*kare)(const char *klip); double (*hiz)(const char *klip); bool (*hazir)(const char *klip, int yon); int (*saat)(void);   // dışarıdan verilir
  double x, y, sol, sag, zemin, olcek, kapi; int yon; Durus durus;   // y aşağı doğru artar
  bool tutuluyor, dusuyor, evVar, sarkabilir, fareVar; double fareX, fareY;
  const char *klip; int no;
  Adim plan[64]; int planSayisi; Adim simdi; bool mesgul; double zaman, hizY; int tur, donus; unsigned zar; double hedefX, zx, zh, dinlen; bool pusuda, havada;
} Beyin;
void beyin_basla(Beyin *b, unsigned tohum);
void beyin_selamla(Beyin *b);   // açılışta: evinden çıkar, ortaya gelir, oturur ve selam verir
void beyin_adim(Beyin *b, double saniye);
void beyin_sev(Beyin *b); void beyin_odul(Beyin *b); void beyin_uyut(Beyin *b); void beyin_uyandir(Beyin *b);
void beyin_evine(Beyin *b); void beyin_cagir(Beyin *b); void beyin_saldir(Beyin *b); void beyin_tut(Beyin *b); void beyin_birak(Beyin *b);
bool beyin_evde(const Beyin *b); bool ev_klibi(const char *klip);
#endif
