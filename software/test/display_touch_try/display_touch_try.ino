#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>

// ---------------- TFT Pinleri ----------------
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  4

// ---------------- Touch Pinleri ----------------
#define TOUCH_CS 21
#define TOUCH_IRQ 22

// ---------------- SPI Hatları ----------------
#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_SCK  18

// ---------------- Nesneler ----------------
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);

// ---------------- Kalibrasyon ----------------
#define X_MIN  434
#define X_MAX  3823
#define Y_MIN  424
#define Y_MAX  3584

// ---------------- Buton Tanımı ----------------
struct Button {
  int x, y, w, h;
  uint8_t type; // 0:vol+, 1:vol-, 2:next, 3:prev, 4:play, 5:stop
  uint16_t color;
  uint16_t activeColor;
  bool pressed;
};

const int BTN_W = 90;
const int BTN_H = 70;
const int MARGIN = 15;
const int GAP = 10;

// positions calculated for 320x240 (rotation 1)
Button buttons[] = {
  // Row1: vol+, next, play
  { MARGIN,                 30, BTN_W, BTN_H, 0, ILI9341_BLUE, ILI9341_CYAN, false }, // VOL+
  { MARGIN + (BTN_W+GAP),   30, BTN_W, BTN_H, 2, ILI9341_GREEN, ILI9341_YELLOW, false }, // NEXT
  { MARGIN + 2*(BTN_W+GAP), 30, BTN_W, BTN_H, 4, ILI9341_RED, ILI9341_ORANGE, false }, // PLAY
  // Row2: vol-, prev, stop
  { MARGIN,                 120, BTN_W, BTN_H, 1, ILI9341_BLUE, ILI9341_CYAN, false }, // VOL-
  { MARGIN + (BTN_W+GAP),   120, BTN_W, BTN_H, 3, ILI9341_GREEN, ILI9341_YELLOW, false }, // PREV
  { MARGIN + 2*(BTN_W+GAP), 120, BTN_W, BTN_H, 5, ILI9341_RED, ILI9341_ORANGE, false }, // STOP
};
const int buttonCount = sizeof(buttons) / sizeof(buttons[0]);

// volume state
int volumeLevel = 6; // 0..10

// ---------------- Helper: draw speaker icon (global style) ----------------
void drawSpeakerIcon(int cx, int cy, int size, bool plus)
{
  // speaker body
  int bw = size / 2;    // body width
  int bh = size;        // body height
  int bx = cx - size/2;
  int by = cy - bh/2;
  tft.fillRect(bx, by, bw, bh, ILI9341_WHITE);

  // speaker triangle (cone)
  int tx1 = bx + bw;
  int ty1 = by;
  int tx2 = bx + bw;
  int ty2 = by + bh;
  int tx3 = bx + bw + size/2;
  int ty3 = cy;
  tft.fillTriangle(tx1, ty1, tx2, ty2, tx3, ty3, ILI9341_WHITE);

  // sound waves (small arcs) - draw as lines/triangles to keep simple
  int waveX = tx3 + 6;
  int waveY = cy;
  int waveSize = size/2;
  // first arc
  tft.drawCircle(waveX, waveY, waveSize/2, ILI9341_WHITE);
  // second arc
  tft.drawCircle(waveX, waveY, waveSize, ILI9341_WHITE);

  // plus or minus sign box to the right-bottom of speaker
  int signW = size/2;
  int signH = size/2;
  int sx = bx + bw + size/2 + 6;
  int sy = cy - signH/2;
  // draw small filled rectangle as background for sign
  tft.fillRoundRect(sx, sy, signW, signH, 4, ILI9341_BLACK);
  tft.drawRoundRect(sx, sy, signW, signH, 4, ILI9341_WHITE);

  // draw + or - (as white lines)
  if (plus) {
    // plus sign
    tft.fillRect(sx + signW/2 - 2, sy + 6, 4, signH - 12, ILI9341_WHITE);
    tft.fillRect(sx + 6, sy + signH/2 - 2, signW - 12, 4, ILI9341_WHITE);
  } else {
    // minus sign
    tft.fillRect(sx + 6, sy + signH/2 - 2, signW - 12, 4, ILI9341_WHITE);
  }
}

// ---------------- Icon drawing ----------------
void drawIcon(Button &btn) {
  int cx = btn.x + btn.w/2;
  int cy = btn.y + btn.h/2;
  int s = 20; // base size for icons

  switch (btn.type) {
    case 0: // VOL+
      drawSpeakerIcon(cx - 6, cy, s+8, true);
      break;
    case 1: // VOL-
      drawSpeakerIcon(cx - 6, cy, s+8, false);
      break;
    case 2: // NEXT (>>|)
      // two triangles pointing right + small vertical bar
      tft.fillTriangle(cx - 6, cy - 12, cx + 6, cy, cx - 6, cy + 12, ILI9341_WHITE);
      tft.fillTriangle(cx + 6, cy - 12, cx + 18, cy, cx + 6, cy + 12, ILI9341_WHITE);
      tft.fillRect(cx + 20, cy - 12, 4, 24, ILI9341_WHITE);
      break;
    case 3: // PREV (|<<)
      tft.fillTriangle(cx + 6, cy - 12, cx - 6, cy, cx + 6, cy + 12, ILI9341_WHITE);
      tft.fillTriangle(cx - 6, cy - 12, cx - 18, cy, cx - 6, cy + 12, ILI9341_WHITE);
      tft.fillRect(cx - 24, cy - 12, 4, 24, ILI9341_WHITE);
      break;
    case 4: // PLAY (triangle right)
      tft.fillTriangle(cx - 10, cy - 14, cx + 16, cy, cx - 10, cy + 14, ILI9341_WHITE);
      break;
    case 5: // STOP (square)
      tft.fillRect(cx - 12, cy - 12, 24, 24, ILI9341_WHITE);
      break;
  }
}

// ---------------- Button draw & hit ----------------
void drawButton(Button &btn) {
  uint16_t col = btn.pressed ? btn.activeColor : btn.color;
  tft.fillRoundRect(btn.x, btn.y, btn.w, btn.h, 15, col);
  tft.drawRoundRect(btn.x, btn.y, btn.w, btn.h, 15, ILI9341_WHITE);
  drawIcon(btn);
}

bool isInside(int x, int y, Button &btn) {
  return (x > btn.x && x < (btn.x + btn.w) && y > btn.y && y < (btn.y + btn.h));
}

// ---------------- Volume bar ----------------
void drawVolumeBar() {
  int barX = 15;
  int barY = 5;
  int barW = 290;
  int barH = 12;
  tft.fillRoundRect(barX, barY, barW, barH, 6, ILI9341_DARKGREY);
  // filled portion
  int filled = map(volumeLevel, 0, 10, 0, barW);
  tft.fillRoundRect(barX, barY, filled, barH, 6, ILI9341_GREEN);
  // border
  tft.drawRoundRect(barX, barY, barW, barH, 6, ILI9341_WHITE);
  // label
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(barX + barW + 4, barY - 1);
  tft.print(volumeLevel * 10); // 0..100 scale
}

// ---------------- Draw entire UI ----------------
void drawUI() {
  tft.fillScreen(ILI9341_BLACK);
  drawVolumeBar();
  for (int i = 0; i < buttonCount; i++) drawButton(buttons[i]);
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);
  tft.begin();
  touch.begin();
  tft.setRotation(1);
  drawUI();
  Serial.println("Yeni duzen hazir: ses/ileri/oynat düzeni");
}

// ---------------- Loop ----------------
void loop() {
  if (touch.touched()) {
    TS_Point p = touch.getPoint();
    int x = map(p.x, X_MAX, X_MIN, 0, tft.width());
    int y = map(p.y, Y_MAX, Y_MIN, 0, tft.height());

    for (int i = 0; i < buttonCount; i++) {
      if (isInside(x, y, buttons[i])) {
        if (!buttons[i].pressed) {
          buttons[i].pressed = true;
          drawButton(buttons[i]);

          // Handle actions
          switch (buttons[i].type) {
            case 0: // VOL+
              if (volumeLevel < 10) volumeLevel++;
              drawVolumeBar();
              Serial.print("VOL UP -> "); Serial.println(volumeLevel);
              break;
            case 1: // VOL-
              if (volumeLevel > 0) volumeLevel--;
              drawVolumeBar();
              Serial.print("VOL DOWN -> "); Serial.println(volumeLevel);
              break;
            case 2: // NEXT
              Serial.println("NEXT track");
              break;
            case 3: // PREV
              Serial.println("PREV track");
              break;
            case 4: // PLAY
              Serial.println("PLAY");
              break;
            case 5: // STOP
              Serial.println("STOP");
              break;
          }

          delay(220); // debounce + visual hold
        }
      } else if (buttons[i].pressed) {
        buttons[i].pressed = false;
        drawButton(buttons[i]);
      }
    }
  }
}
