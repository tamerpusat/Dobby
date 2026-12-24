#!/bin/sh
# builds Dobby.exe with Mono
cd "$(dirname "$0")/.."; mkdir -p cikti; R=""; for f in kareler/*/*/*.png; do case "$f" in kareler/detayli/*) continue ;; esac; R="$R -resource:$f,$(echo "$f" | tr / .)"; done
# the extra realistic frames are not in the program but in Dobby-detayli.tar; whoever chooses that look downloads them
sh araclar/detayli-ozet.sh > cikti/detayli.ozet; R="$R -resource:cikti/detayli.ozet,kareler.detayli.ozet"
echo "[assembly: System.Reflection.AssemblyVersion(\"${1:-0.0.0}.0\")]" > cikti/surum.cs
x86_64-w64-mingw32-gcc -O3 -ffast-math -msse4.1 -w -static -s cizim/kediyap.c -o cikti/kediyap.exe -lm || exit 1   # gcc-mingw-w64-x86-64
# the brain of the Mac and Linux versions, as a small library that lies inside Dobby.exe
x86_64-w64-mingw32-gcc -O2 -w -shared -static -s -Iortak windows/kopru.c ortak/beyin.c -o cikti/dobby_beyin.dll -lm || exit 1
# against the real .NET Framework libraries, not the ones of Mono: some types live in other files there
A=/usr/lib/mono/4.5-api; mcs -nostdlib -lib:$A -r:$A/mscorlib.dll -r:$A/System.dll -r:$A/System.Core.dll -langversion:7 -optimize+ -target:winexe -platform:x64 -out:cikti/Dobby.exe -win32icon:windows/kaynak/dobby.ico -r:System.Windows.Forms.dll -r:System.Drawing.dll -resource:cikti/kediyap.exe,kediyap.exe -resource:cikti/dobby_beyin.dll,dobby_beyin.dll -resource:kareler/kareler.txt,kareler.kareler.txt $R windows/kaynak/*.cs cikti/surum.cs
