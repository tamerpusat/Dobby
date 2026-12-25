# Dobby

**Bilgisayarında yaşayan bir kedi.** Ekranının altında dolaşır, oturur, esner, gerinir, patisini yalar, imlecini avlar. Yorulunca pelüş evine girip uyur.

![Dobby evinde ve dışarıda](resim/dobby.gif)

Dobby gerçek bir sfenks kedisiydi. Bu projedeki her şey ondan geliyor: mavi gözleri, burnunun yanındaki beyaz leke, renkli kazağı, elle örülmüş yeleği ve kapısından başını uzattığı evi. Program onun anısına yapıldı.

Kendi kedini de ekleyebilirsin. Birkaç fotoğrafını seçmen yeter, o da senin masaüstünde yaşamaya başlar.

![Dobby'nin gerçekçi ve pixel art hâlleri](resim/dobby.png)

## Kurulum

**Mac** (macOS 11 ve sonrası) **ve Linux.** Terminal'e yapıştır:

```bash
curl -fsSL https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.sh | bash
```

**Windows** (10 ve 11, 64 bit). PowerShell'e yapıştır:

```powershell
irm https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.ps1 | iex
```

Dobby gelir ve bilgisayar her açıldığında kendisi yeniden gelir. Yönetici şifresi istemez.

## Neler yapabilirsin

- **Tıkla:** sevilir.
- **Tut ve taşı:** Dobby'yi de evini de istediğin yere koyabilirsin.
- **Evine tıkla:** içeri girip uyur.
- **Pencereden baksın:** pencerenin altındaki kalorifer yatağına zıplayıp arkasını döner, bir patisini kaloriferin üstüne koyar, dışarıyı izlerken sağa sola bakar. Arada kendisi de çıkar.
- **Kuş izleme:** pencerede otururken dışarıya serçe konar; başıyla takip eder, kuyruğunu sallar, kuşa çıtırdar.
- **Sıcak yer:** bilgisayar çok çalışırken kalorifer yatağına çıkar, yan yatıp bir patisi kaloriferin üstünde uyuklar.
- **Hamur yoğurma:** yatmadan önce ya da sevince ön patileriyle yerini yoğurur.
- **İmlecini yaklaştır:** gözleriyle takip eder, bazen pusup üstüne atlar.
- **Sağ tıkla:** ödül ver, uyut, evine gönder, imleci kovalat. Mac'te aynı menü yukarıdaki 🐾 simgesinde de var.

Sağ tık menüsünden seçebileceklerin:

- **Görünüm:** gerçekçi, daha gerçekçi, pixel art ya da piksel
- **Kıyafet:** renkli kazak, çizgili yelek, haki yelek, "Annemin ördüğü". “Daha gerçekçi” görünümde kıyafetsiz de olur
- **Boyut:** küçük, orta, büyük
- **Rahatsız etme:** toplantıda ya da ekran paylaşırken evine gidip uyur, avlanmaz, ses çıkarmaz.
- **Özel gün:** vereceğin tarihte annemin ördüğünü giyer.
- **Mola hatırlatsın:** 50 dakika ara vermeden çalışınca ekranın ortasına gelip gerinir, esner, patisini uzatır. Beş dakika klavyeye ve fareye dokunmazsan ara vermiş sayılırsın. Menüden kapatılır.
- **Sesler:** kendi ses kayıtlarını (mırlama, miyavlama) "Sesler klasörünü aç" dediğin yere koyarsan sevince, ödül verince ve haber verirken onlar çalar. Kayıtlar bilgisayarından çıkmaz.

"Daha gerçekçi" görünümün kareleri büyük olduğu için ayrı gelir: ilk seçtiğinde bir kez iner (yaklaşık 161 MB).

## Haber versin

TestNG (ve Cucumber) koşun bitince ya da Claude Code işini bitirince Dobby ekranın ortasına gelip haber verir: testler geçtiyse zıplar, kaldıysa pati atar. Kurulumu [entegrasyon](entegrasyon/README.md) klasöründe.

## Web odası

Kurulum istemeden, telefondan bile: Dobby'nin 3B odası. Dört duvarında onun eşyaları var: pencere ve kalorifer yatağı, kedi ağacı, gri evi, minderi, kapalı kum kabı ve paspası, ayaklı mama ve su kapları, iplik balığı, kendi kendine giden topu. Odanın çevresinde dönebilirsin. Sev, ödül ver, top at, eşyalarına dokun; lila örtüsünü sürükleyip mindere ya da yatağa ser, uyurken üstünü ört: başının altında yastık gibi toplanır. Komutlar: otur, bekle, pati ver, çak. Minderde yüzüstü, yan ya da sırtüstü uyur; ağacın direğinde tırnağını törpüler; gece evine gönderirsen orada uyur. Gece gündüz saate göre değişir, lambayı kendin de açıp kapatabilirsin. Gündüz pencerede serçeyi izler. Telefonda “Telefona ekle” ile ana ekrana koyarsan uygulama gibi açılır.

**https://tamerpusat.github.io/Dobby/**

## Kendi kedini ekle

![Başka kediler: tekir, üç renkli, smokin, siyam ve sarı](resim/kediler.png)

1. Dobby'ye ya da evine sağ tıkla, **Kedi > Yeni kedi…** de.
2. Kedinin birkaç fotoğrafını seç. Mac'te ve Linux'ta video da olur (Linux'ta ffmpeg gerekir).
3. Program renkleri ve deseni fotoğraftan tahmin eder. Tüy uzunluğunu, deseni, kulakları, göz ve burun rengini, kıyafetini ve adını sen düzeltirsin. Fotoğrafa tıklarsan rengi oradan alır.
4. **Kaydet ve çiz** de. Bütün hareketleri senin bilgisayarında çizilir, bu birkaç dakika sürer.

**En iyi sonuç için** kedinin tamamının göründüğü, aydınlık ve sade arka planlı fotoğraflar seç.

**Birebir kopyası değil, ona benzeyen bir kedi çıkar.** Program tüyünü, desenini ve renklerini alır, yüz hatlarını kopyalamaz.

**Fotoğrafların bilgisayarından çıkmaz.** Hiçbir yere gönderilmez, her şey sende çizilir.

İstediğin kadar kedi ekleyebilirsin, hepsi listede kalır. Dobby hep listenin başındadır.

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
| `kareler` | Bütün hareketler: `gercekci`, `detayli` (daha gerçekçi), `pixelart` ve `piksel`, dört kıyafetle; `detayli` kıyafetsiz de var. Ölçüler `kareler.txt` dosyasında. Oyunda da kullanılabilir. |
| `models` | Dobby'nin iskeletli, hareketli 3B modeli (GLB ve OBJ). Oyun yapmak için; kullanımı [models/README.md](models/README.md) dosyasında. |
| `widget` | iPhone için "Dobby ile Hava" widget'ı. Mac'te de aynı widget kullanılır. |
| `ortak` | Dobby'nin aklı: ne zaman ne yapacağına karar veren kod (C) |
| `mac`, `linux`, `windows` | Her sistemin kendi programı |
| `cizim` | Dobby'nin 3D modeli, başka kedilerin tüyü ve desenleri, kareleri çizen programlar |
| `web` | Tarayıcıdaki 3B oda (`models` klasörünü kullanır) |
| `entegrasyon` | Test koşusu ve Claude Code haberleri |
| `araclar` | Yayın için yardımcı betikler |

`kareler.txt` satırları: görünüm/kıyafet, hareket, yön (`r` sağ, `l` sol), kare sayısı, saniyedeki kare, döngü, sütun, kare eni, kare boyu, ayak noktası x, ayak noktası y. Evin içindeki hareketler (`hin`, `hpeek`, `hchin`, `harm`, `hside`, `hcene`, `hyan`, `hdon`) yalnızca kapının çevresidir, boş evin (`house`) üstüne konur.

## Kendin derlemek istersen

```bash
./mac/derle.sh 2.4.0        # Xcode komut satırı araçları
./linux/derle.sh 2.4.0      # gcc, pkg-config, libgtk-3-dev
./windows/derle.sh 2.4.0    # mono-devel, gcc-mingw-w64-x86-64
```

"Daha gerçekçi" kareleri programa konmaz; `sh araclar/detayli-paketle.sh` onları `cikti/Dobby-detayli.tar` olarak paketler.
Kendi derlemende denemek için programı `DOBBY_KAYNAK=file://$PWD/cikti` ile aç.

`v1.2.3` gibi bir etiket gönderince GitHub üç sürümü de derler, dener ve yayınlar.
