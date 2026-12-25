# every movement: frames, frames a second, loop, both directions
CAT = dict(walk=(28,31.5,1), stand=(24,16,1), turn=(10,24,0), sitdown=(13,26,0), sit=(48,15.5,1), watch=(17,1,0), yawn=(34,21,0), happy=(32,22,0), lick=(40,22,0), treat=(20,24,1),
           stretch=(38,21,0), liedown=(14,24,0), loaf=(36,14.4,1), doze=(18,18,0), sleep=(30,13,1), drape=(36,14.4,1), held=(20,20,1),
           crouch=(9,25,0), stalk=(28,24.5,1), leap=(18,33,0), land=(10,23,0), swat=(32,25,0),
           sniff=(34,16,0), groom=(40,18,0), rub=(32,18,0), paw=(30,20,0), slowblink=(28,14,0), flop=(20,16,0), side=(32,12,1),
           knead=(42,14,0))   # videolarından: koklama, yalanma, sürtünme, pati, göz kırpma, yana yatma
# pencere tüneği: arkası dönük dışarıyı izler. Yalnız bir yöne (sağa) çizilir; window boş tünektir, ötekiler onun üstüne konur
WINDOW = dict(window=(1,1,0), wup=(30,24,0), wsit=(32,8,1), wlook=(25,16,0), wback=(36,16,0), wkus=(48,10,0))
TUNEK_EK = 120   # pencere kareleri bu kadar (240 piksellik birimde) daha yüksek çizilir: kalorifer ve ona asılı yatak
# sıcak yer, kaloriferin yatağı (pencereyle aynı tuvale): kup yatağa sıçrayıp yan yatar (tersine oynayınca iner), kuyku uyur, kbak başını kaldırıp bakar
SICAK = dict(kup=(36,22,0), kuyku=(32,8,1), kbak=(28,14,0))
# "Daha gerçekçi" görünüm: kareleri büyük olduğundan, yavaş bekleme döngüleri daha az kareyle çizilir (süreleri aynı kalır)
DETAYLI = dict(stand=(16,10.7,1), sit=(32,10.4,1), treat=(14,17,1), loaf=(24,9.6,1), sleep=(20,8.7,1), drape=(24,9.6,1), held=(14,14,1), side=(24,9,1),
               wsit=(24,6,1), wlook=(19,16,0), kuyku=(24,6,1), kbak=(22,11,0), wkus=(36,7.5,0), knead=(30,10,0), hpeek=(30,12,1), hchin=(20,8.7,1), harm=(18,9,1), hside=(22,8.5,1))
YENI = ('sniff','groom','rub','paw','slowblink','flop','side','knead') + tuple(WINDOW) + tuple(SICAK)   # sonradan eklenenler: mevcut karelere dokunmadan bunlar çizilebilir
def secim(argv):   # --yeni: sonradan eklenenler; --yalniz=a,b: yalnız bunlar; hiçbiri: None (hepsi)
    for a in argv:
        if a.startswith('--yalniz='): return tuple(a[9:].split(','))
    return YENI if '--yeni' in argv else None
def liste(d, detayli=False): return {a: (DETAYLI.get(a, v) if detayli else v) for a, v in d.items()}
HOUSE = dict(house=(1,1,0), hin=(30,23,0), hpeek=(44,17.6,1), hchin=(30,13,1), harm=(28,14,1), hside=(34,13.2,1), hcene=(18,22,0), hyan=(22,22,0), hdon=(38,23,0))
S = 240; CW, CH, CX, CB = 460, 424, -.075, 88; HW, HH, HX, HB = 672, 432, -.012, 27
PS = 72; PW, PH, PCX, PCB = 144, 128, -6/72, 26; PHW, PHH, PHX, PHB = 202, 130, -1/72, 8   # pixel art: bir birim 72 piksel
KIYAFETLER = dict(kazak=0, cizgili=1, haki=2, sade=3, orgu=4)   # renkli kazağı, siyah kenarlı çizgili yeleği, haki yeleği, kıyafetsiz, annenin ördüğü
