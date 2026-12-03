<a name="top"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/hero-dark.svg">
  <img alt="LeiaBox — Figürünü koy, hikâye başlasın. ESP32 · RC522 · ILI9341 · DFPlayer" src=".github/readme/assets/hero-light.svg" width="100%">
</picture>

<p align="center">
<a href="#genel"><picture><source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/nav-genel-dark.svg"><img alt="01 Genel Bakış" src=".github/readme/assets/nav-genel-light.svg"></picture></a>
<a href="#nasil"><picture><source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/nav-nasil-dark.svg"><img alt="02 Nasıl Çalışır" src=".github/readme/assets/nav-nasil-light.svg"></picture></a>
<a href="#kurulum"><picture><source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/nav-kurulum-dark.svg"><img alt="03 Kurulum" src=".github/readme/assets/nav-kurulum-light.svg"></picture></a>
<a href="#donanim"><picture><source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/nav-donanim-dark.svg"><img alt="04 Donanım" src=".github/readme/assets/nav-donanim-light.svg"></picture></a>
<a href="#gelistirme"><picture><source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/nav-gelistirme-dark.svg"><img alt="05 Geliştirme" src=".github/readme/assets/nav-gelistirme-light.svg"></picture></a>
</p>

<a href="pics/fig01-yerlestir-dinle-kaldir.jpg"><img alt="LeiaBox kullanım akışı: figürü yerleştir, hikâyeyi dinle, figürü kaldır" src="pics/fig01-yerlestir-dinle-kaldir.jpg" width="100%"></a>
<p align="right"><sub><code>FIG. 01</code> &nbsp;YERLEŞTİR · DİNLE · KALDIR</sub></p>

<br>

<a name="genel"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/sec-genel-dark.svg">
  <img alt="01 — Genel Bakış" src=".github/readme/assets/sec-genel-light.svg" width="100%">
</picture>

**LeiaBox**, çocuklar için ekranı olan ama ekrana bağlamayan bir hikâye kutusu. Kutuya bir figür koyarsın, figürün içindeki RFID etiketi okunur, o karakterin hikâyesi hoparlörden çalmaya başlar. Figürü kaldırınca hikâye durur, geri koyunca kaldığı yerden devam eder. Ekran sadece figürün görselini ve beş dokunmatik kontrolü gösterir.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/stats-dark.svg">
  <img alt="4 figür · 12 bölüm · 100 ms duraklama · 320×240 dokunmatik ekran" src=".github/readme/assets/stats-light.svg" width="100%">
</picture>

<a href="pics/fig02-hikayelere-dokunarak-kesfet.jpg"><img alt="LeiaBox tanıtım: faydalar, kullanım adımları ve kutu içeriği" src="pics/fig02-hikayelere-dokunarak-kesfet.jpg" width="100%"></a>
<p align="right"><sub><code>FIG. 02</code> &nbsp;EKRANDAN FAZLASI · HİKÂYELERE YAKIN BİR YOL</sub></p>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/features-dark.svg">
  <img alt="Öne çıkanlar: RFID figür tanıma, zengin ses, dokunmatik ekran, şarj edilebilir pil, çocuk dostu tasarım, genişletilebilir" src=".github/readme/assets/features-light.svg" width="100%">
</picture>

<div align="right"><sub><a href="#top">↑ BAŞA DÖN</a></sub></div>

<a name="nasil"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/sec-nasil-dark.svg">
  <img alt="02 — Nasıl Çalışır" src=".github/readme/assets/sec-nasil-light.svg" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/flow-dark.svg">
  <img alt="Sinyal akışı: Figür → RC522 → ESP32 → DFPlayer → Hoparlör; ESP32 ↔ TFT + Touch; microSD → DFPlayer" src=".github/readme/assets/flow-light.svg" width="100%">
</picture>

<table>
<tr>
<td width="50%" valign="top">

**Figürle kontrol**

| Hareket | Sonuç |
|:--|:--|
| <kbd>yeni figür koy</kbd> | Görsel yüklenir, 1. bölüm başlar |
| <kbd>figürü kaldır</kbd> | ~100 ms içinde duraklar |
| <kbd>aynı figürü geri koy</kbd> | Kaldığı yerden devam eder |
| <kbd>bölüm biter</kbd> | Sıradaki bölüme geçer, sonda başa döner |

</td>
<td width="50%" valign="top">

**Dokunmatik kontrol**

| Buton | İşlev |
|:--:|:--|
| <kbd>⏮</kbd> | Önceki bölüm |
| <kbd>−</kbd> <kbd>+</kbd> | Ses seviyesi (0–10 → DF 0–30) |
| <kbd>⏯</kbd> | Oynat / duraklat |
| <kbd>⏭</kbd> | Sonraki bölüm |

</td>
</tr>
</table>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/characters-dark.svg">
  <img alt="Karakterler: 01 Hacivat & Karagöz, 02 Kırmızı Başlıklı Kız, 03 Köpek, 04 Pinokyo — her biri 3 bölüm" src=".github/readme/assets/characters-light.svg" width="100%">
</picture>
<p align="right"><sub><code>KARAKTERLER</code> &nbsp;ekranda gösterilen firmware görselleri · 150×150 RGB565</sub></p>

<details>
<summary><code>02.1</code> <b>Figür ve hikâye eşleşmesi</b> <sub>· 4 figür · SD klasörleri</sub></summary>
<br>

| No | Figür | UID | SD klasörü | Bölüm |
|:--:|:--|:--|:--|:--:|
| 01 | Hacivat & Karagöz | `56:F4:1C:06` | `/01/001–003.mp3` | 3 |
| 02 | Kırmızı Başlıklı Kız | `1D:4C:D3:E8:11:10:80` | `/02/001–003.mp3` | 3 |
| 03 | Köpek | `C7:DF:F3:05` | `/03/001–003.mp3` | 3 |
| 04 | Pinokyo | `1D:4B:D3:E8:11:10:80` | `/04/001–003.mp3` | 3 |

Eşleşme `software/src/main_v2.ino` içindeki `figurePlaylists[]` dizisinde tanımlı. Ayrıntı: [`software/stories`](software/stories/README.md)

</details>

<div align="right"><sub><a href="#top">↑ BAŞA DÖN</a></sub></div>

<a name="kurulum"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/sec-kurulum-dark.svg">
  <img alt="03 — Kurulum" src=".github/readme/assets/sec-kurulum-light.svg" width="100%">
</picture>

<table>
<tr>
<td width="33%" valign="top">

**`1` Kütüphaneler**

Arduino IDE → Kart: **ESP32 Dev Module**.<br>
Library Manager'dan şunları kur:
`Adafruit GFX` · `Adafruit ILI9341` · `XPT2046_Touchscreen` · `MFRC522` · `DFRobotDFPlayerMini`

</td>
<td width="33%" valign="top">

**`2` SD kart**

FAT32 biçimlendir. Her figür için iki haneli bir klasör, içine üç haneli dosyalar:

```
/01/001.mp3
/01/002.mp3
/02/001.mp3 …
```

</td>
<td width="33%" valign="top">

**`3` Yükle**

`main_v2.ino`, `icons.h` ve `figures.h` dosyalarını aynı sketch klasörüne koy, derle ve yükle. Seri monitör: **115200**.

Figürü koy. Hikâye başlar.

</td>
</tr>
</table>

<details>
<summary><code>03.1</code> <b>arduino-cli ile kurulum</b> <sub>· terminal tercih edenler için</sub></summary>
<br>

```bash
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit GFX Library" "Adafruit ILI9341" "XPT2046_Touchscreen" "MFRC522" "DFRobotDFPlayerMini"

# sketch klasörü .ino dosyasıyla aynı adı taşımalı
mkdir -p build/main_v2 && cp software/src/{main_v2.ino,icons.h,figures.h} build/main_v2/
arduino-cli compile --fqbn esp32:esp32:esp32 build/main_v2
arduino-cli upload  --fqbn esp32:esp32:esp32 -p <PORT> build/main_v2
```

</details>

<details>
<summary><code>03.2</code> <b>Sorun giderme</b> <sub>· 4 yaygın durum</sub></summary>
<br>

| Belirti | Kontrol et |
|:--|:--|
| DFPlayer ses vermiyor | SD kart FAT32 mi, klasörler `01`, dosyalar `001.mp3` biçiminde mi? GPIO17 → DF RX hattında 1 kΩ direnç var mı, GND ortak mı? |
| Figür tanınmıyor | Seri monitörde `[RFID] GİRİŞ, UID = …` satırını bul, o UID'yi `figurePlaylists[]` dizisine ekle. |
| Dokunmatik kayık / ters | `X_MIN` `X_MAX` `Y_MIN` `Y_MAX` kalibrasyon değerlerini kendi panelinle güncelle. |
| Ekran beyaz kalıyor | SPI hattını (18 / 19 / 23) ve TFT `CS 15` · `DC 4` · `RST 2` bağlantılarını kontrol et. |

</details>

<div align="right"><sub><a href="#top">↑ BAŞA DÖN</a></sub></div>

<a name="donanim"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/sec-donanim-dark.svg">
  <img alt="04 — Donanım" src=".github/readme/assets/sec-donanim-light.svg" width="100%">
</picture>

<a href="pics/fig03-dokunulabilir-hikayeler.jpg"><img alt="LeiaBox patlatılmış görünüm, ana bileşenler ve ölçüler" src="pics/fig03-dokunulabilir-hikayeler.jpg" width="100%"></a>
<p align="right"><sub><code>FIG. 03</code> &nbsp;PATLATILMIŞ GÖRÜNÜM · ANA BİLEŞENLER</sub></p>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/specs-dark.svg">
  <img alt="Teknik özellikler: ESP32-WROOM-32D, 2.8″ 320×240 dokunmatik TFT, MFRC522 RFID, DFPlayer Mini, 18650 pil, USB-C şarj, Ø98×112 mm" src=".github/readme/assets/specs-light.svg" width="100%">
</picture>


<details>
<summary><code>04.1</code> <b>Malzeme listesi</b> <sub>· 11 kalem</sub></summary>
<br>

| # | Parça | Görev |
|:--:|:--|:--|
| 01 | ESP32-WROOM-32D DevKit | Ana kontrolcü |
| 02 | 2.8″ ILI9341 SPI TFT + XPT2046 | 320×240 ekran ve dokunmatik |
| 03 | RC522 RFID modülü | Figür UID okuma (13.56 MHz) |
| 04 | DFPlayer Mini + microSD | MP3 çözümleme ve depolama |
| 05 | 2× hoparlör | Ses çıkışı |
| 06 | 3.5 mm stereo jak | Kulaklık çıkışı |
| 07 | 18650 Li-ion hücre + yuva | Güç kaynağı |
| 08 | TP4056 USB-C şarj modülü | Pil şarjı |
| 09 | XL6009 yükseltici dönüştürücü | Voltaj yükseltme |
| 10 | Sürgülü anahtar | Aç / kapa |
| 11 | 1 kΩ direnç · RFID etiketli figürler | UART seri direnci · karakterler |

Bağlantı görseli: [`circuit/image.png`](circuit/image.png)

</details>

<details>
<summary><code>04.2</code> <b>Pin haritası</b> <sub>· ESP32 ↔ 4 modül · paylaşımlı SPI</sub></summary>
<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/pinmap-dark.svg">
  <img alt="ESP32 pin haritası: SPI 18/19/23 paylaşımlı; TFT CS15 DC4 RST2; Touch CS21 IRQ22; RFID SS5 RST0; DFPlayer UART2 16/17" src=".github/readme/assets/pinmap-light.svg" width="100%">
</picture>

```cpp
// main_v2.ino
#define TFT_SCK      18   // SPI · TFT + touch + RFID ortak
#define TFT_MISO     19
#define TFT_MOSI     23
#define TFT_CS       15
#define TFT_DC        4
#define TFT_RST       2
#define TOUCH_CS     21
#define TOUCH_IRQ    22
#define RFID_SS_PIN   5
#define RFID_RST_PIN  0
mySerial.begin(9600, SERIAL_8N1, 16, 17);   // DFPlayer · UART2 (RX, TX)
```

</details>

<div align="right"><sub><a href="#top">↑ BAŞA DÖN</a></sub></div>

<a name="gelistirme"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/sec-gelistirme-dark.svg">
  <img alt="05 — Geliştirme" src=".github/readme/assets/sec-gelistirme-light.svg" width="100%">
</picture>

<details>
<summary><code>05.1</code> <b>Yeni figür ekle</b> <sub>· 4 adım</sub></summary>
<br>

1. **UID'yi oku.** Etiketi okuyucuya yaklaştır, seri monitörde `[RFID] GİRİŞ, UID = …` satırını kopyala.
2. **Sesleri koy.** SD karta yeni bir klasör aç: `/05/001.mp3`, `/05/002.mp3` …
3. **Eşleştir.** `figurePlaylists[]` dizisine bir satır ekle:
   ```cpp
   { "AA:BB:CC:DD", "Yeni Figür", 5, 3 },   // UID, isim, klasör, bölüm sayısı
   ```
4. **Görsel (isteğe bağlı).** 150×150 görseli RGB565 dizisine çevir, `figures.h` dosyasına ekle ve `getFigureImage()` fonksiyonuna bağla.

</details>

<details>
<summary><code>05.2</code> <b>Proje yapısı</b></summary>
<br>

```
LeiaBox
├── circuit/            bağlantı görseli
├── software/
│   ├── src/
│   │   ├── main_v2.ino     güncel firmware · ikon arayüz
│   │   ├── main.ino        v1 · çizimle üretilen arayüz
│   │   ├── icons.h         RGB565 buton ikonları (normal + basılı)
│   │   ├── figures.h       150×150 RGB565 figür görselleri
│   │   └── v3/             sıradaki sürüm
│   ├── stories/        figür ↔ hikâye eşleşmesi
│   └── test/           ekran/touch ve mp3 deneme sketch'leri
├── pics/               ürün görselleri (FIG. 01–03)
└── .github/readme/     README içeriği (project.json) · görseller kaantium/kaantium_template kit ile üretilir
```

</details>

<details>
<summary><code>05.3</code> <b>Yol haritası</b></summary>
<br>

- [x] RFID ile figür tanıma ve klasör bazlı playlist
- [x] Figür kaldırılınca duraklat, geri gelince devam et
- [x] RGB565 ikonlu dokunmatik arayüz ve figür görselleri
- [x] Bölüm bitince otomatik sıradaki bölüm
- [ ] v3 · `software/src/v3`

</details>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/assets/footer-dark.svg">
  <img alt="KAANTIUM — Her proje bir element." src=".github/readme/assets/footer-light.svg" width="100%">
</picture>
