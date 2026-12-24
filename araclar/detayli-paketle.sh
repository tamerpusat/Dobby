#!/bin/sh
# yayına konacak dosya: cikti/Dobby-detayli.tar (ve özeti). Zaman ve sahip bilgisi sabit: aynı karelerden aynı dosya çıkar.
set -e; cd "$(dirname "$0")/.."; mkdir -p cikti
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -C kareler -cf cikti/Dobby-detayli.tar detayli 2>/dev/null || tar -C kareler -cf cikti/Dobby-detayli.tar detayli
cd cikti; if command -v shasum >/dev/null 2>&1; then shasum -a 256 Dobby-detayli.tar; else sha256sum Dobby-detayli.tar; fi > Dobby-detayli.tar.sha256
