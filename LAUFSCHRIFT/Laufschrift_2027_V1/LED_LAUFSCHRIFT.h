// =====================================================================================
//  LED_LAUFSCHRIFT.h  -  LED-Matrix-Ansteuerung und Laufschrift-Logik
// =====================================================================================
//  - Umrechnung x/y -> LED-Nummer (Mapping, im Pixel-Test am 26.12.2026 ermittelt)
//  - Klasse LedMatrix: verbindet die Adafruit-GFX-Zeichenfunktionen (Schrift) mit FastLED
//  - Laufschrift: Text pixelweise verschieben, ohne delay() (nicht blockierend,
//    damit spaeter WLAN/Webserver nebenher laufen koennen)
//  - Feuerwerk-Effekt: jedes '*' im Text wird als explodierende Silvester-Rakete
//    animiert (Rakete steigt auf -> Explosion -> Funken fliegen, sinken, verglühen)
//  - (2027_V1) Countdown-Anzeige mittig auf der mittleren Matrix
//  - (2027_V1) Grosses Feuerwerk ueber alle Matrizen (Mitternacht)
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
// Startkontrolle: zeigt "M1", "M2", "M3" mittig auf der jeweiligen Matrix.
// Matrix 1 ist die mit dem Dateneingang (bei DATA_IN_LEFT false: ganz rechts).
// -------------------------------------------------------------------------------------
void showMatrixNumbers(uint16_t durationMs) {
  if (durationMs == 0) return;
  matrix.fillScreen(0);
  matrix.setTextColor(LedMatrix::rgb(255, 0, 0));
  for (uint8_t m = 0; m < NUM_MATRICES; m++) {
    int16_t x0 = DATA_IN_LEFT ? m * MATRIX_WIDTH : TOTAL_WIDTH - (m + 1) * MATRIX_WIDTH;
    matrix.setCursor(x0 + (MATRIX_WIDTH - 12) / 2, 0);    // "Mx" ist 2 Zeichen = 12 Pixel breit
    matrix.print('M');
    matrix.print(m + 1);
  }
  FastLED.show();
  Serial.printf("Startkontrolle: M1 ... M%u fuer %u ms\n", NUM_MATRICES, durationMs);
  delay(durationMs);
  matrix.fillScreen(0);
  FastLED.show();
}

// -------------------------------------------------------------------------------------
// Feuerwerk-Effekt
// -------------------------------------------------------------------------------------
// Pixel addieren (Funken ueberlagern sich), Koordinaten ausserhalb werden ignoriert
void addPixel(int16_t x, int16_t y, const CRGB &c) {
  if (x < 0 || y < 0 || x >= TOTAL_WIDTH || y >= MATRIX_HEIGHT) return;
  leds[XY(x, y)] += c;
}

// Eine Rakete an Position (cx, cy). Ablauf je Periode:
//   0 - 20 %  Rakete steigt von unten zur Mitte auf (orange Leuchtspur)
//  20 - 85 %  Explosion: weisser Blitz, Funken fliegen in 8 Richtungen nach aussen,
//             werden farbig, sinken durch die "Schwerkraft" ab und funkeln/verglühen
//  85 -100 %  dunkel (Pause bis zur naechsten Rakete)
void drawFirework(int16_t cx, int16_t cy, uint32_t now, uint16_t periodMs, uint16_t offsetMs, uint8_t baseHue) {
  uint32_t t      = now + offsetMs;
  uint32_t cycle  = t / periodMs;                       // zaehlt die Raketen -> jede neue Farbe
  float    p      = (t % periodMs) / (float)periodMs;   // Fortschritt 0..1
  uint8_t  hue    = baseHue + cycle * 70;

  if (p < 0.20f) {                                      // Aufstieg
    float   k = p / 0.20f;
    int16_t y = (MATRIX_HEIGHT - 1) - (int16_t)roundf(k * ((MATRIX_HEIGHT - 1) - cy));
    addPixel(cx, y, CRGB(255, 120, 0));                 // Raketenkopf
    addPixel(cx, y + 1, CRGB(80, 20, 0));               // Leuchtspur
    return;
  }
  if (p > 0.85f) return;                                // Pause

  float   q      = (p - 0.20f) / 0.65f;                 // Explosion 0..1
  float   r      = 0.8f + q * 2.4f;                     // Radius waechst bis ca. 3 Pixel
  float   g      = q * q * 1.5f;                        // Schwerkraft: Funken sinken ab
  uint8_t v      = (uint8_t)(255 * (1.0f - q));         // verglühen
  uint8_t sat    = q < 0.25f ? 60 : 255;                // anfangs fast weiss, dann farbig

  if (q < 0.15f) addPixel(cx, cy, CRGB::White);         // Explosionsblitz

  static const int8_t dirs[8][2] = { {1,0}, {-1,0}, {0,1}, {0,-1}, {1,1}, {1,-1}, {-1,1}, {-1,-1} };
  for (uint8_t d = 0; d < 8; d++) {
    float rr = (d < 4) ? r : r * 0.75f;                 // Diagonalen etwas kuerzer -> runder Kreis
    if (q > 0.5f && random8() < 90) continue;           // spaeter funkeln (einzelne Funken aus)
    int16_t x = cx + (int16_t)roundf(dirs[d][0] * rr);
    int16_t y = cy + (int16_t)roundf(dirs[d][1] * rr + g);
    addPixel(x, y, CHSV(hue + d * 10, sat, v));
    // kurzer Schweif hinter dem Funken
    int16_t xt = cx + (int16_t)roundf(dirs[d][0] * (rr - 1));
    int16_t yt = cy + (int16_t)roundf(dirs[d][1] * (rr - 1) + g);
    addPixel(xt, yt, CHSV(hue + d * 10, sat, v / 4));
  }
}

// -------------------------------------------------------------------------------------
// Laufschrift
// -------------------------------------------------------------------------------------
#define MAX_COLORS 8              // hoechstens so viele Farben im Farbwechsel
#define MAX_STARS  16             // hoechstens so viele animierte Sterne im Text
#define CHAR_WIDTH 6              // Standard-Schrift: 5 Pixel + 1 Pixel Abstand

struct Laufschrift {
  String   text;
  uint16_t colors[MAX_COLORS];   // Farben, die nacheinander je Durchlauf verwendet werden
  uint8_t  numColors  = 1;
  uint8_t  colorIndex = 0;       // aktuelle Farbe
  uint16_t stepMs     = 40;      // ms pro Pixel-Schritt
  uint16_t gapMs      = 0;       // Pause, nachdem der Text komplett herausgelaufen ist
  bool     rightToLeft = true;   // true: Text kommt rechts herein und laeuft nach links

  bool     fireworks  = false;   // true: '*' werden als Feuerwerk animiert
  uint16_t fwPeriodMs = 1500;    // Dauer einer Rakete (Aufstieg + Explosion + Pause)
  String   drawText;             // Text, wie er gezeichnet wird ('*' ggf. durch Leerzeichen ersetzt)
  int16_t  starX[MAX_STARS];     // Mitte jedes Sterns relativ zum Textanfang (Pixel)
  uint8_t  numStars   = 0;

  int16_t  textWidth  = 0;
  int16_t  posX       = 0;
  uint32_t lastStep   = 0;
  uint32_t lastFrame  = 0;
  static const uint16_t FRAME_MS = 20;   // Bildrate fuer die Animation (50 Bilder/s)
  uint32_t pauseUntil = 0;
  uint32_t rounds     = 0;

  // cols: Liste der Farben (RGB565), n: Anzahl - die Farbe wechselt nach jedem Durchlauf
  // fw: Feuerwerk-Effekt fuer die '*' an/aus, fwPeriod: Dauer einer Rakete in ms
  void begin(const String &t, const uint16_t *cols, uint8_t n, uint16_t step, uint16_t gap, bool r2l,
             bool fw = false, uint16_t fwPeriod = 1500) {
    text = t; stepMs = step; gapMs = gap; rightToLeft = r2l;
    fireworks = fw; fwPeriodMs = fwPeriod;
    drawText = text; numStars = 0;
    if (fireworks) {
      for (uint16_t i = 0; i < text.length() && numStars < MAX_STARS; i++) {
        if (text[i] == '*') {
          starX[numStars++] = i * CHAR_WIDTH + 2;       // Mitte des 5 Pixel breiten Zeichens
          drawText.setCharAt(i, ' ');                   // Stern nicht als Zeichen drucken
        }
      }
    }
    numColors = constrain(n, 1, MAX_COLORS);
    for (uint8_t i = 0; i < numColors; i++) colors[i] = cols[i];
    colorIndex = 0;
    int16_t x1, y1; uint16_t w, h;
    matrix.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
    textWidth = w;
    restart();
  }

  void restart() {
    posX = rightToLeft ? TOTAL_WIDTH : -textWidth;   // Start knapp ausserhalb des sichtbaren Bereichs
  }

  // regelmaessig aus loop() aufrufen; zeichnet alle FRAME_MS neu (Animation),
  // verschiebt den Text alle stepMs um 1 Pixel
  void update() {
    uint32_t now = millis();
    if (now < pauseUntil || now - lastFrame < FRAME_MS) return;
    lastFrame = now;
    bool stepDue = (now - lastStep >= stepMs);         // Text nur im Scroll-Tempo verschieben
    if (stepDue) lastStep = now;

    matrix.fillScreen(0);
    matrix.setTextColor(colors[colorIndex]);
    matrix.setCursor(posX, 0);         // 5x7-Schrift, Zeile 0..6 (Unterlaengen in Zeile 7)
    matrix.print(drawText);
    for (uint8_t s = 0; s < numStars; s++) {          // Raketen zeitversetzt zuenden
      drawFirework(posX + starX[s], 3, now, fwPeriodMs,
                   (uint32_t)s * fwPeriodMs / 3 + (s % 3) * 97, s * 40);
    }
    FastLED.show();

    if (!stepDue) return;                             // nur Animation neu gezeichnet
    posX += rightToLeft ? -1 : 1;
    bool finished = rightToLeft ? (posX < -textWidth) : (posX > TOTAL_WIDTH);
    if (finished) {
      rounds++;
      colorIndex = (colorIndex + 1) % numColors;        // naechster Durchlauf in der naechsten Farbe
      Serial.printf("Durchlauf %lu beendet, naechste Farbe: %u von %u\n",
                    (unsigned long)rounds, colorIndex + 1, numColors);
      restart();
      pauseUntil = now + gapMs;
    }
  }
};

// -------------------------------------------------------------------------------------
// (2027_V1) Text mittig auf der MITTLEREN Matrix anzeigen (z. B. Countdown "09:50", "42")
// Bei 3 Matrizen ist das immer x = 32..63, egal auf welcher Seite der Dateneingang liegt.
// -------------------------------------------------------------------------------------
void showOnMiddleMatrix(const String &txt, uint16_t color) {
  int16_t x0 = (NUM_MATRICES / 2) * MATRIX_WIDTH;          // Anfang der mittleren Matrix
  int16_t w  = txt.length() * CHAR_WIDTH - 1;              // Textbreite ohne letzten Abstand
  matrix.fillScreen(0);
  matrix.setTextColor(color);
  matrix.setCursor(x0 + (MATRIX_WIDTH - w) / 2, 0);
  matrix.print(txt);
  FastLED.show();
}

// -------------------------------------------------------------------------------------
// (2027_V1) Grosses Feuerwerk ueber alle Matrizen
// Mehrere Raketen gleichzeitig, jede startet zeitversetzt an einer zufaellig wirkenden
// Stelle; nach jeder Explosion springt sie an eine neue Stelle und hat eine neue Farbe.
// -------------------------------------------------------------------------------------
#define BIG_FW_ROCKETS    10        // Anzahl gleichzeitiger Raketen (bei 3 Matrizen)
#define BIG_FW_PERIOD_MS  1600      // Dauer einer Rakete

void drawBigFirework(uint32_t now) {
  static uint32_t lastFrame = 0;
  if (now - lastFrame < 20) return;                         // 50 Bilder pro Sekunde
  lastFrame = now;

  FastLED.clear();
  uint8_t rockets = max(2, BIG_FW_ROCKETS * NUM_MATRICES / 3);
  for (uint8_t i = 0; i < rockets; i++) {
    uint16_t period = BIG_FW_PERIOD_MS + i * 37;            // leicht unterschiedliche Takte
    uint16_t offset = (uint32_t)i * period / rockets;       // zeitversetzt zuenden
    uint32_t cycle  = (now + offset) / period;
    uint32_t h      = (cycle + 1) * 2654435761UL ^ (i * 40503UL);   // Pseudo-Zufall je Rakete+Runde
    h ^= h >> 13;
    int16_t  x      = 3 + h % (TOTAL_WIDTH - 6);            // Position (nicht ganz am Rand)
    int16_t  y      = 2 + (h >> 8) % 3;                     // Explosionshoehe Zeile 2..4
    drawFirework(x, y, now, period, offset, i * 25);
  }
  FastLED.show();
}
