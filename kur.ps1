# Dobby'yi kurar ve başlatır (Windows 10 ve 11).
#   Kurmak için : irm https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.ps1 | iex
#   Kaldırmak   : $env:DOBBY='kaldir'; irm https://raw.githubusercontent.com/tamerpusat/Dobby/main/kur.ps1 | iex
# Yönetici izni istemez, yalnızca senin kullanıcı klasörüne yazar.
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
  $kaynak = if ($env:DOBBY_KAYNAK) { $env:DOBBY_KAYNAK } else { 'https://github.com/tamerpusat/Dobby/releases/latest/download' }
  $klasor = Join-Path $env:LOCALAPPDATA 'Dobby'; $exe = Join-Path $klasor 'Dobby.exe'; $yeni = Join-Path $klasor 'Dobby.yeni'
  function Kapat { Get-Process Dobby -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | ForEach-Object { $_.Kill(); $_.WaitForExit(5000) | Out-Null } }

  if ($env:DOBBY -eq 'kaldir') {
    $env:DOBBY = $null; Kapat
    Remove-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name Dobby -ErrorAction SilentlyContinue
    Remove-Item $klasor -Recurse -Force -ErrorAction SilentlyContinue
    $ayar = Join-Path $env:APPDATA 'Dobby'; $ses = Join-Path $ayar 'Sesler'   # senin koydugun ses kayitlari silinmez
    Get-ChildItem $ayar -Force -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne 'Sesler' } | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue
    if (Get-ChildItem $ses -ErrorAction SilentlyContinue) { Write-Host "`n  Ses kayitlarin duruyor: $ses" } else { Remove-Item $ayar -Recurse -Force -ErrorAction SilentlyContinue }
    Write-Host "`n  Dobby bu bilgisayardan kaldirildi.`n"; return
  }
  if (-not [Environment]::Is64BitOperatingSystem) { throw 'Dobby 64-bit Windows istiyor.' }
  Write-Host "`n  Dobby yola cikti...`n"
  New-Item $klasor -ItemType Directory -Force | Out-Null
  Invoke-WebRequest "$kaynak/Dobby.exe" -OutFile $yeni -UseBasicParsing
  $ozet = Join-Path $klasor 'Dobby.sha256'; Invoke-WebRequest "$kaynak/Dobby.exe.sha256" -OutFile $ozet -UseBasicParsing
  $beklenen = ((Get-Content $ozet -Raw).Trim() -split '\s+')[0]; Remove-Item $ozet
  if ((Get-FileHash $yeni -Algorithm SHA256).Hash -ne $beklenen) { Remove-Item $yeni; throw 'Dosya eksik ya da bozuk indi, hicbir sey kurulmadi. Tekrar dener misin?' }
  Kapat; Move-Item $yeni $exe -Force; Start-Process $exe
  Write-Host "  Dobby geldi!`n`n  Ekranin altinda dolasiyor. Tiklarsan sevilir, tutup tasiyabilirsin.`n  Bilgisayar her acildiginda kendisi gelir.`n  Ayarlar ve Cikis: saatin yanindaki Dobby simgesi.`n"
}
