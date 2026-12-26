// =====================================================================================
//  Laufschrift_2026_V1  -  Laufschrift auf WS2812B-Matrizen (je 8x32 Pixel)
// =====================================================================================
//  Version 1: fest einprogrammierter Text in ROT, laeuft von rechts nach links,
//             Endlosschleife. Zunaechst mit 1 Matrix (spaeter NUM_MATRICES = 3).
//
//  Hardware:
//    ESP32-WROOM-32 DevKit (Board in der Arduino IDE: "ESP32 Dev Module")
//    GPIO 26 --[330 Ohm]--> DIN Matrix 1 ; DOUT Matrix 1 -> DIN Matrix 2 -> DIN Matrix 3
//    Netzteil 5V/3A, gemeinsame Masse (GND) von Netzteil, Matrizen und ESP32
//    Anordnung von vorne: Matrix 3 | Matrix 2 | Matrix 1 (Dateneingang rechts)
//
//  Bibliotheken (Bibliotheksverwalter, aktuelle Versionen):
//    - "FastLED" (Daniel Garcia)
//    - "Adafruit GFX Library" (Adafruit)  -> bringt die 5x7-Schrift mit
// =====================================================================================

#include <Arduino.h>
#include <FastLED.h>                    // vor den #defines einbinden (sonst Namenskonflikt mit DATA_PIN)
#include <Adafruit_GFX.h>

// ------------------------------ Einstellungen ----------------------------------------
// Hardware
#define DATA_PIN            26          // GPIO 26 = Datenleitung zu DIN Matrix 1
#define LED_TYPE            WS2812B
#define COLOR_ORDER         GRB         // im Pixel-Test bestaetigt

#define NUM_MATRICES        1           // jetzt 1; nach Anschluss der anderen beiden: 3
#define MATRIX_WIDTH        32
#define MATRIX_HEIGHT       8

// Mapping (Pixel-Test 26.12.2026: LED 0 unten rechts, Spalten im Zickzack)
#define DATA_IN_LEFT        false
#define FIRST_PIXEL_TOP     false
#define SERPENTINE          true

// Helligkeit / Strom
#define BRIGHTNESS          30          // 0..255 (F7)
#define MAX_POWER_VOLTS     5
#define MAX_POWER_MILLIAMPS 2500        // Netzteil 3 A, Rest als Reserve fuer den ESP32

// Laufschrift
#define LAUFTEXT            "Dies ist ein erster Test einer Laufschrift . . . "
#define TEXT_R              255         // Farbe Rot
#define TEXT_G              0
#define TEXT_B              0
#define SCROLL_DELAY_MS     40          // ms pro Pixel-Schritt: kleiner = schneller (ausprobieren, F8)
#define SCROLL_GAP_MS       500         // Pause, nachdem der Text komplett herausgelaufen ist
#define SCROLL_RIGHT_TO_LEFT true       // true: von rechts nach links (normal lesbar)
// -------------------------------------------------------------------------------------

#include "LED_LAUFSCHRIFT.h"

Laufschrift laufschrift;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("Laufschrift_2026_V1"));

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(MAX_POWER_VOLTS, MAX_POWER_MILLIAMPS);  // schuetzt das 3-A-Netzteil
  FastLED.clear(true);

  matrix.setTextWrap(false);           // Text nicht umbrechen, sondern seitlich herauslaufen lassen
  matrix.setTextSize(1);               // Standard-Schrift 5x7 (+1 Pixel Abstand)

  laufschrift.begin(LAUFTEXT, LedMatrix::rgb(TEXT_R, TEXT_G, TEXT_B),
                    SCROLL_DELAY_MS, SCROLL_GAP_MS, SCROLL_RIGHT_TO_LEFT);

  Serial.printf("Matrizen: %u (%u x %u Pixel)  |  Daten-Pin: GPIO %u  |  Helligkeit: %u\n",
                NUM_MATRICES, TOTAL_WIDTH, MATRIX_HEIGHT, DATA_PIN, BRIGHTNESS);
  Serial.printf("Text: \"%s\"  |  Breite: %d Pixel  |  Tempo: %u ms/Schritt\n",
                LAUFTEXT, laufschrift.textWidth, SCROLL_DELAY_MS);
}

void loop() {
  laufschrift.update();                // nicht blockierend
}
