# Dobby'nin karelerini 3D modelden çizer. Var olan kareleri atlar, yarıda kalırsa yeniden çalıştırman yeter.
#   gcc -O3 -march=native -ffast-math -fopenmp dobby.c -o dobby -lm
#   gcc -O3 -march=native -ffast-math -fopenmp -DDETAYLI dobby.c -o dobby_detayli -lm     (daha gerçekçi görünüm)
#   python3 ciz.py kazak && python3 paketle.py kazak        (kıyafetler: kazak, cizgili, haki, orgu, sade)
#   python3 ciz.py kazak 2/4                                (işin dörtte ikincisi: birkaç bilgisayara bölmek için)
#   python3 ciz.py --detayli sade && python3 paketle.py --detayli sade
#   python3 ciz.py --yeni kazak && python3 paketle.py --yeni kazak     (yalnız sonradan eklenen hareketler)
#   python3 ciz.py --yalniz=window,kup,kuyku,kbak kazak && python3 paketle.py --yalniz=window,kup,kuyku,kbak kazak   (yalnız bunlar)
import subprocess,os,sys
from anims import *
def ciz(kiyafet,satirlar,ayar,pixelart=False,detayli=False):
    if satirlar: subprocess.run(['./dobby_detayli' if detayli else './dobby']+[str(a) for a in ayar],input="\n".join(satirlar)+"\n",text=True,check=True,env=dict(os.environ,YUMUSAK='1',KIYAFET=str(KIYAFETLER[kiyafet]),**({'PIXELART':'1'} if pixelart else {})))
def kareler(k,detayli=False,yeni=None):   # yeni: yalnız bu hareketler
    ham='ham/detayli-'+k if detayli else 'ham/'+k; os.makedirs(ham,exist_ok=True)
    sec=lambda d: {a:v for a,v in liste(d,detayli).items() if yeni is None or a in yeni}
    for a,(n,f,l) in sec(CAT).items():
        for d,s in ((1,'r'),(-1,'l')):
            if a!='turn' or d>0: yield from ((d,f"{a} {i} {n} {d} {ham}/{a}_{s}_{i:02d}") for i in range(n))
    for a,(n,f,l) in sec(WINDOW).items():   # 2: pencere, daha yüksek tuvale
        yield from ((2,f"{a} {i} {n} 1 {ham}/{a}_r_{i:02d}") for i in range(n))
        if a=='wup': yield from ((2,f"wupk {i} {n} 1 {ham}/wupk_r_{i:02d}") for i in range(n))   # tüneksiz kedi: tünek yavaşça belirsin diye
    for a,(n,f,l) in sec(SICAK).items():   # kalorifer yatağı: pencereyle aynı tuval
        yield from ((2,f"{a} {i} {n} 1 {ham}/{a}_r_{i:02d}") for i in range(n))
        if a=='kup': yield from ((2,f"kupk {i} {n} 1 {ham}/kupk_r_{i:02d}") for i in range(n))   # yataksız kedi: yatak yavaşça belirsin diye
    for a,(n,f,l) in sec(HOUSE).items(): yield from ((0,f"{a} {i} {n} 1 {ham}/{a}_r_{i:02d}") for i in range(n))
if __name__=='__main__':
    arg=[a for a in sys.argv[1:] if not a.startswith('--')]; detayli='--detayli' in sys.argv; yeni=secim(sys.argv)
    k=arg[0]; i,n=map(int,(arg[1] if len(arg)>1 else '1/1').split('/'))
    hepsi=list(kareler(k,detayli,yeni)); hep=[(d,s) for d,s in hepsi[i-1::n] if not os.path.exists(s.split()[-1])]
    for d in (1,-1): ciz(k,[s for e,s in hep if e==d],[CW,CH,S,CX*d,CB,3],detayli=detayli)
    ciz(k,[s for e,s in hep if e==0],[HW,HH,S,HX,HB,3,.20],detayli=detayli)
    ciz(k,[s for e,s in hep if e==2],[CW,CH+TUNEK_EK,S,CX,CB,3],detayli=detayli)
    if detayli: sys.exit(0)   # ayrıntılı görünümün pixel art hâli yoktur
    ham='ham/'+k; px=[(d,s.replace(f'{ham}/',f'{ham}/px_')) for d,s in hepsi[i-1::n]]; px=[(d,s) for d,s in px if not os.path.exists(s.split()[-1])]
    for d in (1,-1): ciz(k,[s for e,s in px if e==d],[PW,PH,PS,PCX*d,PCB,1],True)
    ciz(k,[s for e,s in px if e==0],[PHW,PHH,PS,PHX,PHB,1,.20],True)
    ciz(k,[s for e,s in px if e==2],[PW,PH+TUNEK_EK*PS//S,PS,PCX,PCB,1],True)
