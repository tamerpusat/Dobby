// Kendi kedin (Linux): fotoğraflardan renk alır, hareketleri bu bilgisayarda çizer
#ifndef KEDI_H
#define KEDI_H
#include <gtk/gtk.h>
typedef struct { char *kimlik, *ad, *ozellik; int kiyafet; } Kedi;
char *kedi_yolu(const char *kimlik); GPtrArray *kediler(void); Kedi *kedi_oku(const char *kimlik); void kedi_birak(void *k);
void kedi_ac(const char *kimlik); int kedi_yuzde(void); void kedi_durdur(void); void kedi_sil(const char *kimlik); gboolean kedi_dene(gpointer yok);
extern void (*kedi_hazir)(const char *kimlik); extern char *kedi_cizer;   // kediyap'ın yeri
#endif
