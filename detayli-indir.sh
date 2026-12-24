#!/bin/bash
# "Daha gerçekçi" görünümün karelerini indirir (Mac ve Linux; uygulama çağırır).
#   detayli-indir.sh <kaynak adresi> <hedef klasör> <indirilen dosya (ilerleme buradan okunur)>
set -euo pipefail
K="$1"; H="$2"; P="$3"
mkdir -p "$(dirname "$H")"; T="$(mktemp -d "$(dirname "$H")/.indiriliyor.XXXXXX")"; trap 'rm -rf "$T" "$P"' EXIT
ozet() { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1"; else sha256sum "$1"; fi | cut -d' ' -f1; }
curl -fsSL --retry 3 -o "$T/sha256" "$K/Dobby-detayli.tar.sha256"
curl -fsSL --retry 3 -o "$P" "$K/Dobby-detayli.tar"
[ "$(ozet "$P")" = "$(cut -d' ' -f1 "$T/sha256")" ]   # eksik ya da bozuk inen kullanılmaz
tar -xf "$P" -C "$T"; [ -d "$T/detayli" ]
rm -rf "$H"; mv "$T/detayli" "$H"
for d in "$(dirname "$H")"/detayli-*; do [ "$d" = "$H" ] || rm -rf "$d"; done   # eski kareler yer kaplamasın
