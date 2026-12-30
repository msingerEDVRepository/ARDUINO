// =====================================================================================
//  Laufschrift_2027_V1  -  zeitgesteuerte Laufschrift auf WS2812B-Matrizen (je 8x32 Pixel)
// =====================================================================================
//  Basis: Laufschrift_2026_V1 (Laufschrift, Farbwechsel, Feuerwerk-Sterne)
//  Neu:   WLAN + Uhrzeit per NTP; je nach Uhrzeit unterschiedliche Anzeige:
//
//    02:00:00 - 18:00:59   a) dunkel (keine Schrift)            - spaeter evtl. News
//    18:01:00 - 23:49:59   b) "*** Herzlich Willkommen Brigitta und Andreas ***"
//    23:50:00 - 23:59:00   c) Countdown im 10-Sekunden-Takt (mm:ss) auf der mittleren Matrix
//    23:59:01 - 23:59:59   d) Countdown im Sekundentakt 59 ... 1 auf der mittleren Matrix
//    00:00:00              Countdown-Ende "0"
//    00:00:01 - 00:00:59   e) grosses Feuerwerk ueber alle 3 Matrizen
//    00:01:00 - 01:59:59   f) "*** Prost Neujahr 2027 ***" (wie Laufschrift_2026_V1)
//
//    Ohne gueltige Uhrzeit (WLAN/NTP noch nicht da) laeuft der Begruessungstext b).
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
//    WiFi und NTP sind im ESP32-Board-Paket enthalten.
// =====================================================================================

#include <Arduino.h>
#include <FastLED.h>                    // vor den #defines einbinden (sonst Namenskonflikt mit DATA_PIN)
#include <Adafruit_GFX.h>

// ------------------------------ Einstellungen ----------------------------------------
// WLAN  -  PASSWORT NUR BEIM AUFSPIELEN EINTRAGEN, NICHT MIT PASSWORT COMMITTEN!
#define WIFI_SSID           "FoehrFriends"
#define WIFI_PASSWORD       ""          // <-- hier das WLAN-Passwort eintragen

// Uhrzeit
#define NTP_SERVER_1        "de.pool.ntp.org"
#define NTP_SERVER_2        "pool.ntp.org"
#define TIME_ZONE           "CET-1CEST,M3.5.0,M10.5.0/3"   // Deutschland inkl. Sommerzeit
#define TEST_START_TIME     ""          // Testmodus: z. B. "23:49:30" -> simulierte Uhr ab Einschalten
                                        // ""  = normale Uhrzeit aus dem Internet

// Hardware
#define DATA_PIN            26          // GPIO 26 = Datenleitung zu DIN Matrix 1
#define LED_TYPE            WS2812B
#define COLOR_ORDER         GRB         // im Pixel-Test bestaetigt

#define NUM_MATRICES        3           // 3 Matrizen nebeneinander = 96 x 8 Pixel
#define MATRIX_WIDTH        32
#define MATRIX_HEIGHT       8

// Mapping (Pixel-Test 26.12.2026: LED 0 unten rechts, Spalten im Zickzack)
#define DATA_IN_LEFT        false
#define FIRST_PIXEL_TOP     false
#define SERPENTINE          true

// Helligkeit / Strom
#define BRIGHTNESS          30          // 0..255
#define MAX_POWER_VOLTS     5
#define MAX_POWER_MILLIAMPS 2500        // Netzteil 3 A, Rest als Reserve fuer den ESP32

// Texte
#define TEXT_WILLKOMMEN     "*** Herzlich Willkommen Brigitta und Andreas ***"
#define TEXT_NEUJAHR        "*** Prost Neujahr 2027 ***"

// Laufschrift
#define SCROLL_DELAY_MS     60          // ms pro Pixel-Schritt: kleiner = schneller
#define SCROLL_GAP_MS       500         // Pause, nachdem der Text komplett herausgelaufen ist
#define SCROLL_RIGHT_TO_LEFT true       // true: von rechts nach links (normal lesbar)
#define FIREWORKS           true        // true: die '*' im Text explodieren wie Silvester-Raketen
#define FIREWORK_PERIOD_MS  1500        // Dauer einer Rakete (Aufstieg, Explosion, Pause) in ms
#define START_CHECK_MS      3000        // Dauer der Anzeige "M1 M2 M3" beim Start (0 = aus)
// -------------------------------------------------------------------------------------

#include "LED_LAUFSCHRIFT.h"
#include "ZEIT_WLAN.h"

// Farbwechsel der Laufschrift: je Durchlauf die naechste Farbe (max. 8 Farben)
const uint16_t TEXT_COLORS[] = {
  LedMatrix::rgb(255, 0, 0),            // 1. Durchlauf: ROT
  LedMatrix::rgb(0, 255, 0),            // 2. Durchlauf: GRUEN
  LedMatrix::rgb(0, 0, 255),            // 3. Durchlauf: BLAU
};
const uint8_t NUM_TEXT_COLORS = sizeof(TEXT_COLORS) / sizeof(TEXT_COLORS[0]);

// Farben des Countdowns
const uint16_t COLOR_COUNTDOWN      = LedMatrix::rgb(255, 180, 0);   // gold
const uint16_t COLOR_COUNTDOWN_LAST = LedMatrix::rgb(255, 0, 0);     // rot (letzte 10 Sekunden)

Laufschrift laufschrift;

// -------------------------------------------------------------------------------------
// Anzeige-Modi je nach Uhrzeit
// -------------------------------------------------------------------------------------
enum Modus { M_KEINE_ZEIT, M_DUNKEL, M_WILLKOMMEN, M_COUNTDOWN_10S, M_COUNTDOWN_1S, M_FEUERWERK, M_NEUJAHR };
const char *modusName[] = { "keine Uhrzeit -> Begruessung", "a) dunkel", "b) Begruessung",
                            "c) Countdown 10 s", "d) Countdown 1 s", "e) Feuerwerk", "f) Prost Neujahr" };

#define HMS(h, m, s) ((h) * 3600L + (m) * 60L + (s))

Modus modusFuerZeit(int32_t sec) {
  if (sec <  HMS( 0,  1, 0)) return M_FEUERWERK;       // 00:00:00 - 00:00:59
  if (sec <  HMS( 2,  0, 0)) return M_NEUJAHR;         // 00:01:00 - 01:59:59
  if (sec <  HMS(18,  1, 0)) return M_DUNKEL;          // 02:00:00 - 18:00:59
  if (sec <  HMS(23, 50, 0)) return M_WILLKOMMEN;      // 18:01:00 - 23:49:59
  if (sec <= HMS(23, 59, 0)) return M_COUNTDOWN_10S;   // 23:50:00 - 23:59:00
  return M_COUNTDOWN_1S;                               // 23:59:01 - 23:59:59
}

Modus  aktuellerModus = (Modus)-1;
String letzteAnzeige;                  // Countdown nur neu zeichnen, wenn sich der Wert aendert

const char *laufenderText = nullptr;   // welcher Text gerade laeuft (nullptr = keiner)

// Startet einen Text. Laeuft derselbe Text bereits, wird er NICHT neu gestartet -
// sonst wuerde der Farbwechsel jedes Mal wieder bei ROT beginnen (Korrektur 30.12.2026).
void startLaufschrift(const char *text) {
  if (laufenderText == text) return;
  laufenderText = text;
  laufschrift.begin(text, TEXT_COLORS, NUM_TEXT_COLORS,
                    SCROLL_DELAY_MS, SCROLL_GAP_MS, SCROLL_RIGHT_TO_LEFT,
                    FIREWORKS, FIREWORK_PERIOD_MS);
}

// wird einmal beim Wechsel in einen neuen Modus aufgerufen
void modusWechsel(Modus neu) {
  aktuellerModus = neu;
  letzteAnzeige  = "";
  Serial.printf("[%s] Modus: %s\n", timeString().c_str(), modusName[neu]);
  if (neu != M_KEINE_ZEIT && neu != M_WILLKOMMEN && neu != M_NEUJAHR) laufenderText = nullptr;
  switch (neu) {
    case M_DUNKEL:        FastLED.clear(true);               break;
    case M_KEINE_ZEIT:
    case M_WILLKOMMEN:    startLaufschrift(TEXT_WILLKOMMEN); break;
    case M_NEUJAHR:       startLaufschrift(TEXT_NEUJAHR);    break;
    default:              FastLED.clear(true);               break;   // Countdown / Feuerwerk
  }
}

// -------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("Laufschrift_2027_V1"));

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(MAX_POWER_VOLTS, MAX_POWER_MILLIAMPS);  // schuetzt das 3-A-Netzteil
  FastLED.clear(true);

  matrix.setTextWrap(false);           // Text nicht umbrechen, sondern seitlich herauslaufen lassen
  matrix.setTextSize(1);               // Standard-Schrift 5x7 (+1 Pixel Abstand)

  beginWifiAndTime();                  // WLAN + NTP starten (laeuft im Hintergrund weiter)
  showMatrixNumbers(START_CHECK_MS);   // Kontrolle: welche Matrix ist M1, M2, M3?

  Serial.printf("Matrizen: %u (%u x %u Pixel)  |  Daten-Pin: GPIO %u  |  Helligkeit: %u\n",
                NUM_MATRICES, TOTAL_WIDTH, MATRIX_HEIGHT, DATA_PIN, BRIGHTNESS);
}

void loop() {
  handleWifi();

  int32_t sec;
  static bool    zeitWarSchonOk = false;
  static int32_t letzteSec      = 0;
  if (getSecondsOfDay(sec)) {
    zeitWarSchonOk = true;
    letzteSec      = sec;
  } else if (zeitWarSchonOk) {
    sec = letzteSec;                   // Sicherheitsnetz: einmal gueltige Zeit nie wieder "verlieren"
  }
  Modus soll = zeitWarSchonOk ? modusFuerZeit(sec) : M_KEINE_ZEIT;
  if (soll != aktuellerModus) modusWechsel(soll);

  switch (aktuellerModus) {
    case M_KEINE_ZEIT:
    case M_WILLKOMMEN:
    case M_NEUJAHR:
      laufschrift.update();            // nicht blockierend
      break;

    case M_COUNTDOWN_10S: {            // Restzeit bis Mitternacht, auf 10 s aufgerundet: 10:00, 09:50 ... 01:00
      int32_t rest = 86400L - sec;
      rest = ((rest + 9) / 10) * 10;
      char buf[8];
      snprintf(buf, sizeof(buf), "%02ld:%02ld", (long)(rest / 60), (long)(rest % 60));
      if (letzteAnzeige != buf) {
        letzteAnzeige = buf;
        showOnMiddleMatrix(letzteAnzeige, COLOR_COUNTDOWN);
        Serial.printf("Countdown %s\n", buf);
      }
      break;
    }

    case M_COUNTDOWN_1S: {             // 59 ... 1 Sekunden; die letzten 10 in Rot
      int32_t rest = 86400L - sec;
      String txt = String(rest);
      if (letzteAnzeige != txt) {
        letzteAnzeige = txt;
        showOnMiddleMatrix(txt, rest <= 10 ? COLOR_COUNTDOWN_LAST : COLOR_COUNTDOWN);
        Serial.printf("Countdown %ld\n", (long)rest);
      }
      break;
    }

    case M_FEUERWERK:
      if (sec == 0) {                  // 00:00:00 -> Countdown endet mit "0" (1 Sekunde)
        if (letzteAnzeige != "0") {
          letzteAnzeige = "0";
          showOnMiddleMatrix(letzteAnzeige, COLOR_COUNTDOWN_LAST);
          Serial.println(F("Countdown 0 - Prost Neujahr!"));
        }
      } else {
        drawBigFirework(millis());     // 00:00:01 - 00:00:59
      }
      break;

    case M_DUNKEL:
    default:
      break;                           // nichts anzeigen
  }
}
