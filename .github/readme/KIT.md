# KAANTIUM README Kit

Her proje bir element. Bu klasör, README görsellerini `project.json` dosyasından üretir.

## Yeni projeye uygulama

1. `.github/readme/` klasörünü yeni repoya kopyala.
2. `project.json` dosyasını düzenle:
   - `symbol`: 2 harf (LeiaBox → `Lb`) · `number`: periyodik tablodaki sıra
   - `group`: `HW` · `AI` · `XR` · `APP` · `WEB` · `AUTO` (vurgu rengini belirler)
   - `stats`, `flow`, `pinmap` isteğe bağlı. Silersen o görsel üretilmez.
   - `roster`: tüm projelerin listesi. Her repoda aynı tutulmalı.
3. `python .github/readme/kaantium.py` komutunu çalıştır. `assets/` klasörüne açık/koyu SVG çiftleri üretilir.
4. LeiaBox `README.md` dosyasını iskelet olarak kullan: hero → nav → bölümler → footer.

## Kurallar

- Ana sayfada sadece özet ve en çok kullanılan bilgi kalır. Geri kalan her şey `<details>` içine girer.
- Details başlığı: `<summary><code>02.1</code> <b>Başlık</b> <sub>· kısa özet</sub></summary>`
- `<a name="…"></a>` satırından sonra **boş satır bırak**. Bırakmazsan `<picture>` bozulur.
- Emoji listesi, shields.io rozetleri ve gradyan kullanılmaz.
