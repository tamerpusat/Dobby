// Dobby'nin aklı: bir sonraki hareketi seçer. Pencere ve resim bilmez, sadece yer, zaman ve ruh hâli bilir.
#ifndef BEYIN_H
#define BEYIN_H
#include <stdbool.h>
typedef enum { AYAKTA, OTURUYOR, YATIYOR, UYUYOR, EVDE, PENCEREDE, YANDA, SICAKTA } Durus;   // PENCEREDE: tünekte dışarıyı seyrediyor; YANDA: yan yatmış uyuyor; SICAKTA: kaloriferin yatağında uyuyor
typedef struct { const char *klip; bool ters; int tekrar; Durus sonra; bool yuru; double hedef; char bitince; bool fareye, zipla, yerinde; } Adim;   // bitince: 'C' evden çıktı, 'D' döndü, 'Z' atladı; fareye: imlece dönerek başlar; yerinde: olduğu yerde zıplar
typedef struct {
  int (*kare)(const char *klip); double (*hiz)(const char *klip); bool (*hazir)(const char *klip, int yon); int (*saat)(void);   // dışarıdan verilir
  bool (*var)(const char *klip);   // bu görünümde bu hareket çizilmiş mi? (kendi yaptığın kedide pencere yok)
  double x, y, sol, sag, zemin, olcek, kapi; int yon; Durus durus;   // y aşağı doğru artar
  bool tutuluyor, dusuyor, evVar, sarkabilir, fareVar; double fareX, fareY;
  bool sessiz, yogun;   // sessiz: rahatsız etme (beyin_sessiz ile); yogun: bilgisayar çok çalışıyor, sıcak bir yer arar
  const char *klip; int no;
  double calisma, kus, camAra;   // calisma: aralıksız çalışılan süre (mola); kus: serçenin yine gelebilmesine kalan süre; camAra: indikten sonra pencereye dönmeme süresi
  int bak; double bekle, sure;   // tünekte: başını hangi kareye çeviriyor, orada ve pencerede ne kadar kalacak
  Adim plan[64]; int planSayisi; Adim simdi; bool mesgul; double zaman, hizY; int tur, donus; unsigned zar; double hedefX, zx, zh, dinlen; bool pusuda, havada;
} Beyin;
void beyin_basla(Beyin *b, unsigned tohum);
void beyin_selamla(Beyin *b);   // açılışta: evinden çıkar, ortaya gelir, oturur ve selam verir
void beyin_adim(Beyin *b, double saniye);
void beyin_sev(Beyin *b); void beyin_odul(Beyin *b); void beyin_uyut(Beyin *b); void beyin_uyandir(Beyin *b);
void beyin_evine(Beyin *b); void beyin_cagir(Beyin *b); void beyin_saldir(Beyin *b); void beyin_tut(Beyin *b); void beyin_birak(Beyin *b);
void beyin_pencere(Beyin *b);   // "Pencereden baksın": tüneğe çıkar, oradaysa iner
void beyin_yenile(Beyin *b);    // görünüm değişti: artık çizemeyeceği bir şey yapıyorsa bırakır
void beyin_sessiz(Beyin *b, bool acik);   // rahatsız etme: evine gidip uyur, avlanmaz, haber vermez
enum { HABER_GECTI = 1, HABER_KALDI, HABER_BITTI };
void beyin_haber(Beyin *b, int ne);   // testler geçti (zıplayıp sevinir), kaldı (pati atar) ya da iş bitti (patisini uzatır)
void beyin_sicak(Beyin *b);     // ısınmaya kalorifer yatağına çıkar, oradaysa iner
void beyin_kus(Beyin *b);       // pencerede (değilse çıkıp) serçeyi izler
void beyin_mola(Beyin *b);      // ortaya gelip gerinir: mola vakti
bool beyin_calisma(Beyin *b, double bos, double gecen);   // ara vermeden çalışmayı sayar; mola verdirdiyse true
bool beyin_evde(const Beyin *b); bool ev_klibi(const char *klip);
bool beyin_pencerede(const Beyin *b); bool beyin_uyuyor(const Beyin *b); bool pencere_klibi(const char *klip);   // pencere klipleri boş "window" resminin üstüne çizilir
bool sicak_klibi(const char *klip);   // kalorifer yatağı klipleri (kup, kuyku, kbak): aralarında yumuşak geçiş yapılmaz, yalnız sağa bakar
#endif
