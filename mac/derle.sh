#!/bin/bash
# Mac'te Dobby.app yapar (Xcode komut satırı araçları yeter): ./mac/derle.sh [sürüm]
set -euo pipefail
cd "$(dirname "$0")/.."; S="${1:-0.0.0}"; A=cikti/Dobby.app; rm -rf "$A"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
B="-arch arm64 -arch x86_64 -mmacosx-version-min=11.0"
clang $B -O2 -Wall -Wno-deprecated-declarations -fno-objc-arc -framework AppKit -framework Vision -framework AVFoundation -framework CoreMedia mac/main.m mac/kedi.m ortak/beyin.c ortak/dil.c ortak/tahmin.c -Iortak -Imac -o "$A/Contents/MacOS/Dobby"
clang $B -O3 -ffast-math -Xarch_x86_64 -msse4.1 -w cizim/kediyap.c -o "$A/Contents/MacOS/kediyap"
sed "s/SURUM/$S/g" mac/Info.plist > "$A/Contents/Info.plist"; cp mac/Dobby.icns "$A/Contents/Resources/"; cp -R kareler kur.sh detayli-indir.sh "$A/Contents/Resources/"
# "Daha gerçekçi" kareler programda değil, ayrı dosyada (Dobby-detayli.tar); seçen indirir
rm -rf "$A/Contents/Resources/kareler/detayli"; sh araclar/detayli-ozet.sh > "$A/Contents/Resources/kareler/detayli.ozet"
codesign --force -s - "$A/Contents/MacOS/kediyap"; codesign --force -s - "$A"; codesign --verify --strict "$A"; (cd cikti && ditto -c -k --keepParent Dobby.app Dobby-mac.zip); ls -la cikti
