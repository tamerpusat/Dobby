# every movement: frames, frames a second, loop, both directions
CAT = dict(walk=(16,18,1), stand=(12,8,1), turn=(6,14,0), sitdown=(7,14,0), sit=(28,9,1), watch=(9,1,0), yawn=(16,10,0), happy=(16,11,0), lick=(20,11,0), treat=(10,12,1),
           stretch=(18,10,0), liedown=(7,12,0), loaf=(20,8,1), doze=(8,8,0), sleep=(16,7,1), drape=(20,8,1), held=(10,10,1),
           crouch=(5,14,0), stalk=(16,14,1), leap=(12,22,0), land=(6,14,0), swat=(18,14,0))
HOUSE = dict(house=(1,1,0), hin=(13,13,0), hpeek=(20,8,1), hchin=(16,7,1), harm=(14,7,1), hside=(18,7,1), hcene=(8,10,0), hyan=(10,10,0), hdon=(16,12,0))
S = 240; CW, CH, CX, CB = 460, 424, -.075, 88; HW, HH, HX, HB = 672, 432, -.012, 27
PS = 72; PW, PH, PCX, PCB = 144, 128, -6/72, 26; PHW, PHH, PHX, PHB = 202, 130, -1/72, 8   # pixel art: bir birim 72 piksel
KIYAFETLER = dict(kazak=0, cizgili=1, haki=2, sade=3, orgu=4)   # renkli kazağı, siyah kenarlı çizgili yeleği, haki yeleği, kıyafetsiz, annenin ördüğü
