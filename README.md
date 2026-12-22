# Dobby

Masaüstünde yaşayan bir sfenks kedisi. Ekranın altında dolaşır, oturur, esner, gerinir, yalanır, evinde uyur, arada imlecini avlar.

![Dobby'nin gerçekçi ve pixel art hâlleri](resim/dobby.png)

## Kurulum

**Mac** (macOS 11 ve sonrası) **ve Linux.** Terminal'e yapıştır:

```bash
curl -fsSL https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.sh | bash
```

**Windows** (10 ve 11). PowerShell'e yapıştır:

```powershell
irm https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.ps1 | iex
```

Dobby gelir ve bilgisayar her açıldığında kendisi yeniden gelir. Yönetici şifresi istemez.

## Neler yapabilirsin

- **Tıkla:** sevilir.
- **Tut ve taşı:** Dobby'yi de evini de istediğin yere koyabilirsin.
- **Evine tıkla:** içeri girip uyur.
- **Sağ tıkla:** ödül ver, uyut, evine gönder, imleci kovalat, kıyafetini, boyutunu ve görünümünü (gerçekçi, pixel art ya da piksel) seç. Mac'te aynı menü yukarıdaki 🐾 simgesinde de var.

## Kendi kedin

Sağ tıkla, **Kedi > Yeni kedi…** de. Birkaç fotoğraf ya da video seç (Windows'ta şimdilik yalnızca fotoğraf). Dobby renkleri ve deseni fotoğraftan tahmin eder, sen düzeltirsin: tüy uzunluğu, desen, kulaklar, göz ve burun rengi, kıyafet, adı. **Kaydet ve çiz** deyince bütün hareketleri senin bilgisayarında çizilir, bu birkaç dakika sürer. Fotoğrafların hiçbir yere gönderilmez.

Yaptığın kediler listede kalır, istediğini seçebilirsin. Dobby hep listenin başındadır.

Menüler Türkçe bilgisayarda Türkçe, diğerlerinde İngilizce açılır.

## Güncelleme

Evinin kalbinde küçük bir ışık yanar: **yeşil** ise Dobby güncel, **kırmızı** ise yeni sürüm var. Sağ tıklayıp **Güncelle** demen yeter.

Dobby yalnızca bu numaraya bakmak için internete çıkar, senden hiçbir bilgi göndermez.

## Kaldırma

Açılışta gelmesin istersen sağ tık menüsündeki "açılınca gelsin" satırını kapat. Tamamen kaldırmak için:

```bash
curl -fsSL https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.sh | bash -s kaldir
```

```powershell
$env:DOBBY='kaldir'; irm https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.ps1 | iex
```

## Klasörler

| Klasör | İçinde ne var |
| --- | --- |
| `kareler` | Bütün hareketler: `gercekci`, `pixelart` ve `piksel`, dört kıyafetle. Ölçüler `kareler.txt` dosyasında. Oyunda da kullanılabilir. |
| `widget` | iPhone için "Dobby ile Hava" widget'ı. Mac'te de aynı widget kullanılır. |
| `ortak` | Dobby'nin aklı: ne zaman ne yapacağına karar veren kod (C) |
| `mac`, `linux`, `windows` | Her sistemin kendi programı |
| `cizim` | Dobby'nin 3D modeli, başka kedilerin tüyü ve desenleri, kareleri çizen programlar |

`kareler.txt` satırları: görünüm/kıyafet, hareket, yön (`r` sağ, `l` sol), kare sayısı, saniyedeki kare, döngü, sütun, kare eni, kare boyu, ayak noktası x, ayak noktası y. Evin içindeki hareketler (`hin`, `hpeek`, `hchin`, `harm`, `hside`, `hcene`, `hyan`, `hdon`) yalnızca kapının çevresidir, boş evin (`house`) üstüne konur.

## Kendin derlemek istersen

```bash
./mac/derle.sh 1.0.0        # Xcode komut satırı araçları
./linux/derle.sh 1.0.0      # gcc, pkg-config, libgtk-3-dev
./windows/derle.sh 1.0.0    # mono-devel, gcc-mingw-w64-x86-64
```

`v1.2.3` gibi bir etiket gönderince GitHub üç sürümü de derler, dener ve yayınlar.
