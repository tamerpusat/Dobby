#!/bin/sh
# builds Dobby.exe with Mono
cd "$(dirname "$0")/.."; mkdir -p cikti; R=""; for f in kareler/*/*/*.png; do R="$R -resource:$f,$(echo "$f" | tr / .)"; done
echo "[assembly: System.Reflection.AssemblyVersion(\"${1:-0.0.0}.0\")]" > cikti/surum.cs
# against the real .NET Framework libraries, not the ones of Mono: some types live in other files there
A=/usr/lib/mono/4.5-api; mcs -nostdlib -lib:$A -r:$A/mscorlib.dll -r:$A/System.dll -r:$A/System.Core.dll -langversion:7 -optimize+ -target:winexe -out:cikti/Dobby.exe -win32icon:windows/kaynak/dobby.ico -r:System.Windows.Forms.dll -r:System.Drawing.dll -resource:kareler/kareler.txt,kareler.kareler.txt $R windows/kaynak/*.cs cikti/surum.cs
