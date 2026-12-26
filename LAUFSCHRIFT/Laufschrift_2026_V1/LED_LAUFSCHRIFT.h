// =====================================================================================
//  LED_LAUFSCHRIFT.h  -  LED-Matrix-Ansteuerung und Laufschrift-Logik
// =====================================================================================
//  - Umrechnung x/y -> LED-Nummer (Mapping, im Pixel-Test am 26.12.2026 ermittelt)
//  - Klasse LedMatrix: verbindet die Adafruit-GFX-Zeichenfunktionen (Schrift) mit FastLED
//  - Laufschrift: Text pixelweise verschieben, ohne delay() (nicht blockierend,
//    damit spaeter WLAN/Webserver nebenher laufen koennen)
//
//  Erwartet, dass vorher in der .ino definiert sind:
//    DATA_PIN, LED_TYPE, COLOR_ORDER, NUM_MATRICES, MATRIX_WIDTH, MATRIX_HEIGHT,
//    DATA_IN_LEFT, FIRST_PIXEL_TOP, SERPENTINE
// =====================================================================================
#pragma once

#include <FastLED.h>
#include <Adafruit_GFX.h>

#define TOTAL_WIDTH     (MATRIX_WIDTH * NUM_MATRICES)
#define NUM_LEDS        (TOTAL_WIDTH * MATRIX_HEIGHT)

CRGB leds[NUM_LEDS];

// -------------------------------------------------------------------------------------
// Koordinate (x = 0 links, y = 0 oben, von vorne gesehen) -> LED-Nummer
// -------------------------------------------------------------------------------------
uint16_t XY(uint16_t x, uint16_t y) {
  if (x >= TOTAL_WIDTH || y >= MATRIX_HEIGHT) return NUM_LEDS;   // ausserhalb -> ungueltig
  if (!DATA_IN_LEFT)    x = TOTAL_WIDTH - 1 - x;
  if (!FIRST_PIXEL_TOP) y = MATRIX_HEIGHT - 1 - y;
  uint16_t row = (SERPENTINE && (x & 1)) ? (MATRIX_HEIGHT - 1 - y) : y;
  return x * MATRIX_HEIGHT + row;
}

// -------------------------------------------------------------------------------------
// LedMatrix: Adafruit GFX zeichnet (Text, Linien ...), FastLED gibt aus
// -------------------------------------------------------------------------------------
class LedMatrix : public Adafruit_GFX {
public:
  LedMatrix() : Adafruit_GFX(TOTAL_WIDTH, MATRIX_HEIGHT) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= TOTAL_WIDTH || y >= MATRIX_HEIGHT) return;   // ausserhalb sichtbar
    leds[XY(x, y)] = color565ToCRGB(color);
  }

  // RGB (0..255) -> 16-Bit-Farbe von Adafruit GFX (RGB565)
  static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

private:
  // RGB565 -> CRGB, so aufgeweitet, dass Vollfarbe wieder 255 ergibt
  static CRGB color565ToCRGB(uint16_t c) {
    uint8_t r5 = (c >> 11) & 0x1F, g6 = (c >> 5) & 0x3F, b5 = c & 0x1F;
    return CRGB((r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2));
  }
};

LedMatrix matrix;

// -------------------------------------------------------------------------------------
// Laufschrift
// -------------------------------------------------------------------------------------
struct Laufschrift {
  String   text;
  uint16_t color      = 0;
  uint16_t stepMs     = 40;      // ms pro Pixel-Schritt
  uint16_t gapMs      = 0;       // Pause, nachdem der Text komplett herausgelaufen ist
  bool     rightToLeft = true;   // true: Text kommt rechts herein und laeuft nach links

  int16_t  textWidth  = 0;
  int16_t  posX       = 0;
  uint32_t lastStep   = 0;
  uint32_t pauseUntil = 0;
  uint32_t rounds     = 0;

  void begin(const String &t, uint16_t c, uint16_t step, uint16_t gap, bool r2l) {
    text = t; color = c; stepMs = step; gapMs = gap; rightToLeft = r2l;
    int16_t x1, y1; uint16_t w, h;
    matrix.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
    textWidth = w;
    restart();
  }

  void restart() {
    posX = rightToLeft ? TOTAL_WIDTH : -textWidth;   // Start knapp ausserhalb des sichtbaren Bereichs
  }

  // regelmaessig aus loop() aufrufen; zeichnet nur, wenn ein Schritt faellig ist
  void update() {
    uint32_t now = millis();
    if (now < pauseUntil || now - lastStep < stepMs) return;
    lastStep = now;

    matrix.fillScreen(0);
    matrix.setTextColor(color);
    matrix.setCursor(posX, 0);         // 5x7-Schrift, Zeile 0..6 (Unterlaengen in Zeile 7)
    matrix.print(text);
    FastLED.show();

    posX += rightToLeft ? -1 : 1;
    bool finished = rightToLeft ? (posX < -textWidth) : (posX > TOTAL_WIDTH);
    if (finished) {
      rounds++;
      Serial.printf("Durchlauf %lu beendet\n", (unsigned long)rounds);
      restart();
      pauseUntil = now + gapMs;
    }
  }
};
