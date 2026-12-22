// Fotoğraftan alınan renk örneklerinden kedinin renklerini ve desenini kabaca tahmin eder; sonuç kediyap'ın beklediği satırdır
#ifndef TAHMIN_H
#define TAHMIN_H
int kedi_tahmin(float (*renk)[3], int n, char *cikti, int boy);   // renk: 0..255 arası r g b; 0: örnek yetmedi
#endif
