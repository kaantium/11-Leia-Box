#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <MFRC522.h>
#include "SPIFFS.h"
#include "DFRobotDFPlayerMini.h"
#include "icons.h"
#include "figures.h"
#include "esp_heap_caps.h"   // heap_caps_malloc / MALLOC_CAP_DMA için

struct FigurePlaylist;   // Arduino'nun otomatik prototipi için önden tip tanıtımı

// ---------------- TFT & TOUCH ----------------
#define TFT_CS   15
#define TFT_DC   4
#define TFT_RST  2

#define TOUCH_CS 21
#define TOUCH_IRQ 22

#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_SCK  18

// ---------------- RFID ----------------
#define RFID_SS_PIN  5
#define RFID_RST_PIN 0

// ---------------- Renkler ----------------
// #D9D9D9 -> yaklaşık RGB565: 0xD6BA
#define BG_COLOR 0xD6BA

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);
MFRC522 mfrc(RFID_SS_PIN, RFID_RST_PIN);
HardwareSerial mySerial(2);
DFRobotDFPlayerMini player;

// ---------------- Touch kalibrasyon ----------------
#define X_MIN  434
#define X_MAX  3823
#define Y_MIN  424
#define Y_MAX  3584

// ---------------- Buton tipleri ----------------
enum ButtonType : uint8_t {
  BTN_PREV_STORY = 0,   // Önceki hikaye
  BTN_BACK_10    = 1,   // Şimdi: Volume down
  BTN_PLAY_PAUSE = 2,   // Oynat / Duraklat
  BTN_FWD_10     = 3,   // Şimdi: Volume up
  BTN_NEXT_STORY = 4    // Sonraki hikaye
};

// ---------------- ICON BUTON yapısı ----------------
struct IconButton {
  int x, y, w, h;
  ButtonType type;
  const uint8_t* imgNormal;   // PROGMEM’deki normal ikon
  const uint8_t* imgPressed;  // PROGMEM’deki pressed ikon
  bool pressed;
};

const int BTN_W = 54;
const int BTN_H = 54;
const int GAP   = 10;

// Alt bar: 320x240, rotation(3)
const int BUTTON_ROW_Y = 170;

IconButton iconButtons[5];
const int iconButtonCount = sizeof(iconButtons) / sizeof(iconButtons[0]);

// Figür görseli için (PNG'den çevrilmiş RGB565 bitmap)
const int FIGURE_IMG_W = 150;
const int FIGURE_IMG_H = 150;

// ---------------- Player durumu ----------------
int volumeLevel = 6;   // 0..10

enum PlayerState {
  STATE_STOPPED,
  STATE_PLAYING,
  STATE_PAUSED
};

PlayerState playerState = STATE_STOPPED;

// Figür / playlist durumu
uint8_t currentFolder   = 0;  // 1..4
int     currentTrack    = 1;  // 1..playlistEnd
int     playlistStart   = 1;  // hep 1
int     playlistEnd     = 3;  // figüre göre 3

String activeFigureUid  = "";
String activeFigureName = "Figür Yok";

byte lastRfidUid[10];
byte lastRfidUidLen = 0;

// ===================================================
// RGB565 ICON / IMAGE ÇİZİM FONKSİYONLARI
// ===================================================
void draw565_from_uint8(int x, int y, int w, int h, const uint8_t* data) {
  int count = w * h;

  uint16_t* pix = (uint16_t*)heap_caps_malloc(count * 2, MALLOC_CAP_DMA);
  if (!pix) {
    Serial.println("heap alloc FAILED");
    return;
  }

  for (int i = 0; i < count; i++) {
    pix[i] = data[i * 2] | (data[i * 2 + 1] << 8);
  }

  tft.drawRGBBitmap(x, y, pix, w, h);
  heap_caps_free(pix);
}

bool isInside(int x, int y, const IconButton& btn) {
  return (x >= btn.x && x <= btn.x + btn.w &&
          y >= btn.y && y <= btn.y + btn.h);
}

void drawButtonImage(const IconButton& btn) {
  if (btn.pressed)
    draw565_from_uint8(btn.x, btn.y, btn.w, btn.h, btn.imgPressed);
  else
    draw565_from_uint8(btn.x, btn.y, btn.w, btn.h, btn.imgNormal);
}

// ===================================================
// ICON BUTONLARIN TANIMI
// ===================================================
void initIconButtons() {
  int x0   = 5;
  int step = BTN_W + GAP;

  // 0: Önceki hikaye
  iconButtons[0] = {
    x0 + step * 0, BUTTON_ROW_Y, BTN_W, BTN_H,
    BTN_PREV_STORY,
    icon_previous_story,
    icon_previous_story_pressed,
    false
  };

  // 1: Volume down (eski BTN_BACK_10 butonunu bu işe kullanıyoruz)
  iconButtons[1] = {
    x0 + step * 1, BUTTON_ROW_Y, BTN_W, BTN_H,
    BTN_BACK_10,
    icon_volumedown,
    icon_volumedown_pressed,
    false
  };

  // 2: Play/Pause butonu (ikonlar playerState’e göre updatePlayPauseIcon ile set edilecek)
  iconButtons[2] = {
    x0 + step * 2, BUTTON_ROW_Y, BTN_W, BTN_H,
    BTN_PLAY_PAUSE,
    icon_play,          // başlangıçta play
    icon_play_pressed,  // başlangıçta play_pressed
    false
  };

  // 3: Volume up (eski BTN_FWD_10 butonunu bu işe kullanıyoruz)
  iconButtons[3] = {
    x0 + step * 3, BUTTON_ROW_Y, BTN_W, BTN_H,
    BTN_FWD_10,
    icon_volumeup,
    icon_volumeup_pressed,
    false
  };

  // 4: Sonraki hikaye
  iconButtons[4] = {
    x0 + step * 4, BUTTON_ROW_Y, BTN_W, BTN_H,
    BTN_NEXT_STORY,
    icon_next_story,
    icon_next_story_pressed,
    false
  };
}

// Play/Pause ikon pointer’larını playerState’e göre güncelle
void updatePlayPauseIcon() {
  IconButton &btn = iconButtons[2]; // orta buton

  if (playerState == STATE_PLAYING) {
    // Şu an çalıyor -> normal hali PAUSE olsun
    btn.imgNormal  = icon_pause;
    btn.imgPressed = icon_pause_pressed;
  } else {
    // Duran / paused / stopped -> normal hali PLAY olsun
    btn.imgNormal  = icon_play;
    btn.imgPressed = icon_play_pressed;
  }

  drawButtonImage(btn);
}

// ===================================================
// RFID yardımcıları
// ===================================================
// --- RFID durum takibi (kart sahada mı / çıktı mı) ---
bool isFigurePresent = false;          // Şu an sahada kart var mı?
uint16_t noCardCount = 0;              // Arka arkaya "kart yok" sayacı
const uint16_t NO_CARD_LOST_COUNT = 10;  // 10 * 10ms = 100ms (loop delay 10ms)

String uidToString(const byte *uid, byte uidSize) {
  String s = "";
  for (byte i = 0; i < uidSize; i++) {
    if (uid[i] < 0x10) s += "0";
    s += String(uid[i], HEX);
    if (i != uidSize - 1) s += ":";
  }
  s.toUpperCase();
  return s;
}

void saveLastRfidUid(const byte *uid, byte uidSize) {
  lastRfidUidLen = uidSize;
  for (byte i = 0; i < uidSize; i++) lastRfidUid[i] = uid[i];
}

// ===================================================
// Figür -> Playlist eşlemesi
// ===================================================
struct FigurePlaylist {
  const char* uid;
  const char* name;
  uint8_t folder;      // DFPlayer klasörü (01, 02, 03, 04)
  uint8_t trackCount;  // genelde 3
};

// Buradaki UID'leri kendi kart UID'lerinle eşleştirirsin.
FigurePlaylist figurePlaylists[] = {
  { "56:F4:1C:06",          "Hacivat & Karagoz",    1, 3 }, // /01/001-003.mp3
  { "1D:4C:D3:E8:11:10:80", "Kirmizi Baslikli Kiz", 2, 3 }, // /02/001-003.mp3
  { "C7:DF:F3:05",          "Kopek",                3, 3 }, // /03/001-003.mp3
  { "1D:4B:D3:E8:11:10:80", "Pinokyo",              4, 3 }  // /04/001-003.mp3
};
const int figureCount = sizeof(figurePlaylists) / sizeof(figurePlaylists[0]);

bool findFigureByUid(const String &uid, FigurePlaylist &out) {
  for (int i = 0; i < figureCount; i++) {
    if (uid.equalsIgnoreCase(figurePlaylists[i].uid)) {
      out = figurePlaylists[i];
      return true;
    }
  }
  return false;
}

// ===================================================
// Figür görsel pointer’ı – klasöre göre
// ===================================================
const uint8_t* getFigureImage(uint8_t folder) {
  switch (folder) {
    case 1: return figure_hacivat_karagoz;
    case 2: return figure_kirmizi_baslikli_kiz;
    case 3: return figure_dog;
    case 4: return figure_pinokyo;
    default: return nullptr;
  }
}

// ===================================================
// Ses seviyesi map (0..10 -> 0..30)
// ===================================================
int mapVolumeToDf(int level) {
  if (level < 0) level = 0;
  if (level > 10) level = 10;
  return level * 3;   // 0..30
}

// ===================================================
// Figür görsel alanı – sade: BG üzerinde sadece görsel
// ===================================================
void drawFigureImageArea() {
  // Üst bölgeyi komple temizle (butonlardan önceki alan)
  int areaHeight = 160;  // 0..159 arası figür alanı
  tft.fillRect(0, 0, 320, areaHeight, BG_COLOR);

  // Henüz figür seçilmemişse: ortada isim yaz
  if (currentFolder == 0) {
    tft.setTextColor(ILI9341_BLACK, BG_COLOR);
    tft.setTextSize(2);
    String txt = activeFigureName;
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(txt, 0, 0, &x1, &y1, &w, &h);
    int textX = (320 - w) / 2;
    int textY = (areaHeight - h) / 2;
    tft.setCursor(textX, textY);
    tft.print(txt);
    return;
  }

  // Figür görseli
  const uint8_t* img = getFigureImage(currentFolder);
  if (img != nullptr) {
    int imgX = (320 - FIGURE_IMG_W) / 2;
    int imgY = 5;  // üstten biraz boşluk
    draw565_from_uint8(imgX, imgY, FIGURE_IMG_W, FIGURE_IMG_H, img);
  }
}

// ===================================================
// Figür bilgi alanı (alt yazı - parça bilgisi)
// ===================================================
void drawFigureInfo() {
  tft.fillRect(0, 145, 320, 20, BG_COLOR);
  tft.setTextColor(ILI9341_BLACK, BG_COLOR);
  tft.setTextSize(1);
  tft.setCursor(10, 148);
  tft.print("Parca: ");
  tft.print(currentTrack);
  tft.print(" (");
  tft.print(playlistStart);
  tft.print("-");
  tft.print(playlistEnd);
  tft.print(")");
}

// ===================================================
// Tüm UI çizimi
// ===================================================
void drawUI() {
  tft.fillScreen(BG_COLOR);
  drawFigureImageArea();
  drawFigureInfo();

  initIconButtons();
  // playerState başlangıçta STATE_STOPPED, o yüzden play ikon
  updatePlayPauseIcon();

  for (int i = 0; i < iconButtonCount; i++) {
    drawButtonImage(iconButtons[i]);
  }
}

// ===================================================
// DFPlayer yardımcıları
// ===================================================
void startPlaylistFromCurrentTrack() {
  Serial.println("=== startPlaylistFromCurrentTrack ===");
  Serial.print(" activeFigureName: "); Serial.println(activeFigureName);
  Serial.print(" currentFolder   : "); Serial.println(currentFolder);
  Serial.print(" currentTrack    : "); Serial.println(currentTrack);
  Serial.print(" playlistStart   : "); Serial.println(playlistStart);
  Serial.print(" playlistEnd     : "); Serial.println(playlistEnd);

  if (currentFolder == 0) {
    Serial.println("[DF] currentFolder = 0 -> hicbir figur secili degil, donuyorum.");
    return;
  }

  if (currentTrack < playlistStart) {
    Serial.println("[DF] currentTrack < playlistStart, currentTrack = playlistStart yapiliyor.");
    currentTrack = playlistStart;
  }
  if (currentTrack > playlistEnd) {
    Serial.println("[DF] currentTrack > playlistEnd, currentTrack = playlistStart yapiliyor.");
    currentTrack = playlistStart;
  }

  int v = mapVolumeToDf(volumeLevel);
  Serial.print("[DF] Volume yeniden set ediliyor: ");
  Serial.println(v);
  player.volume(v);

  Serial.print("[DF] Komut gonder: player.playFolder(");
  Serial.print(currentFolder);
  Serial.print(", ");
  Serial.print(currentTrack);
  Serial.println(");");

  player.playFolder(currentFolder, currentTrack);

  Serial.println("[DF] playFolder komutu gonderildi (seri hatta cevap yok, sadece komut).");

  playerState = STATE_PLAYING;
  updatePlayPauseIcon();
}

void handlePlayPause() {
  if (activeFigureUid == "") {
    Serial.println("[PLAY] Figur yok, oynatilmiyor.");
    return;
  }

  if (playerState == STATE_PLAYING) {
    player.pause();
    playerState = STATE_PAUSED;
  } else if (playerState == STATE_PAUSED) {
    player.start();
    playerState = STATE_PLAYING;
  } else {
    startPlaylistFromCurrentTrack();
    // startPlaylistFromCurrentTrack içinde state = PLAYING ve updatePlayPauseIcon zaten var
    return;
  }

  updatePlayPauseIcon();
}

void handleNextTrack() {
  if (currentFolder == 0) return;
  currentTrack++;
  if (currentTrack > playlistEnd) currentTrack = playlistStart;
  startPlaylistFromCurrentTrack();
  drawFigureInfo();
}

void handlePrevTrack() {
  if (currentFolder == 0) return;
  currentTrack--;
  if (currentTrack < playlistStart) currentTrack = playlistEnd;
  startPlaylistFromCurrentTrack();
  drawFigureInfo();
}

// ===================================================
// Dokunmatik
// ===================================================
void handleTouch() {
  // Hiç dokunma yoksa: pressed olan button’ları bırak
  if (!touch.touched()) {
    for (int i = 0; i < iconButtonCount; i++) {
      if (iconButtons[i].pressed) {
        iconButtons[i].pressed = false;
        drawButtonImage(iconButtons[i]);
      }
    }
    return;
  }

  TS_Point p = touch.getPoint();
  int x = map(p.x, X_MAX, X_MIN, 0, tft.width());
  int y = map(p.y, Y_MAX, Y_MIN, 0, tft.height());

  // Ekranı 180° çevirdiğimiz için touch'ı da çeviriyoruz
  x = tft.width()  - 1 - x;
  y = tft.height() - 1 - y;

  for (int i = 0; i < iconButtonCount; i++) {
    IconButton &btn = iconButtons[i];

    if (isInside(x, y, btn)) {
      if (!btn.pressed) {
        btn.pressed = true;
        drawButtonImage(btn);

        // BUTON AKSIYONLARI
        switch (btn.type) {
          case BTN_PREV_STORY:
            Serial.println("[BTN] Onceki hikaye (parca)");
            handlePrevTrack();
            break;

          case BTN_NEXT_STORY:
            Serial.println("[BTN] Sonraki hikaye (parca)");
            handleNextTrack();
            break;

          case BTN_PLAY_PAUSE:
            Serial.println("[BTN] Play/Pause");
            handlePlayPause();
            break;

          case BTN_BACK_10:   // Volume down
            Serial.println("[BTN] Volume DOWN");
            if (volumeLevel > 0) {
              volumeLevel--;
              player.volume(mapVolumeToDf(volumeLevel));
              // Ses barı artık çizilmiyor
            }
            break;

          case BTN_FWD_10:    // Volume up
            Serial.println("[BTN] Volume UP");
            if (volumeLevel < 10) {
              volumeLevel++;
              player.volume(mapVolumeToDf(volumeLevel));
              // Ses barı artık çizilmiyor
            }
            break;
        }
      }
    } else if (btn.pressed) {
      // Parmağı butondan çekti / dışına çıktı
      btn.pressed = false;
      drawButtonImage(btn);
    }
  }

  delay(120); // küçük debounce
}

// ===================================================
// RFID Akışı – kart giriş/çıkış edge mantığı
// ===================================================
void handleRfid() {
  // 1) Okuyucu sahada bir kart görüyor mu?
  if (mfrc.PICC_IsNewCardPresent()) {
    // Kart var: "kart yok" sayacını sıfırla
    noCardCount = 0;

    // Daha önce kart yok kabul ediliyorsa -> BU BİR GİRİŞ OLAYIDIR
    if (!isFigurePresent) {
      // İlk defa sahaya kart girdi
      if (!mfrc.PICC_ReadCardSerial()) {
        // UID okunamadı, bu turu geç
        return;
      }

      byte *uid = mfrc.uid.uidByte;
      byte uidSize = mfrc.uid.size;
      String uidStr = uidToString(uid, uidSize);

      Serial.print("[RFID] GİRİŞ, UID = ");
      Serial.println(uidStr);

      // Artık sahada kart var
      isFigurePresent = true;

      // Aynı figür geri geldiyse -> Play/Pause
      if (uidStr.equalsIgnoreCase(activeFigureUid)) {
        Serial.println("[RFID] Aynı figür geri geldi -> Play/Pause");
        handlePlayPause();
      }
      // Yeni figür ise -> playlist/ekran ayarla ve 1. parçadan başlat
      else {
        FigurePlaylist fp;
        if (findFigureByUid(uidStr, fp)) {
          activeFigureUid   = uidStr;
          activeFigureName  = fp.name;
          currentFolder     = fp.folder;
          playlistStart     = 1;
          playlistEnd       = fp.trackCount;
          currentTrack      = playlistStart;

          Serial.println("=== [RFID] Yeni figür seçildi ===");
          Serial.print(" UID          : "); Serial.println(activeFigureUid);
          Serial.print(" Name         : "); Serial.println(activeFigureName);
          Serial.print(" Folder       : "); Serial.println(currentFolder);
          Serial.print(" Track count  : "); Serial.println(playlistEnd);
          Serial.println("==================================");

          drawFigureImageArea();
          drawFigureInfo();
          startPlaylistFromCurrentTrack();
        } else {
          Serial.println("[RFID] Bu UID için playlist tanımı yok.");
        }
      }
    }

    // isFigurePresent zaten true ise, aynı figür sahadayken
    // hiçbir şey yapmıyoruz. Sadece noCardCount zaten 0 kalıyor.
    return;
  }

  // 2) Bu noktaya geldiysek: ŞU TURDA KART YOK DEMEKTİR
  if (isFigurePresent) {
    noCardCount++;
    // Arka arkaya belirli sayıda "kart yok" gördüysek -> ÇIKIŞ olayı
    if (noCardCount > NO_CARD_LOST_COUNT) {
      Serial.println("[RFID] Figür alandan ÇIKTI -> PAUSE");

      isFigurePresent = false;
      noCardCount = 0;

      // Hikaye oynuyorsa duraklat
      if (playerState == STATE_PLAYING) {
        player.pause();
        playerState = STATE_PAUSED;
        updatePlayPauseIcon();
      }

      // Figür bilgisini ekrandan tamamen kaldırmak istersen:
      // activeFigureName = "Figür Yok";
      // currentFolder = 0;
      // drawFigureImageArea();
      // drawFigureInfo();
    }
  }
}

// ===================================================
// DFPlayer eventleri
// ===================================================
void handleDfPlayerEvents() {
  if (!player.available()) return;

  uint8_t type = player.readType();
  int value = player.read();

  if (type == DFPlayerPlayFinished) {
    Serial.print("[DF EVENT] Track finished, value=");
    Serial.println(value);

    currentTrack++;
    if (currentTrack > playlistEnd) currentTrack = playlistStart;
    startPlaylistFromCurrentTrack();
    drawFigureInfo();
  }
  else if (type == DFPlayerError) {
    Serial.print("[DF ERROR] code=");
    Serial.println(value);
    // 1: Busy, 2: Sleeping, 3: Serial Wrong, 4: Check Sum Not Match, vs…
  }
  else {
    Serial.print("[DF EVENT] type=");
    Serial.print(type);
    Serial.print(" value=");
    Serial.println(value);
  }
}

// ===================================================
// SETUP & LOOP
// ===================================================
void setup() {
  Serial.begin(115200);
  delay(100);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);

  tft.begin();
  touch.begin();
  tft.setRotation(3);  // ekran tepetaklak düzeltildi

  SPIFFS.begin(true);

  mfrc.PCD_Init();
  delay(50);
  Serial.println("RFID hazir, kart okutabilirsiniz.");

  // DFPlayer
  mySerial.begin(9600, SERIAL_8N1, 16, 17); // RX2=16, TX2=17
  Serial.println("DFPlayer baslatiliyor...");

  if (!player.begin(mySerial)) {
    Serial.println("❌ DFPlayer bulunamadi! (player.begin false dondu)");
  } else {
    Serial.println("✅ DFPlayer basariyla baslatildi!");

    int v = mapVolumeToDf(volumeLevel);
    Serial.print("[DF] Ilk volume seviyesi: ");
    Serial.print(volumeLevel);
    Serial.print(" -> ");
    Serial.println(v);
    player.volume(v);
  }

  drawUI();
  Serial.println("Sistem hazir.");
}

void loop() {
  handleTouch();
  handleRfid();
  handleDfPlayerEvents();
  delay(10);
}
