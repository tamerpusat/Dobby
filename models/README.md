# Dobby'nin 3B modeli

Dobby'nin iskeletli, hareketli ve dokulu 3B modeli: oyun, animasyon ya da başka bir iş için.
Masaüstündeki "Daha gerçekçi" görünümle aynı formüllerden üretiliyor. Dokuların tamamı hesaplanarak pişirildi;
fotoğraflardan kesilmiş hiçbir görüntü içermiyor.

![Dobby'nin 3B modeli: dört kıyafet ve kıyafetsiz hâli, yürürken, pencerede, evinde ve uyurken](onizleme.jpg)

*English: rigged and animated glTF 2.0 model of Dobby, a sphynx cat: 42 bones, 46 clips, four outfits,
a window with a radiator bed and a cat house. Metres, +Y up, +Z forward. Clip metadata (`loop`, `fps`, `scene`) is in each
animation's `extras`.*

## Dosyalar

| Dosya | İçinde ne var |
|---|---|
| `dobby.glb` | Kıyafetsiz Dobby ve 46 hareketin tamamı |
| `dobby_kazak.glb` | Renkli kazağıyla |
| `dobby_cizgili.glb` | Çizgili yeleğiyle |
| `dobby_haki.glb` | Haki yeleğiyle |
| `dobby_orgu.glb` | Annenin ördüğü yelekle |
| `pencere.glb` | Pencere, altında kalorifer ve ona asılı yatak (`w…` hareketleriyle aynı yerde durur) |
| `ev.glb` | Kedi evi (`h…` hareketleriyle aynı yerde durur) |
| `obj/dobby.obj` | Ayakta duruş pozu: iskeletsiz, hareketsiz (kıyafetsiz) |

Her `.glb` tek başına çalışır; dokular içinde gömülüdür.

## Açmak

- **Blender:** File → Import → glTF 2.0. Hareketler "Action Editor" / NLA içinde adlarıyla gelir.
- **Godot 4:** dosyayı proje klasörüne sürüklemek yeterli.
- **Unity:** `com.unity.cloud.gltfast` (glTFast) paketiyle.
- **Unreal 5:** dahili glTF içe aktarıcısıyla.
- **three.js:** `GLTFLoader` + `AnimationMixer`.

## Ölçü ve yön

- Birim metre, +Y yukarı, +Z ileri (glTF standardı). Ayaklar `y = 0` üzerinde.
- Ayakta: sırtı yaklaşık 30 cm, kulak uçları 51 cm, burnundan kuyruk ucuna 66 cm.
- Hareketler yerinde oynar. Karakteri yürütürken ya da sıçratırken `Dobby` düğümünü siz taşıyın.
  (`w…` ve `h…` hareketleri tüneğe çıkma, eve girme gibi yer değiştirmeleri kendi içinde yapar.)

## İskelet (42 kemik)

```
root
└─ hips
   ├─ spine ─ chest ─ neck1 ─ neck2 ─ head
   │            │                      ├─ jaw ─ tongue ─ tongue_tip
   │            │                      ├─ ear_R, ear_L
   │            │                      └─ eye_R, eye_L
   │            ├─ upperarm_R ─ forearm_R ─ wrist_R ─ paw_R
   │            └─ upperarm_L ─ forearm_L ─ wrist_L ─ paw_L
   ├─ thigh_R ─ shin_R ─ hock_R ─ hindpaw_R
   ├─ thigh_L ─ shin_L ─ hock_L ─ hindpaw_L
   └─ tail01 ─ tail02 ─ … ─ tail12
```

`_R` / `_L` kedinin kendi sağı ve solu. Köşe başına en çok 4 kemik etkisi vardır.

## Ağlar

`Govde`, `Kiyafet` (kazakta üç parça: gövde ve iki kol), `Gozler`, `GozKapaklari`, `Disler`, `Biyiklar`,
`Dil`, `AgizIci`, `OdulTupu`.

- **Göz kırpma:** `GozKapaklari` şekil ağırlıkları `[goz_yari, goz_kapali]`: açık `[0, 0]`, yarı `[1, 0]`, kapalı `[0, 1]`.
- **Ağız:** `jaw` kemiği döner; `Disler` üzerindeki `disler_acik` ağız açılınca dişleri uzatır.
- **Ödül tüpü:** `OdulTupu` yalnız `treat` hareketinde görünür (diğerlerinde ölçeği 0,0001).

Hareketler bunların hepsini kendisi ayarlar.

## Hareketler

### Kedi

| Ad | Süre (sn) | Döngü | Ne yapıyor |
|---|---|---|---|
| `walk` | 0,89 | evet | yürüme (yerinde; hız 0,32 m/s) |
| `stand` | 1,5 | evet | ayakta durma |
| `turn` | 0,46 |  | yerinde arkasına dönme |
| `sitdown` | 0,54 |  | oturmaya geçiş |
| `sit` | 3,08 | evet | oturma, ara sıra göz kırpma |
| `watch` | 16,0 |  | bakış yelpazesi (aşağıya bakın) |
| `yawn` | 1,57 |  | esneme |
| `happy` | 1,41 |  | memnun baş sallama |
| `lick` | 1,77 |  | pati yalama |
| `treat` | 0,82 | evet | ödül kreması yalama (tüp görünür) |
| `stretch` | 1,76 |  | gerinme |
| `liedown` | 0,62 |  | uzanmaya geçiş |
| `loaf` | 2,5 | evet | somun gibi yatma |
| `doze` | 1,06 |  | uykuya dalma |
| `sleep` | 2,3 | evet | uyku |
| `drape` | 2,5 | evet | kenardan sarkarak yatma |
| `held` | 1,0 | evet | kucağa alınmış |
| `crouch` | 0,4 |  | pusuya çömelme |
| `stalk` | 1,14 | evet | pusuda kıpırdanma |
| `leap` | 0,52 |  | sıçrama (yerinde; ilerletmek size kalıyor) |
| `land` | 0,48 |  | yere iniş |
| `swat` | 1,24 |  | pati atma |
| `sniff` | 2,06 |  | havayı koklama |
| `groom` | 2,17 |  | omzunu ve göğsünü yalama |
| `rub` | 1,72 |  | başını sürtme |
| `paw` | 1,45 |  | patisiyle iki kez dokunma |
| `slowblink` | 1,93 |  | size dönüp yavaşça göz kırpma |
| `flop` | 1,31 |  | yan devrilme |
| `side` | 2,67 | evet | yan yatıp uyuma (rüya görür) |
| `knead` | 2,9 |  | hamur yoğurma: öne eğilip ön patileriyle yeri bastırma |

`watch` kendi başına oynatılacak bir animasyon değil, bir bakış yelpazesidir: zamanı 0–16 sn arasında
gezdirdiğinizde oturan Dobby başını bir yandan öbür yana çevirir (ör. fareyi ya da oyuncuyu takip etmek için).

### Pencere (`pencere.glb` ile)

| Ad | Süre (sn) | Döngü | Ne yapıyor |
|---|---|---|---|
| `wup` | 1,21 |  | yatağa sıçrayıp çıkma |
| `wsit` | 4,0 | evet | yatakta, bir patisi kaloriferin üstünde, dışarıyı izleme (arkadan) |
| `wlook` | 1,12 |  | sağa sola bakma |
| `wback` | 2,19 |  | omzunun üstünden size bakma |
| `wkus` | 4,67 |  | dışarıya konan serçeyi izleme (serçenin kendisi modelde yok) |
| `kup` | 1,59 |  | yatağa sıçrayıp yan yatma (tersi: kalkıp inme) |
| `kuyku` | 4,0 | evet | yatakta, bir patisi kaloriferin üstünde uyuma |
| `kbak` | 1,91 |  | başını kaldırıp size bakma |

### Ev (`ev.glb` ile)

| Ad | Süre (sn) | Döngü | Ne yapıyor |
|---|---|---|---|
| `hin` | 1,26 |  | eve girip kapıda görünme |
| `hpeek` | 2,5 | evet | kapıdan bakma |
| `hchin` | 2,3 | evet | çenesini kollarına koyma |
| `harm` | 2,0 | evet | kolunu dışarı sarkıtıp yatma |
| `hside` | 2,59 | evet | içeride yan yatma |
| `hcene` | 0,86 |  | başını kollarına indirme |
| `hyan` | 1,05 |  | yana devrilme |
| `hdon` | 1,61 |  | içeri çekilip dönme |

## Bilinen sınırlar

- Işık sizin motorunuzun ışığıdır; renk ve ton masaüstündeki çizimden biraz farklı görünür.
  İnce tüy (kadife tüycükler) modelde yok.
- Kıyafetler gövde kemiklerine (kazağın kolları kol kemiklerine) bağlıdır. Kol çok döndüğünde küçük iç içe
  geçmeler olabilir; en belirgini örgü yelekte otururken kol altıdır.
- Yatma pozlarında kazağın kol ucu zeminin biraz altına inebilir; zemin koyduğunuzda görünmez.

## Yeniden üretmek

Çizimde bir şey değişirse modeller de oradan yeniden üretilir (Linux ya da WSL; `gcc` gerekir):

```bash
pip install numpy scipy scikit-image xatlas fast-simplification pillow
```

```bash
python3 cizim/model3d.py
```

Birkaç dakika sürer ve bu klasöre yazar. `--hizli` küçük dokularla deneme üretir, `--yalniz kedi` ya da
`--yalniz dekor` yalnız bir bölümü üretir; ilk argümanla başka bir çıktı klasörü verilebilir.
Kaynak: `cizim/model3d.py` ve `cizim/model3d.c`. Şekil ve renkler `cizim/dobby.c` içinden alınır.
