// =====================================================================================
//  Laufschrift_Test_2026_V1  -  Pixel-Test fuer 1 bis 3 WS2812B-Matrizen (je 8x32)
// =====================================================================================
//  Zweck (Phase 2 + 3 aus der README):
//    Test 1  Farbtest      : alle LEDs nacheinander Rot, Gruen, Blau
//                            -> prueft Funktion aller LEDs und die Farbreihenfolge (GRB)
//    Test 2  LED 0 + Index : LED 0 leuchtet 3 s weiss, danach laeuft ein einzelnes Pixel
//                            in Verdrahtungsreihenfolge ueber alle LEDs
//                            (Matrix 1 = rot, Matrix 2 = gruen, Matrix 3 = blau)
//                            -> zeigt, wo LED 0 sitzt und wie die Zickzack-Verdrahtung laeuft
//    Test 3  Mapping (XY)  : Ecken-Markierung, senkrechter Balken links->rechts,
//                            waagrechter Balken oben->unten
//                            -> prueft, ob die Umrechnung x/y -> LED-Nummer stimmt
//                               (Voraussetzung fuer die Laufschrift)
//  Die Tests laufen in Endlosschleife. Erklaerungen im Seriellen Monitor (115200 Baud).
//
//  Hardware:
//    ESP32-WROOM-32 DevKit (Board in der Arduino IDE: "ESP32 Dev Module")
//    GPIO 26 --[330 Ohm]--> DIN Matrix 1 ; DOUT Matrix 1 -> DIN Matrix 2 -> ...
//    Netzteil 5V/3A, gemeinsame Masse (GND) von Netzteil, Matrizen und ESP32
//
//  Bibliothek: "FastLED" (Daniel Garcia) - aktuelle Version ueber den Bibliotheksverwalter
// =====================================================================================

#include <Arduino.h>
#include <FastLED.h>

// ------------------------------ Einstellungen ----------------------------------------
#define DATA_PIN            26          // GPIO 26 = Datenleitung zu DIN Matrix 1
#define LED_TYPE            WS2812B
#define COLOR_ORDER         GRB         // falls Test 1 falsche Farben zeigt: RGB probieren

#define NUM_MATRICES        1           // Phase 1/2: 1   |   Phase 3: 3
#define MATRIX_WIDTH        32          // Pixel pro Matrix in der Breite
#define MATRIX_HEIGHT       8           // Pixel pro Matrix in der Hoehe

#define BRIGHTNESS          30          // 0..255 (F7)
#define MAX_POWER_VOLTS     5
#define MAX_POWER_MILLIAMPS 2500        // Netzteil 3 A, Rest als Reserve fuer den ESP32

// Mapping-Annahmen (werden mit Test 2/3 ueberprueft und ggf. hier angepasst):
#define DATA_IN_LEFT        false       // true: Dateneingang (LED 0) liegt LINKS  (von vorne gesehen)
                                        // Test 26.12.2026: LED 0 liegt RECHTS -> false
#define FIRST_PIXEL_TOP     false       // true: LED 0 liegt OBEN, false: UNTEN
                                        // Test 26.12.2026: LED 0 liegt UNTEN -> false
#define SERPENTINE          true        // true: Spalten im Zickzack (oben->unten, unten->oben, ...)

// Geschwindigkeit der Tests
#define COLOR_HOLD_MS       1500        // Test 1: Dauer je Farbe
#define INDEX_STEP_MS       15          // Test 2: ms pro LED
#define BAR_STEP_MS         60          // Test 3: ms pro Balken-Schritt
// -------------------------------------------------------------------------------------

#define TOTAL_WIDTH  (MATRIX_WIDTH * NUM_MATRICES)
#define NUM_LEDS     (TOTAL_WIDTH * MATRIX_HEIGHT)
#define LEDS_PER_MATRIX (MATRIX_WIDTH * MATRIX_HEIGHT)

CRGB leds[NUM_LEDS];

// Farbe je Matrix fuer Test 2 (Matrix 1 rot, 2 gruen, 3 blau)
const CRGB matrixColor[3] = { CRGB::Red, CRGB::Green, CRGB::Blue };

// -------------------------------------------------------------------------------------
// Umrechnung Koordinate (x = 0 links, y = 0 oben, von vorne gesehen) -> LED-Nummer
// Annahme: Matrizen sind spaltenweise verdrahtet, und die Kette laeuft ueber alle
// Matrizen hinweg in derselben Richtung weiter (alle gleich herum montiert).
// -------------------------------------------------------------------------------------
uint16_t XY(uint16_t x, uint16_t y) {
  if (x >= TOTAL_WIDTH || y >= MATRIX_HEIGHT) return NUM_LEDS;   // ausserhalb -> ungueltig
  if (!DATA_IN_LEFT)    x = TOTAL_WIDTH - 1 - x;
  if (!FIRST_PIXEL_TOP) y = MATRIX_HEIGHT - 1 - y;
  uint16_t row = (SERPENTINE && (x & 1)) ? (MATRIX_HEIGHT - 1 - y) : y;
  return x * MATRIX_HEIGHT + row;
}

void setXY(uint16_t x, uint16_t y, const CRGB &c) {
  uint16_t i = XY(x, y);
  if (i < NUM_LEDS) leds[i] = c;
}

// -------------------------------------------------------------------------------------
// Test 1: Farbtest
// -------------------------------------------------------------------------------------
void testColors() {
  Serial.println();
  Serial.println(F("=== Test 1: Farbtest ==="));
  Serial.println(F("Erwartet: ALLE LEDs nacheinander ROT, GRUEN, BLAU."));
  Serial.println(F("Falsche Farbe (z. B. gruen statt rot) -> COLOR_ORDER aendern."));
  Serial.println(F("Einzelne dunkle LEDs -> LED defekt bzw. Kette dort unterbrochen."));

  const CRGB colors[3]     = { CRGB::Red, CRGB::Green, CRGB::Blue };
  const char *colorNames[3] = { "ROT", "GRUEN", "BLAU" };
  for (uint8_t c = 0; c < 3; c++) {
    Serial.printf("  -> %s\n", colorNames[c]);
    fill_solid(leds, NUM_LEDS, colors[c]);
    FastLED.show();
    delay(COLOR_HOLD_MS);
  }
  FastLED.clear(true);
  delay(500);
}

// -------------------------------------------------------------------------------------
// Test 2: LED 0 zeigen, dann Pixel in Verdrahtungsreihenfolge laufen lassen
// -------------------------------------------------------------------------------------
void testIndex() {
  Serial.println();
  Serial.println(F("=== Test 2: LED 0 und Verdrahtungsreihenfolge ==="));
  Serial.println(F("LED 0 leuchtet 3 s WEISS. Bitte notieren: liegt sie links/rechts, oben/unten?"));
  FastLED.clear();
  leds[0] = CRGB::White;
  FastLED.show();
  delay(3000);

  Serial.println(F("Jetzt laeuft ein Pixel ueber alle LEDs (Matrix 1 rot, 2 gruen, 3 blau)."));
  Serial.println(F("Bitte beobachten: laeuft es spaltenweise im Zickzack (runter, rauf, runter ...)?"));
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t m = i / LEDS_PER_MATRIX;
    if (i % LEDS_PER_MATRIX == 0) Serial.printf("  -> Matrix %u (LED %u bis %u)\n", m + 1, i, i + LEDS_PER_MATRIX - 1);
    FastLED.clear();
    leds[i] = matrixColor[m % 3];
    FastLED.show();
    delay(INDEX_STEP_MS);
  }
  FastLED.clear(true);
  delay(500);
}

// -------------------------------------------------------------------------------------
// Test 3: Mapping ueber x/y-Koordinaten
// -------------------------------------------------------------------------------------
void testMapping() {
  Serial.println();
  Serial.println(F("=== Test 3: Mapping (x/y) ==="));
  Serial.println(F("a) Ecken: OBEN LINKS weisses 'L' (3 Pixel), OBEN RECHTS rot, UNTEN LINKS gruen, UNTEN RECHTS blau."));
  FastLED.clear();
  setXY(0, 0, CRGB::White);
  setXY(1, 0, CRGB::White);
  setXY(0, 1, CRGB::White);
  setXY(TOTAL_WIDTH - 1, 0, CRGB::Red);
  setXY(0, MATRIX_HEIGHT - 1, CRGB::Green);
  setXY(TOTAL_WIDTH - 1, MATRIX_HEIGHT - 1, CRGB::Blue);
  FastLED.show();
  delay(4000);

  Serial.println(F("b) Ein durchgehender senkrechter Balken (8 Pixel hoch) laeuft von LINKS nach RECHTS."));
  Serial.println(F("   Springt/zerfaellt der Balken -> Mapping-Einstellungen anpassen."));
  for (uint16_t x = 0; x < TOTAL_WIDTH; x++) {
    FastLED.clear();
    for (uint16_t y = 0; y < MATRIX_HEIGHT; y++) setXY(x, y, CRGB::Red);
    FastLED.show();
    delay(BAR_STEP_MS);
  }

  Serial.println(F("c) Ein durchgehender waagrechter Balken laeuft von OBEN nach UNTEN (ueber die ganze Breite)."));
  for (uint16_t y = 0; y < MATRIX_HEIGHT; y++) {
    FastLED.clear();
    for (uint16_t x = 0; x < TOTAL_WIDTH; x++) setXY(x, y, CRGB::Red);
    FastLED.show();
    delay(BAR_STEP_MS * 5);
  }
  FastLED.clear(true);
  delay(1000);
}

// -------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("Laufschrift_Test_2026_V1 - Pixel-Test"));
  Serial.printf("Matrizen: %u  |  Pixel: %u x %u = %u LEDs  |  Daten-Pin: GPIO %u  |  Helligkeit: %u\n",
                NUM_MATRICES, TOTAL_WIDTH, MATRIX_HEIGHT, NUM_LEDS, DATA_PIN, BRIGHTNESS);

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(MAX_POWER_VOLTS, MAX_POWER_MILLIAMPS);  // schuetzt das 3-A-Netzteil
  FastLED.clear(true);
}

void loop() {
  testColors();
  testIndex();
  testMapping();
  Serial.println(F("\n--- Durchlauf beendet, Neustart in 3 s ---"));
  delay(3000);
}
