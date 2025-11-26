#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <MFRC522.h>
#include "SPIFFS.h"
#include "DFRobotDFPlayerMini.h"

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
  BTN_BACK_10    = 1,   // 10 sn geri (şimdilik işlev yok)
  BTN_PLAY_PAUSE = 2,   // Oynat / Duraklat
  BTN_FWD_10     = 3,   // 10 sn ileri (şimdilik işlev yok)
  BTN_NEXT_STORY = 4    // Sonraki hikaye
};

// ---------------- Buton yapısı ----------------
struct Button {
  int x, y, w, h;
  ButtonType type;
  uint16_t color;
  uint16_t activeColor;
  bool pressed;
};

const int BTN_W = 54;
const int BTN_H = 54;
const int GAP   = 10;

// Alt bar: 320x240, rotation(3)
const int BUTTON_ROW_Y = 170;

Button buttons[] = {
  { 5 + (0*(BTN_W+GAP)),  BUTTON_ROW_Y, BTN_W, BTN_H, BTN_PREV_STORY, ILI9341_BLUE,   ILI9341_CYAN,   false },
  { 5 + (1*(BTN_W+GAP)),  BUTTON_ROW_Y, BTN_W, BTN_H, BTN_BACK_10,    ILI9341_NAVY,   ILI9341_BLUE,   false },
  { 5 + (2*(BTN_W+GAP)),  BUTTON_ROW_Y, BTN_W, BTN_H, BTN_PLAY_PAUSE, ILI9341_RED,    ILI9341_ORANGE, false },
  { 5 + (3*(BTN_W+GAP)),  BUTTON_ROW_Y, BTN_W, BTN_H, BTN_FWD_10,     ILI9341_NAVY,   ILI9341_BLUE,   false },
  { 5 + (4*(BTN_W+GAP)),  BUTTON_ROW_Y, BTN_W, BTN_H, BTN_NEXT_STORY, ILI9341_GREEN,  ILI9341_YELLOW, false }
};
const int buttonCount = sizeof(buttons) / sizeof(buttons[0]);

// ---------------- Player durumu ----------------
int volumeLevel = 6;   // 0..10

enum PlayerState {
  STATE_STOPPED,
  STATE_PLAYING,
  STATE_PAUSED
};

PlayerState playerState = STATE_STOPPED;

// Burada artık "global parça numarası" yerine
// "klasör içi parça numarası (1..trackCount)" tutuyoruz.
uint8_t currentFolder   = 0;  // 1..4
int     currentTrack    = 1;  // 1..playlistEnd
int     playlistStart   = 1;  // hep 1
int     playlistEnd     = 3;  // figüre göre 3

String activeFigureUid  = "";
String activeFigureName = "Figür Yok";

byte lastRfidUid[10];
byte lastRfidUidLen = 0;

// ===================================================
// RFID yardımcıları
// ===================================================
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
  { "56:F4:1C:06",          "Hacivat",              1, 3 }, // /01/001-003.mp3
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
// Ses seviyesi map (0..10 -> 0..30)
// ===================================================
int mapVolumeToDf(int level) {
  if (level < 0) level = 0;
  if (level > 10) level = 10;
  return level * 3;   // 0..30
}

// ===================================================
// ICON ÇİZİMİ
// ===================================================
void drawSpeakerIcon(int cx, int cy, int size, bool plus)
{
  int bw = size / 2;
  int bh = size;
  int bx = cx - size/2;
  int by = cy - bh/2;
  tft.fillRect(bx, by, bw, bh, ILI9341_WHITE);

  int tx1 = bx + bw;
  int ty1 = by;
  int tx2 = bx + bw;
  int ty2 = by + bh;
  int tx3 = bx + bw + size/2;
  int ty3 = cy;
  tft.fillTriangle(tx1, ty1, tx2, ty2, tx3, ty3, ILI9341_WHITE);

  int waveX = tx3 + 6;
  int waveY = cy;
  int waveSize = size/2;
  tft.drawCircle(waveX, waveY, waveSize/2, ILI9341_WHITE);
  tft.drawCircle(waveX, waveY, waveSize, ILI9341_WHITE);

  int signW = size/2;
  int signH = size/2;
  int sx = bx + bw + size/2 + 6;
  int sy = cy - signH/2;
  tft.fillRoundRect(sx, sy, signW, signH, 4, ILI9341_BLACK);
  tft.drawRoundRect(sx, sy, signW, signH, 4, ILI9341_WHITE);

  if (plus) {
    tft.fillRect(sx + signW/2 - 2, sy + 6, 4, signH - 12, ILI9341_WHITE);
    tft.fillRect(sx + 6, sy + signH/2 - 2, signW - 12, 4, ILI9341_WHITE);
  } else {
    tft.fillRect(sx + 6, sy + signH/2 - 2, signW - 12, 4, ILI9341_WHITE);
  }
}

// Alt bar buton ikonları
void drawIcon(Button &btn) {
  int cx = btn.x + btn.w/2;
  int cy = btn.y + btn.h/2;

  switch (btn.type) {
    case BTN_PREV_STORY:
      tft.fillTriangle(cx + 2,  cy - 10, cx - 6, cy,     cx + 2,  cy + 10, ILI9341_WHITE);
      tft.fillTriangle(cx - 8,  cy - 10, cx - 16, cy,    cx - 8,  cy + 10, ILI9341_WHITE);
      break;

    case BTN_BACK_10:
      tft.fillTriangle(cx + 6,  cy - 8,  cx - 4, cy,     cx + 6,  cy + 8,  ILI9341_WHITE);
      tft.setTextColor(ILI9341_WHITE, ILI9341_NAVY);
      tft.setTextSize(1);
      tft.setCursor(cx - 3, cy - 3);
      tft.print("10");
      break;

    case BTN_PLAY_PAUSE:
      if (playerState == STATE_PLAYING) {
        tft.fillRect(cx - 10, cy - 12, 6, 24, ILI9341_WHITE);
        tft.fillRect(cx + 4,  cy - 12, 6, 24, ILI9341_WHITE);
      } else {
        tft.fillTriangle(cx - 8, cy - 12, cx + 12, cy, cx - 8, cy + 12, ILI9341_WHITE);
      }
      break;

    case BTN_FWD_10:
      tft.fillTriangle(cx - 6,  cy - 8,  cx + 4,  cy,   cx - 6,  cy + 8,  ILI9341_WHITE);
      tft.setTextColor(ILI9341_WHITE, ILI9341_NAVY);
      tft.setTextSize(1);
      tft.setCursor(cx - 11, cy - 3);
      tft.print("10");
      break;

    case BTN_NEXT_STORY:
      tft.fillTriangle(cx - 2,  cy - 10, cx + 6,  cy,   cx - 2,  cy + 10, ILI9341_WHITE);
      tft.fillTriangle(cx + 8,  cy - 10, cx + 16, cy,   cx + 8,  cy + 10, ILI9341_WHITE);
      break;
  }
}

// ===================================================
// 3D Buton çizim & hit
// ===================================================
void drawButton(Button &btn) {
  int radius = btn.w / 2;
  int shadowOffset = 3;

  if (!btn.pressed) {
    tft.fillRoundRect(btn.x + shadowOffset, btn.y + shadowOffset,
                      btn.w, btn.h, radius, ILI9341_DARKGREY);
    tft.fillRoundRect(btn.x, btn.y, btn.w, btn.h, radius, btn.color);
  } else {
    tft.fillRoundRect(btn.x, btn.y, btn.w, btn.h, radius, btn.activeColor);
  }

  tft.drawRoundRect(btn.x, btn.y, btn.w, btn.h, radius, ILI9341_WHITE);
  drawIcon(btn);
}

bool isInside(int x, int y, Button &btn) {
  return (x > btn.x && x < (btn.x + btn.w) && y > btn.y && y < (btn.y + btn.h));
}

// ===================================================
// Volume bar
// ===================================================
void drawVolumeBar() {
  int barX = 15;
  int barY = 10;
  int barW = 290;
  int barH = 10;

  tft.fillRoundRect(barX, barY, barW, barH, 5, ILI9341_DARKGREY);
  int filled = map(volumeLevel, 0, 10, 0, barW);
  tft.fillRoundRect(barX, barY, filled, barH, 5, ILI9341_GREEN);
  tft.drawRoundRect(barX, barY, barW, barH, 5, ILI9341_WHITE);

  tft.setTextSize(1);
  tft.setTextColor(ILI9341_BLACK, BG_COLOR);
  tft.setCursor(barX + barW + 4, barY - 1);
  tft.print(volumeLevel * 10);
}

// ===================================================
// Figür görsel alanı (şimdilik placeholder)
// ===================================================
void drawFigureImageArea() {
  int areaX = 60;
  int areaY = 30;
  int areaW = 200;
  int areaH = 120;
  int radius = 20;

  tft.fillRoundRect(areaX + 4, areaY + 4, areaW, areaH, radius, ILI9341_DARKGREY);

  uint16_t cardColor = ILI9341_BLACK;
  tft.fillRoundRect(areaX, areaY, areaW, areaH, radius, cardColor);
  tft.drawRoundRect(areaX, areaY, areaW, areaH, radius, ILI9341_WHITE);
  tft.drawRoundRect(areaX + 4, areaY + 4, areaW - 8, areaH - 8, radius - 4, ILI9341_DARKGREY);

  tft.setTextColor(ILI9341_WHITE, cardColor);
  tft.setTextSize(2);
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(activeFigureName, 0, 0, &x1, &y1, &w, &h);
  int textX = areaX + (areaW - w) / 2;
  int textY = areaY + (areaH - h) / 2;
  tft.setCursor(textX, textY);
  tft.print(activeFigureName);
}

// ===================================================
// Figür bilgi alanı (alt yazı)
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
  drawVolumeBar();
  drawFigureImageArea();
  drawFigureInfo();
  for (int i = 0; i < buttonCount; i++) {
    drawButton(buttons[i]);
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
  drawButton(buttons[2]); // Play/Pause ikonunu guncelle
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
  }
  drawButton(buttons[2]);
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
  if (!touch.touched()) return;

  TS_Point p = touch.getPoint();
  int x = map(p.x, X_MAX, X_MIN, 0, tft.width());
  int y = map(p.y, Y_MAX, Y_MIN, 0, tft.height());

  // Ekranı 180° çevirdiğimiz için touch'ı da çeviriyoruz
  x = tft.width()  - 1 - x;
  y = tft.height() - 1 - y;

  for (int i = 0; i < buttonCount; i++) {
    if (isInside(x, y, buttons[i])) {
      if (!buttons[i].pressed) {
        buttons[i].pressed = true;
        drawButton(buttons[i]);

        switch (buttons[i].type) {
          case BTN_PREV_STORY:
            Serial.println("[BTN] Onceki hikaye (parca)");
            handlePrevTrack();
            break;

          case BTN_BACK_10:
            Serial.println("[BTN] 10 sn geri (simdilik islev yok)");
            break;

          case BTN_PLAY_PAUSE:
            handlePlayPause();
            break;

          case BTN_FWD_10:
            Serial.println("[BTN] 10 sn ileri (simdilik islev yok)");
            break;

          case BTN_NEXT_STORY:
            Serial.println("[BTN] Sonraki hikaye (parca)");
            handleNextTrack();
            break;
        }

        delay(220);
      }
    } else if (buttons[i].pressed) {
      buttons[i].pressed = false;
      drawButton(buttons[i]);
    }
  }
}

// ===================================================
// RFID Akışı
// ===================================================
void handleRfid() {
  if (!mfrc.PICC_IsNewCardPresent()) return;
  if (!mfrc.PICC_ReadCardSerial())   return;

  byte *uid = mfrc.uid.uidByte;
  byte uidSize = mfrc.uid.size;
  String uidStr = uidToString(uid, uidSize);

  Serial.print("[RFID] UID: ");
  Serial.println(uidStr);

  if (uidStr.equalsIgnoreCase(activeFigureUid)) {
    Serial.println("[RFID] Ayni figur tekrar okutuldu -> Play/Pause toggle");
    handlePlayPause();
  } else {
    FigurePlaylist fp;
    if (findFigureByUid(uidStr, fp)) {
      activeFigureUid   = uidStr;
      activeFigureName  = fp.name;
      currentFolder     = fp.folder;
      playlistStart     = 1;
      playlistEnd       = fp.trackCount;
      currentTrack      = playlistStart;

      Serial.println("=== [RFID] Yeni figur secildi ===");
      Serial.print(" UID          : "); Serial.println(activeFigureUid);
      Serial.print(" Name         : "); Serial.println(activeFigureName);
      Serial.print(" Folder       : "); Serial.println(currentFolder);
      Serial.print(" Track count  : "); Serial.println(playlistEnd);
      Serial.println("==================================");

      drawFigureImageArea();
      drawFigureInfo();
      startPlaylistFromCurrentTrack();
    } else {
      Serial.println("[RFID] Bu UID icin playlist tanimi yok.");
    }
  }

  saveLastRfidUid(uid, uidSize);
  mfrc.PICC_HaltA();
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
    // DFRobot kutuphanesinin orneklerindeki gibi yorumlayabilirsin:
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

    // DEBUG TEST: KAPALI KALSIN, istersen açarsın
    // Serial.println("[DF][TEST] Root'tan 1. parcayi calmayi deniyorum: player.play(1)");
    // player.play(1);
    // delay(3000);
    // player.stop();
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
