# Dobby'ye haber ver

Dobby, kendi ayar klasöründeki `haber` adlı dosyayı her saniye okur ve siler. İçine tek bir sözcük yazman yeter:

| Yazılan | Dobby ne yapar |
|---|---|
| `gecti` (ya da `pass`) | ortaya gelip zıplar, sevinir |
| `kaldi` (ya da `fail`) | ortaya gelip pati atar |
| `bitti` (ya da `done`) | ortaya gelir, patisini uzatır, sana göz kırpar |

Haber dosyasının yeri:

| Sistem | Dosya |
|---|---|
| Linux | `~/.config/dobby/haber` |
| Mac | `~/Library/Application Support/Dobby/haber` |
| Windows | `%APPDATA%\Dobby\haber` |

"Rahatsız etme" açıkken haber yok sayılır. Beş dakikadan eski haber de sayılmaz. Hiçbir şey internete gitmez.

## TestNG ve Cucumber

Koşu bitince hepsi geçtiyse Dobby sevinir, biri bile kaldıysa pati atar. Cucumber senaryoları da sayılır
(`AbstractTestNGCucumberTests` ile TestNG üzerinden koşuyorlarsa).

1. [`testng/DobbyHaber.java`](testng/DobbyHaber.java) dosyasını `src/test/java/dobby/` altına koy.
2. [`testng/META-INF`](testng/META-INF/services/org.testng.ITestNGListener) klasörünü `src/test/resources/` altına kopyala.
   Böylece her koşuda kendiliğinden devreye girer. (İstersen bunun yerine `testng.xml` içine
   `<listeners><listener class-name="dobby.DobbyHaber"/></listeners>` ekle.)
3. `mvn test`

## Claude Code

İşi bitince ya da senden onay beklerken Dobby gelip haber versin. `~/.claude/settings.json` dosyasına
(Windows'ta `%USERPROFILE%\.claude\settings.json`) ekle; dosyada `hooks` zaten varsa içine birleştir.

Linux:

```json
{
  "hooks": {
    "Stop": [{ "hooks": [{ "type": "command", "command": "mkdir -p ~/.config/dobby && echo bitti > ~/.config/dobby/haber" }] }],
    "Notification": [{ "hooks": [{ "type": "command", "command": "mkdir -p ~/.config/dobby && echo bitti > ~/.config/dobby/haber" }] }]
  }
}
```

Mac'te komut: `mkdir -p "$HOME/Library/Application Support/Dobby" && echo bitti > "$HOME/Library/Application Support/Dobby/haber"`

Windows'ta (Git Bash ile): `mkdir -p "$APPDATA/Dobby" && echo bitti > "$APPDATA/Dobby/haber"`

Bunlar bu bilgisayarda çalışan Claude Code oturumları içindir; bulutta çalışan oturum senin Dobby'ne ulaşamaz.
