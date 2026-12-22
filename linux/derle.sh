#!/bin/sh
# gerekenler: gcc, pkg-config, libgtk-3-dev
set -e; cd "$(dirname "$0")/.."; S="${1:-0.0.0}"; rm -rf cikti/dobby; mkdir -p cikti/dobby
gcc -O2 -Wall -Wextra -Wno-misleading-indentation -Iortak -DSURUM="\"$S\"" linux/main.c ortak/beyin.c -o cikti/dobby/dobby $(pkg-config --cflags --libs gtk+-3.0 x11) -lm
cp -R kareler kur.sh cikti/dobby/; tar -C cikti -czf cikti/Dobby-linux.tar.gz dobby; ls -la cikti
