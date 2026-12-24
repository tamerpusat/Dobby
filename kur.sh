#!/bin/bash
# Dobby'yi kurar ve başlatır (macOS ve Linux).
#   Kurmak için : curl -fsSL https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.sh | bash
#   Kaldırmak   : curl -fsSL https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.sh | bash -s kaldir
# Yönetici şifresi istemez, yalnızca senin kullanıcı klasörüne yazar.
set -euo pipefail

KAYNAK="${DOBBY_KAYNAK:-https://github.com/tamerpusat/Dobby/releases/latest/download}"
KIMLIK="io.github.tamerpusat.dobby"
GECICI=""

hata() { printf '\n  Olmadı: %s\n\n' "$1" >&2; exit 1; }
temizle() { if [ -n "$GECICI" ]; then rm -rf "$GECICI"; fi; }

ozet() { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1"; else sha256sum "$1"; fi | cut -d' ' -f1; }

indir() {   # dosyayı ve özetini indirir, ikisi tutmazsa durur
  curl -fL --retry 3 --progress-bar -o "$GECICI/$1" "$KAYNAK/$1" || hata "indirilemedi. İnternet bağlantını kontrol edip tekrar dener misin?"
  curl -fsSL --retry 3 -o "$GECICI/$1.sha256" "$KAYNAK/$1.sha256" || hata "indirilemedi. İnternet bağlantını kontrol edip tekrar dener misin?"
  [ "$(ozet "$GECICI/$1")" = "$(cut -d' ' -f1 "$GECICI/$1.sha256")" ] || hata "dosya eksik ya da bozuk indi, hiçbir şey kurulmadı. Tekrar dener misin?"
}

kapat() {   # çalışan Dobby varsa kapatır ve kapanmasını bekler
  local kim=(-u "$(id -u)" -x "$1")
  if [ "$sistem" = mac ]; then kim=(-a "${kim[@]}"); fi   # güncellemeyi Dobby başlattıysa Mac'teki pkill, -a olmadan onu atlar
  pkill "${kim[@]}" 2>/dev/null || return 0
  for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep "${kim[@]}" >/dev/null 2>&1 || return 0; sleep .3; done
  hata "çalışan Dobby kapanmadı. Menüsünden Çıkış deyip tekrar dener misin?"
}

mac_kur() {
  local surum; surum="$(sw_vers -productVersion | cut -d. -f1)"
  [ "$surum" -ge 11 ] || hata "Dobby macOS 11 ya da daha yenisini istiyor."
  indir Dobby-mac.zip
  ditto -x -k "$GECICI/Dobby-mac.zip" "$GECICI/acik"
  codesign --verify --deep "$GECICI/acik/Dobby.app" 2>/dev/null || hata "uygulama bozuk indi, hiçbir şey kurulmadı."
  kapat Dobby
  mkdir -p "$HOME/Applications"; rm -rf "$HOME/Applications/Dobby.app"
  mv "$GECICI/acik/Dobby.app" "$HOME/Applications/Dobby.app"
  open "$HOME/Applications/Dobby.app"
  printf '\n  🐾 Dobby geldi!\n\n'
  printf '  Ekranın altında dolaşıyor. Tıklarsan sevilir, tutup taşıyabilirsin.\n'
  printf '  Bilgisayar her açıldığında kendisi gelir.\n'
  printf '  Kıyafetleri, ayarları ve Çıkış: üst menüdeki 🐾 simgesi ya da sağ tık.\n\n'
}

mac_kaldir() {
  kapat Dobby
  rm -f "$HOME/Library/LaunchAgents/$KIMLIK.plist"
  rm -rf "$HOME/Applications/Dobby.app"
  local d="$HOME/Library/Application Support/Dobby"   # senin koyduğun ses kayıtları silinmez
  if [ -d "$d" ]; then find "$d" -mindepth 1 -maxdepth 1 ! -name Sesler -exec rm -rf {} +; rmdir "$d/Sesler" "$d" 2>/dev/null || true; fi
  if [ -d "$d/Sesler" ]; then printf '\n  Ses kayıtların duruyor: %s\n' "$d/Sesler"; fi
  defaults delete "$KIMLIK" >/dev/null 2>&1 || true
}

linux_kur() {
  [ "$(uname -m)" = x86_64 ] || hata "Linux sürümü şimdilik yalnızca 64 bit Intel/AMD bilgisayarlarda çalışıyor."
  indir Dobby-linux.tar.gz
  tar -xzf "$GECICI/Dobby-linux.tar.gz" -C "$GECICI"
  if ldd "$GECICI/dobby/dobby" 2>/dev/null | grep -q 'not found'; then
    hata "GTK 3 eksik. Önce şunu kur: sudo apt install libgtk-3-0  (Fedora: sudo dnf install gtk3)"
  fi
  kapat dobby
  mkdir -p "$HOME/.local/share"; rm -rf "$HOME/.local/share/dobby"
  mv "$GECICI/dobby" "$HOME/.local/share/dobby"
  nohup "$HOME/.local/share/dobby/dobby" >/dev/null 2>&1 &
  printf '\n  🐾 Dobby geldi!\n\n'
  printf '  Ekranın altında dolaşıyor. Tıklarsan sevilir, tutup taşıyabilirsin.\n'
  printf '  Bilgisayar her açıldığında kendisi gelir.\n'
  printf '  Kıyafetleri, ayarları ve Çıkış: Dobby'"'"'ye ya da evine sağ tıkla.\n\n'
}

linux_kaldir() {
  kapat dobby
  rm -f "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/dobby.desktop"
  rm -rf "$HOME/.local/share/dobby" "$HOME/.local/share/dobby-kediler" "$HOME/.local/share/dobby-detayli" "${XDG_CONFIG_HOME:-$HOME/.config}/dobby"
  if [ -d "$HOME/.local/share/dobby-sesler" ]; then printf '\n  Ses kayıtların duruyor: %s\n' "$HOME/.local/share/dobby-sesler"; fi   # senin koyduğun dosyalar silinmez
}

ana() {
  local sistem
  case "$(uname -s)" in Darwin) sistem=mac ;; Linux) sistem=linux ;; *) hata "bu bilgisayar desteklenmiyor. Windows için kur.ps1 var." ;; esac
  case "${1:-kur}" in
    kur) GECICI="$(mktemp -d)"; trap temizle EXIT; printf '\n  Dobby yola çıktı…\n\n'; "${sistem}_kur" ;;
    kaldir) "${sistem}_kaldir"; printf '\n  Dobby bu bilgisayardan kaldırıldı.\n\n' ;;
    *) hata "bilinmeyen seçenek: $1" ;;
  esac
}

ana "$@"   # en sonda: yarım inen dosya hiçbir şey çalıştırmaz
