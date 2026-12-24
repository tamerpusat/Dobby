# ham kareler -> kırpılmış sprite sheet'ler (gerçekçi, pixel art ve piksel) ve ölçülerinin listesi: python3 paketle.py kazak
#   --detayli   daha gerçekçi görünüm: yalnız büyük kareler, detayli/ klasörüne (ciz.py --detayli ile çizilmiş olmalı)
#   --yeni      yalnız sonradan eklenen hareketler (anims.YENI): öteki kareler ve listedeki satırları olduğu gibi kalır
import numpy as np,cv2,os,sys,glob,subprocess
from PIL import Image
from anims import *
ARG=[a for a in sys.argv[1:] if not a.startswith('--')]; DET='--detayli' in sys.argv; YALNIZ=secim(sys.argv)   # None: hepsi
OUT="../kareler"; P=4; K=ARG[0] if ARG else 'kazak'
STIL=('detayli',) if DET else ('gercekci','pixelart','piksel'); HAM=('ham/detayli-' if DET else 'ham/')+K
TUNEKTE=('wsit','wlook','wback')   # boş tüneğin (window) üstüne konanlar
BELIREN=('wup','sup')   # başında yalnız kedi (wupk, supk) ile karıştırılır: tünek ve cihaz yavaşça belirir
def ek(a): return TUNEK_EK if a in WINDOW or a=='wupk' else 0   # pencere kareleri daha yüksek
def raw(a,s,i,house): w,h=(HW,HH) if house else (CW,CH+ek(a)); return np.fromfile(f'{HAM}/{a}_{s}_{i:02d}',np.uint8).reshape(h,w,4)
def fark(f,taban,esik,s=None,alt=None):   # yalnız boş evden (ya da tünekten) farklı yerler saklanır; program bunu onun üstüne koyar. s: birimin pikseli, alt: zeminin altı
    m=(np.abs(f.astype(np.int16)-taban.astype(np.int16))>esik).any(-1); h,w=m.shape
    if s: kapi=np.zeros_like(m); kapi[max(0,int(h-alt-.92*s)):,max(0,int(w/2-1.10*s)):int(w/2+.14*s)]=1; m&=kapi   # evde yalnızca kapının çevresi
    o=np.where(m[...,None],f,0).astype(np.uint8); o[m,3]=np.maximum(f[m,3],3); return o
def rawpx(a,s,i,house): w,h=(PHW,PHH) if house else (PW,PH+ek(a)*PS//S); return np.fromfile(f'{HAM}/px_{a}_{s}_{i:02d}',np.uint8).reshape(h,w,4)
# tüneğe çıkarken boş tünek hareketin ilk yarısında yavaşça belirir: tam kare (tam) ile yalnız kedinin (kedi) karışımı
def gorunurluk(i,n,a='wup'):   # tünek hareketin ilk yarısında belirir; sıcak cihaz kedi havadayken (poses.h: cihaza)
    bas,son=(0,.45) if a=='wup' else (.32,.56); t=min(1,max(0,(i/(n-1)-bas)/(son-bas))); return t*t*(3-2*t)
def karistir(tam,kedi,a):
    F=tam.astype(np.float32)/255; C=kedi.astype(np.float32)/255; al=a*F[...,3:]+(1-a)*C[...,3:]; rgb=(a*F[...,:3]*F[...,3:]+(1-a)*C[...,:3]*C[...,3:])/np.maximum(al,1e-4)
    return (np.concatenate([rgb,al],-1)*255).round().clip(0,255).astype(np.uint8)
BAYER=(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])+.5)/16
def serp(tam,kedi,a):   # piksel görünümlerde yarı saydamlık yok: serpme desenle belirir
    h,w=tam.shape[:2]; m=a>np.tile(BAYER,(h//4+1,w//4+1))[:h,:w]; return np.where(m[...,None],tam,kedi)
def small(a):   # to 60 pixels a unit: colour weighed by alpha
    f=a.astype(np.float32); al=f[...,3:]/255; rgb=(f[...,:3]/255)**2.2*al; h,w=a.shape[0]//P,a.shape[1]//P
    c=rgb[:h*P,:w*P].reshape(h,P,w,P,3).mean((1,3)); m=al[:h*P,:w*P].reshape(h,P,w,P).mean((1,3)); return (c/np.maximum(m,1e-4)[...,None]).clip(0,1)**(1/2.2)*255,m
def tone(c):   # a little more colour and contrast, and sharper
    lab=cv2.cvtColor((c/255).astype(np.float32),cv2.COLOR_RGB2LAB); lab[...,0]=np.clip((lab[...,0]-52)*1.16+53,0,100); lab[...,1:]*=1.22; return lab
def pixel(a,pal):
    c,m=small(a); b=cv2.GaussianBlur(c,(0,0),1.1); c=np.where((m>.9)[...,None],np.clip(c+(c-b)*.75,0,255),c); lab=tone(c); on=m>.5
    d=((lab[:,:,None,:]-pal[None,None])**2*np.array([1.0,1.3,1.3])).sum(-1); q=pal[d.argmin(-1)]; rgb=cv2.cvtColor(q.astype(np.float32),cv2.COLOR_LAB2RGB)*255
    k=np.array([[0,1,0],[1,1,1],[0,1,0]],np.uint8); pad=cv2.dilate(on.astype(np.uint8),k)>0; o=np.zeros(on.shape+(4,),np.uint8); o[on,:3]=rgb[on].clip(0,255); o[pad,3]=255; o[pad&~on,:3]=(38,31,36); return o
def km(x,k): return cv2.kmeans(x,k,None,(3,40,.2),3,cv2.KMEANS_PP_CENTERS)[2]
def palette():
    px=[]; rng=np.random.default_rng(1)
    for a in ['stand','sit','walk','yawn','lick','sleep','treat']:
        for s in 'rl':
            for f in sorted(glob.glob(f'{HAM}/{a}_{s}_*'))[::5]:
                c,m=small(np.fromfile(f,np.uint8).reshape(CH,CW,4)); px.append(tone(c)[m>.95])
    px=np.concatenate(px).astype(np.float32); px=px[rng.permutation(len(px))[:60000]]; hs=[]
    for f in glob.glob(f'{HAM}/hpeek_r_00')+glob.glob(f'{HAM}/house_r_00'): c,m=small(np.fromfile(f,np.uint8).reshape(HH,HW,4)); hs.append(tone(c)[m>.95])
    cv2.setRNGSeed(3); p=[km(px,40)]
    if hs: h=np.concatenate(hs).astype(np.float32); p.append(km(h[rng.permutation(len(h))[:20000]],12))
    ex=np.array([[230,240,248],[150,185,210],[95,130,160],[20,16,20],[245,238,230],[210,110,110]],np.float32)[None]/255; p.append(cv2.cvtColor(ex,cv2.COLOR_RGB2LAB)[0]); return np.concatenate(p)
def eski_palet():   # yalnız yeni hareketler çizildiyse: var olan piksel kareleri hangi renkleri kullanıyorsa onlar
    renk=[]
    for f in glob.glob(f'{OUT}/piksel/{K}/*.png'):
        if os.path.basename(f).rsplit('_',1)[0] in YENI: continue   # sonradan eklenenlerin renkleri hesaba katılmaz
        im=np.array(Image.open(f).convert('RGBA')); renk.append(np.unique(im[im[...,3]==255][:,:3],axis=0))
    c=np.unique(np.concatenate(renk),axis=0); c=c[~(c==(38,31,36)).all(1)]
    return cv2.cvtColor(((c.astype(np.float32)+.5)/255)[None],cv2.COLOR_RGB2LAB)[0]
def pencere_paleti(pal,tunek):   # tüneğin renkleri yalnız pencere hareketlerinde palete eklenir
    c,m=small(tunek); x=tone(c)[m>.95].astype(np.float32); cv2.setRNGSeed(5); return np.concatenate([pal,km(x,14)])
def save(S,path,quant):
    if quant: cv2.imwrite(path,cv2.cvtColor(S,cv2.COLOR_RGBA2BGRA),[cv2.IMWRITE_PNG_COMPRESSION,9]); return
    # 256 colours: a strip with much of the blue of his eyes is laid beside the picture, so that this blue gets its places, and cut off again
    f=S.astype(int); eye=S[(f[...,3]>250)&(f[...,2]>f[...,1]+6)&(f[...,1]>f[...,0]+12)&(f[...,2]>110)]; h=S.shape[0]; T=S
    if len(eye): T=np.hstack([S,np.resize(eye,(h,max(8,S.shape[1]//14),4))])
    cv2.imwrite(f'{HAM}/t.png',cv2.cvtColor(T,cv2.COLOR_RGBA2BGRA)); subprocess.run(['pngquant','--speed','1','--strip','--force','--output',f'{HAM}/t2.png',f'{HAM}/t.png'],check=True)
    Image.open(f'{HAM}/t2.png').crop((0,0,S.shape[1],h)).save(path,optimize=True)
def sheet(fr,px,py,path,quant):
    al=np.max([f[...,3] for f in fr],0)>2; ys=np.where(al.any(1))[0]; xs=np.where(al.any(0))[0]; y0,y1,x0,x1=ys[0],ys[-1]+1,xs[0],xs[-1]+1; pad=0 if quant else 2; y0=max(0,y0-pad); x0=max(0,x0-pad); y1=min(al.shape[0],y1+pad); x1=min(al.shape[1],x1+pad)
    w,h=x1-x0,y1-y0; n=len(fr); cols=min(n,max(1,int(np.ceil(np.sqrt(n*h/w))))); rows=(n+cols-1)//cols; S=np.zeros((rows*h,cols*w,4),np.uint8)
    for i,f in enumerate(fr): r,c=divmod(i,cols); S[r*h:(r+1)*h,c*w:(c+1)*w]=f[y0:y1,x0:x1]
    save(S,path,quant); return cols,w,h,px-x0,py-y0
if __name__=='__main__':
    for s in STIL: os.makedirs(f"{OUT}/{s}/{K}",exist_ok=True)
    sec={a:v for a,v in liste({**CAT,**WINDOW,**SICAK,**HOUSE},DET).items() if (YALNIZ is None or a in YALNIZ) and a!='sbos'}
    pal=None if DET else (eski_palet() if YALNIZ is not None else palette()); L=[]; miss=[]
    if any(a in HOUSE for a in sec): e=raw('house','r',0,True); EV=(e,None,None) if DET else (e,pixel(e,pal),rawpx('house','r',0,True))
    if any(a in WINDOW for a in sec):
        w=raw('window','r',0,False)
        if not DET: wpal=pencere_paleti(pal,w); TUNEK=(w,pixel(w,wpal),rawpx('window','r',0,False))
        else: TUNEK=(w,None,None)
    if not DET and any(a in SICAK for a in sec): spal=pencere_paleti(pal,raw('sbos','r',0,False))   # cihazın renkleri yalnız sıcak cihaz hareketlerinde
    for a,(n,fps,loop) in sec.items():
        house=a in HOUSE; ust=house and a!='house'; pencere=a in WINDOW
        for s in 'rl':
            if s=='l' and (house or pencere or a in SICAK or a=='turn'): continue
            fr=[];
            for i in range(n):
                try: fr.append(raw(a,s,i,house))
                except (FileNotFoundError,ValueError): miss.append(f'{a}_{s}_{i}'); fr.append(fr[-1] if fr else (raw('stand',s,0,False) if not house else np.zeros((HH,HW,4),np.uint8)+(0)))
            d=1 if s=='r' else -1; px,py=(HW//2,HH-HB) if house else (round(CW/2-CX*S*d),CH+ek(a)-CB)
            if fr[0][...,3].max()==0: fr[0][-60:,200:400]=(140,130,125,255); fr=[fr[0]]*n
            if a in BELIREN: kedi=[raw(a+'k',s,i,False) for i in range(n)]; gf=[karistir(f,c,gorunurluk(i,n,a)) for i,(f,c) in enumerate(zip(fr,kedi))]
            else: gf=[fark(f,TUNEK[0],3) for f in fr] if a in TUNEKTE else [fark(f,EV[0],3,S,HB) for f in fr] if ust else fr
            g=sheet(gf,px,py,f'{OUT}/{STIL[0]}/{K}/{a}_{s}.png',False); L.append(f'{STIL[0]}/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
            if DET: continue
            pl=wpal if pencere else spal if a in SICAK else pal; pf=[pixel(f,pl) for f in fr]
            if a in BELIREN: pf=[serp(f,pixel(c,pl),gorunurluk(i,n,a)) for i,(f,c) in enumerate(zip(pf,kedi))]
            elif a in TUNEKTE: pf=[fark(f,TUNEK[1],0) for f in pf]
            elif ust: pf=[fark(f,EV[1],0,S/P,HB/P) for f in pf]
            g=sheet(pf,round(px/P),round(py/P),f'{OUT}/piksel/{K}/{a}_{s}.png',True); L.append(f'piksel/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
            ax,ay=(round(PHW/2+(HX-PHX)*PS),PHH-PHB) if house else (round(PW/2-PCX*PS*d),PH+ek(a)*PS//S-PCB); xf=[rawpx(a,s,i,house) for i in range(n)]
            if a in BELIREN: xf=[serp(f,rawpx(a+'k',s,i,False),gorunurluk(i,n,a)) for i,f in enumerate(xf)]
            elif a in TUNEKTE: xf=[fark(f,TUNEK[2],0) for f in xf]
            elif ust: xf=[fark(f,EV[2],0,PS,PHB) for f in xf]
            g=sheet(xf,ax,ay,f'{OUT}/pixelart/{K}/{a}_{s}.png',True); L.append(f'pixelart/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
    if miss: sys.exit('eksik kare: '+' '.join(miss))
    f=OUT+'/kareler.txt'; yazilan={tuple(x.split(' ')[:3]) for x in L}; stiller={f'{s}/{K}' for s in STIL}
    eski=[x for x in (open(f).read().splitlines() if os.path.exists(f) else []) if tuple(x.split(' ')[:3]) not in yazilan and (YALNIZ is not None or x.split(' ')[0] not in stiller)]
    open(f,'w').write('\n'.join(sorted(eski+L))+'\n'); print(STIL[0],K,'tamam,',len(L),'sprite sheet')
