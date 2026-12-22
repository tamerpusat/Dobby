# Dobby'nin karelerini 3D modelden çizer. Var olan kareleri atlar, yarıda kalırsa yeniden çalıştırman yeter.
#   gcc -O3 -march=native -ffast-math -fopenmp dobby.c -o dobby -lm
#   python3 ciz.py kazak && python3 paketle.py kazak        (kıyafetler: kazak, cizgili, haki, orgu, sade)
#   python3 ciz.py kazak 2/4                                (işin dörtte ikincisi: birkaç bilgisayara bölmek için)
import subprocess,os,sys
from anims import *
def ciz(kiyafet,satirlar,ayar,pixelart=False):
    if satirlar: subprocess.run(['./dobby']+[str(a) for a in ayar],input="\n".join(satirlar)+"\n",text=True,check=True,env=dict(os.environ,YUMUSAK='1',KIYAFET=str(KIYAFETLER[kiyafet]),**({'PIXELART':'1'} if pixelart else {})))
def kareler(k):
    os.makedirs('ham/'+k,exist_ok=True)
    for a,(n,f,l) in CAT.items():
        for d,s in ((1,'r'),(-1,'l')):
            if a!='turn' or d>0: yield from ((d,f"{a} {i} {n} {d} ham/{k}/{a}_{s}_{i:02d}") for i in range(n))
    for a,(n,f,l) in HOUSE.items(): yield from ((0,f"{a} {i} {n} 1 ham/{k}/{a}_r_{i:02d}") for i in range(n))
if __name__=='__main__':
    k=sys.argv[1]; i,n=map(int,(sys.argv[2] if len(sys.argv)>2 else '1/1').split('/'))
    hep=[(d,s) for d,s in list(kareler(k))[i-1::n] if not os.path.exists(s.split()[-1])]
    for d in (1,-1): ciz(k,[s for e,s in hep if e==d],[CW,CH,S,CX*d,CB,3])
    ciz(k,[s for e,s in hep if e==0],[HW,HH,S,HX,HB,3,.20])
    px=[(d,s.replace(f'ham/{k}/',f'ham/{k}/px_')) for d,s in list(kareler(k))[i-1::n]]
    for d in (1,-1): ciz(k,[s for e,s in px if e==d],[PW,PH,PS,PCX*d,PCB,1],True)
    ciz(k,[s for e,s in px if e==0],[PHW,PHH,PS,PHX,PHB,1,.20],True)
