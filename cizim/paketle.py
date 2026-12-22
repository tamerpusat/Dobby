# ham kareler -> kırpılmış sprite sheet'ler (gerçekçi, pixel art ve piksel) ve ölçülerinin listesi: python3 paketle.py kazak
import numpy as np,cv2,os,sys,glob,subprocess,re
from PIL import Image
from anims import *
OUT="../kareler"; P=4; K=sys.argv[1]; [os.makedirs(f"{OUT}/{s}/{K}",exist_ok=True) for s in ("gercekci","pixelart","piksel")]
def raw(a,s,i,house,ad=False): w,h=(HW,HH) if house else (CW,CH); return np.fromfile(f'ham/{K}/{a}_{s}_{i:02d}'+('.ad' if ad else ''),np.uint8).reshape(h,w,4)
def adyaz(o):   # piksel hâlinde evin duvarındaki ad: ad.h ile aynı harfler, aynı yer
    t=open('ad.h').read(); X,Y,Z=[float(re.search(rf'#define {n} ([.\d]+)f',t)[1]) for n in ('ADX','ADY','ADZ')]; harf=re.findall(r'^  "([#. ]+)"',t,re.M); c,s,ce,se=np.cos(.20),np.sin(.20),np.cos(.115),np.sin(.115); v=S/P
    x0=int(np.floor((X*c-Z*s-HX)*v+HW/P/2))-18; y0=int(np.floor(HH/P-HB/P-(-se*s*X+ce*Y-se*c*Z)*v))-8
    for j,r in enumerate(harf):
        for i,k in enumerate(r):
            if k=='#': o[y0+j,x0+i]=(27,25,31,255)
    return o
def rawpx(a,s,i,house): w,h=(PHW,PHH) if house else (PW,PH); return np.fromfile(f'ham/{K}/px_{a}_{s}_{i:02d}',np.uint8).reshape(h,w,4)
def small(a):   # to 60 pixels a unit: colour weighed by alpha
    f=a.astype(np.float32); al=f[...,3:]/255; rgb=(f[...,:3]/255)**2.2*al; h,w=a.shape[0]//P,a.shape[1]//P
    c=rgb[:h*P,:w*P].reshape(h,P,w,P,3).mean((1,3)); m=al[:h*P,:w*P].reshape(h,P,w,P).mean((1,3)); return (c/np.maximum(m,1e-4)[...,None]).clip(0,1)**(1/2.2)*255,m
def tone(c):   # a little more colour and contrast, and sharper
    lab=cv2.cvtColor((c/255).astype(np.float32),cv2.COLOR_RGB2LAB); lab[...,0]=np.clip((lab[...,0]-52)*1.16+53,0,100); lab[...,1:]*=1.22; return lab
def pixel(a,pal):
    c,m=small(a); b=cv2.GaussianBlur(c,(0,0),1.1); c=np.where((m>.9)[...,None],np.clip(c+(c-b)*.75,0,255),c); lab=tone(c); on=m>.5
    d=((lab[:,:,None,:]-pal[None,None])**2*np.array([1.0,1.3,1.3])).sum(-1); q=pal[d.argmin(-1)]; rgb=cv2.cvtColor(q.astype(np.float32),cv2.COLOR_LAB2RGB)*255
    k=np.array([[0,1,0],[1,1,1],[0,1,0]],np.uint8); pad=cv2.dilate(on.astype(np.uint8),k)>0; o=np.zeros(on.shape+(4,),np.uint8); o[on,:3]=rgb[on].clip(0,255); o[pad,3]=255; o[pad&~on,:3]=(38,31,36); return o
def palette():
    px=[]; rng=np.random.default_rng(1)
    for a in ['stand','sit','walk','yawn','lick','sleep','treat']:
        for s in 'rl':
            for f in sorted(glob.glob(f'ham/{K}/{a}_{s}_*'))[::5]:
                c,m=small(np.fromfile(f,np.uint8).reshape(CH,CW,4)); px.append(tone(c)[m>.95])
    px=np.concatenate(px).astype(np.float32); px=px[rng.permutation(len(px))[:60000]]; hs=[]
    for f in glob.glob(f'ham/{K}/hpeek_r_00')+glob.glob(f'ham/{K}/house_r_00'): c,m=small(np.fromfile(f,np.uint8).reshape(HH,HW,4)); hs.append(tone(c)[m>.95])
    def km(x,k): return cv2.kmeans(x,k,None,(3,40,.2),3,cv2.KMEANS_PP_CENTERS)[2]
    cv2.setRNGSeed(3); p=[km(px,40)]
    if hs: h=np.concatenate(hs).astype(np.float32); p.append(km(h[rng.permutation(len(h))[:20000]],12))
    ex=np.array([[230,240,248],[150,185,210],[95,130,160],[20,16,20],[245,238,230],[210,110,110]],np.float32)[None]/255; p.append(cv2.cvtColor(ex,cv2.COLOR_RGB2LAB)[0]); return np.concatenate(p)
def save(S,path,quant):
    if quant: cv2.imwrite(path,cv2.cvtColor(S,cv2.COLOR_RGBA2BGRA),[cv2.IMWRITE_PNG_COMPRESSION,9]); return
    # 256 colours: a strip with much of the blue of his eyes is laid beside the picture, so that this blue gets its places, and cut off again
    f=S.astype(int); eye=S[(f[...,3]>250)&(f[...,2]>f[...,1]+6)&(f[...,1]>f[...,0]+12)&(f[...,2]>110)]; h=S.shape[0]; T=S
    if len(eye): T=np.hstack([S,np.resize(eye,(h,max(8,S.shape[1]//14),4))])
    cv2.imwrite('ham/t.png',cv2.cvtColor(T,cv2.COLOR_RGBA2BGRA)); subprocess.run(['pngquant','--speed','1','--strip','--force','--output','ham/t2.png','ham/t.png'],check=True)
    Image.open('ham/t2.png').crop((0,0,S.shape[1],h)).save(path,optimize=True)
def sheet(fr,px,py,path,quant):
    al=np.max([f[...,3] for f in fr],0)>2; ys=np.where(al.any(1))[0]; xs=np.where(al.any(0))[0]; y0,y1,x0,x1=ys[0],ys[-1]+1,xs[0],xs[-1]+1; pad=0 if quant else 2; y0=max(0,y0-pad); x0=max(0,x0-pad); y1=min(al.shape[0],y1+pad); x1=min(al.shape[1],x1+pad)
    w,h=x1-x0,y1-y0; n=len(fr); cols=min(n,max(1,int(np.ceil(np.sqrt(n*h/w))))); rows=(n+cols-1)//cols; S=np.zeros((rows*h,cols*w,4),np.uint8)
    for i,f in enumerate(fr): r,c=divmod(i,cols); S[r*h:(r+1)*h,c*w:(c+1)*w]=f[y0:y1,x0:x1]
    save(S,path,quant); return cols,w,h,px-x0,py-y0
if __name__=='__main__':
    pal=palette(); L=[]; miss=[]
    for a,(n,fps,loop) in {**CAT,**HOUSE}.items():
        house=a in HOUSE
        for s in 'rl':
            if s=='l' and (house or a=='turn'): continue
            fr=[]; 
            for i in range(n):
                try: fr.append(raw(a,s,i,house))
                except (FileNotFoundError,ValueError): miss.append(f'{a}_{s}_{i}'); fr.append(fr[-1] if fr else (raw('stand',s,0,False) if not house else np.zeros((HH,HW,4),np.uint8)+(0)))
            d=1 if s=='r' else -1; px,py=(HW//2,HH-HB) if house else (round(CW/2-CX*S*d),CH-CB)
            if fr[0][...,3].max()==0: fr[0][-60:,200:400]=(140,130,125,255); fr=[fr[0]]*n
            g=sheet([raw(a,s,i,True,True) for i in range(n)] if house else fr,px,py,f'{OUT}/gercekci/{K}/{a}_{s}.png',False); L.append(f'gercekci/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
            pf=[adyaz(pixel(f,pal)) if house else pixel(f,pal) for f in fr]; g=sheet(pf,round(px/P),round(py/P),f'{OUT}/piksel/{K}/{a}_{s}.png',True); L.append(f'piksel/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
            ax,ay=(round(PHW/2+(HX-PHX)*PS),PHH-PHB) if house else (round(PW/2-PCX*PS*d),PH-PCB); g=sheet([rawpx(a,s,i,house) for i in range(n)],ax,ay,f'{OUT}/pixelart/{K}/{a}_{s}.png',True); L.append(f'pixelart/{K} {a} {s} {n} {fps} {loop} '+' '.join(map(str,g)))
    if miss: sys.exit('eksik kare: '+' '.join(miss))
    f=OUT+'/kareler.txt'; eski=[x for x in open(f).read().splitlines() if x.split(' ')[0] not in (f'gercekci/{K}',f'pixelart/{K}',f'piksel/{K}')] if os.path.exists(f) else []
    open(f,'w').write('\n'.join(sorted(eski+L))+'\n'); print(K,'tamam,',len(L),'sprite sheet')
