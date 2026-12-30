// =====================================================================================
//  ZEIT_WLAN.h  -  WLAN-Verbindung und Uhrzeit per NTP (Laufschrift_2027_V1)
// =====================================================================================
//  - verbindet sich mit dem WLAN (nicht blockierend, versucht es alle 30 s erneut)
//  - holt Datum und Uhrzeit von NTP-Servern, deutsche Zeitzone inkl. Sommerzeit
//  - Testmodus: mit TEST_START_TIME (z. B. "23:49:30") laeuft eine simulierte Uhr ab
//    dem Einschalten - so laesst sich der Ablauf bis Mitternacht jederzeit testen
//
//  Erwartet, dass vorher in der .ino definiert sind:
//    WIFI_SSID, WIFI_PASSWORD, NTP_SERVER_1, NTP_SERVER_2, TIME_ZONE, TEST_START_TIME
// =====================================================================================
#pragma once

#include <WiFi.h>
#include <time.h>

bool     wifiWasConnected = false;
uint32_t lastWifiAttempt  = 0;

// Testmodus: Startzeit in Sekunden seit Mitternacht, -1 = aus
int32_t  testStartSec = -1;

void beginWifiAndTime() {
  // Testmodus auswerten ("HH:MM:SS" oder "HH:MM")
  const char *t = TEST_START_TIME;
  if (t && t[0]) {
    int hh = 0, mm = 0, ss = 0;
    if (sscanf(t, "%d:%d:%d", &hh, &mm, &ss) >= 2) {
      testStartSec = hh * 3600L + mm * 60L + ss;
      Serial.printf("*** TESTMODUS: simulierte Uhr startet bei %02d:%02d:%02d ***\n", hh, mm, ss);
    }
  }

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttempt = millis();
  Serial.printf("WLAN: verbinde mit \"%s\" ...\n", WIFI_SSID);

  // Zeitzone Deutschland (MEZ/MESZ) + NTP-Server; die Synchronisierung laeuft im Hintergrund
  configTzTime(TIME_ZONE, NTP_SERVER_1, NTP_SERVER_2);
}

// regelmaessig aus loop() aufrufen: meldet Verbindungsaenderungen, verbindet neu
void handleWifi() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !wifiWasConnected) {
    Serial.printf("WLAN verbunden, IP-Adresse: %s\n", WiFi.localIP().toString().c_str());
  } else if (!connected && wifiWasConnected) {
    Serial.println(F("WLAN-Verbindung verloren"));
  }
  wifiWasConnected = connected;

  if (!connected && millis() - lastWifiAttempt > 30000) {   // alle 30 s neu versuchen
    lastWifiAttempt = millis();
    Serial.println(F("WLAN: neuer Verbindungsversuch ..."));
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

// Lokale Zeit direkt aus der internen Uhr lesen.
// HINWEIS: getLocalTime(&ti, 0) des ESP32-Pakets darf hier NICHT verwendet werden - es meldet
// gelegentlich "keine Zeit", wenn waehrend des Aufrufs die Millisekunde weiterspringt.
// Folge war ein kurzes Springen in einen anderen Modus (Flackern beim Countdown,
// Aufblitzen einzelner LEDs im Dunkelmodus). Korrigiert am 30.12.2026.
bool readLocalTime(struct tm &ti) {
  time_t now = time(nullptr);
  localtime_r(&now, &ti);
  return ti.tm_year >= (2024 - 1900);                        // erst nach NTP-Synchronisierung gueltig
}

// Aktuelle Uhrzeit als Sekunden seit Mitternacht (0 .. 86399).
// Rueckgabe false, solange noch keine gueltige Zeit vorliegt.
bool getSecondsOfDay(int32_t &sec) {
  if (testStartSec >= 0) {                                   // Testmodus
    sec = (testStartSec + millis() / 1000) % 86400L;
    return true;
  }
  struct tm ti;
  if (!readLocalTime(ti)) return false;                      // noch nicht synchronisiert
  sec = ti.tm_hour * 3600L + ti.tm_min * 60L + ti.tm_sec;
  return true;
}

// Datum + Uhrzeit als Text fuer den Seriellen Monitor
String timeString() {
  int32_t sec;
  if (!getSecondsOfDay(sec)) return String("--:--:--");
  char buf[32];
  if (testStartSec >= 0) {
    snprintf(buf, sizeof(buf), "TEST %02ld:%02ld:%02ld", (long)(sec / 3600), (long)(sec / 60 % 60), (long)(sec % 60));
  } else {
    struct tm ti;
    readLocalTime(ti);
    strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &ti);
  }
  return String(buf);
}
