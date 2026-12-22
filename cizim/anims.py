# every movement: frames, frames a second, loop, both directions
CAT = dict(walk=(28,31.5,1), stand=(24,16,1), turn=(10,24,0), sitdown=(13,26,0), sit=(48,15.5,1), watch=(17,1,0), yawn=(34,21,0), happy=(32,22,0), lick=(40,22,0), treat=(20,24,1),
           stretch=(38,21,0), liedown=(14,24,0), loaf=(36,14.4,1), doze=(18,18,0), sleep=(30,13,1), drape=(36,14.4,1), held=(20,20,1),
           crouch=(9,25,0), stalk=(28,24.5,1), leap=(18,33,0), land=(10,23,0), swat=(32,25,0))
HOUSE = dict(house=(1,1,0), hin=(30,23,0), hpeek=(44,17.6,1), hchin=(30,13,1), harm=(28,14,1), hside=(34,13.2,1), hcene=(18,22,0), hyan=(22,22,0), hdon=(38,23,0))
S = 240; CW, CH, CX, CB = 460, 424, -.075, 88; HW, HH, HX, HB = 672, 432, -.012, 27
PS = 72; PW, PH, PCX, PCB = 144, 128, -6/72, 26; PHW, PHH, PHX, PHB = 202, 130, -1/72, 8   # pixel art: bir birim 72 piksel
KIYAFETLER = dict(kazak=0, cizgili=1, haki=2, sade=3, orgu=4)   # renkli kazağı, siyah kenarlı çizgili yeleği, haki yeleği, kıyafetsiz, annenin ördüğü
