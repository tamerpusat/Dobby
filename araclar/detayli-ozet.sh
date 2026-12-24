#!/bin/sh
# "Daha gerçekçi" karelerin özeti ve toplam boyutu (bayt). Program bunu taşır; kareler değişmedikçe yeniden indirmez.
cd "$(dirname "$0")/../kareler" || exit 1
ozet() { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$@"; else sha256sum "$@"; fi; }
echo "$(find detayli -type f | LC_ALL=C sort | while read -r f; do ozet "$f"; done | ozet | cut -c1-16) $(cat detayli/*/*.png | wc -c | tr -d ' ')"
