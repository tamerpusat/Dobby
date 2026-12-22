# Widget'taki büyük resimler: oturan ve uyuyan Dobby, her kıyafetiyle
import subprocess,os,numpy as np,cv2
from anims import KIYAFETLER
os.makedirs('ham',exist_ok=True); D='../widget/resimler/'; os.makedirs(D,exist_ok=True)
for k,no in KIYAFETLER.items():
    for ad,kare,w,h,cx,cb in (('otur','watch 4 9',416,592,.030,23),('uyku','sleep 6 16',576,320,.052,42)):
        subprocess.run(['./dobby',str(w),str(h),'460',str(cx),str(cb),'3'],input=f'{kare} 1 ham/{ad}\n',text=True,check=True,env=dict(os.environ,YUMUSAK='1',KIYAFET=str(no)))
        cv2.imwrite(f'{D}{ad}-{k}.png',cv2.cvtColor(np.fromfile(f'ham/{ad}',np.uint8).reshape(h,w,4),cv2.COLOR_RGBA2BGRA),[cv2.IMWRITE_PNG_COMPRESSION,9])
