#!/bin/bash
# Mac'te Dobby.app yapar (Xcode komut satırı araçları yeter): ./mac/derle.sh [sürüm]
set -euo pipefail
cd "$(dirname "$0")/.."; S="${1:-0.0.0}"; A=cikti/Dobby.app; rm -rf "$A"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
clang -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 -O2 -Wall -Wno-deprecated-declarations -fno-objc-arc -framework AppKit mac/main.m ortak/beyin.c -Iortak -o "$A/Contents/MacOS/Dobby"
sed "s/SURUM/$S/g" mac/Info.plist > "$A/Contents/Info.plist"; cp mac/Dobby.icns "$A/Contents/Resources/"; cp -R kareler kur.sh "$A/Contents/Resources/"
codesign --force -s - "$A"; codesign --verify --strict "$A"; (cd cikti && ditto -c -k --keepParent Dobby.app Dobby-mac.zip); ls -la cikti
