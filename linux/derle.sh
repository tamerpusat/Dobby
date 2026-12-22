#!/bin/sh
# gerekenler: gcc, pkg-config, libgtk-3-dev
set -e; cd "$(dirname "$0")/.."; S="${1:-0.0.0}"; rm -rf cikti/dobby; mkdir -p cikti/dobby
gcc -O2 -Wall -Wextra -Wno-misleading-indentation -Iortak -Ilinux -DSURUM="\"$S\"" linux/main.c linux/kedi.c ortak/beyin.c ortak/dil.c ortak/tahmin.c -o cikti/dobby/dobby $(pkg-config --cflags --libs gtk+-3.0 x11) -lm
gcc -O3 -ffast-math -msse4.1 -w cizim/kediyap.c -o cikti/dobby/kediyap -lm
cp -R kareler kur.sh cikti/dobby/; tar -C cikti -czf cikti/Dobby-linux.tar.gz dobby; ls -la cikti
