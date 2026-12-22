# LAUFSCHRIFT

Laufschrift auf drei in Reihe geschalteten WS2812B-LED-Matrizen (je 8×32 Pixel), gesteuert von einem ESP32.

**Ziel (Version 1):** Der fest einprogrammierte Text
`Dies ist ein erster Test einer Laufschrift . . . `
läuft in **Rot** von **rechts nach links** (gut lesbar) über alle drei Matrizen und wiederholt sich danach endlos.

---

## 1. Hardware

| Nr. | Bauteil | Anzahl | Bemerkung |
|-----|---------|--------|-----------|
| 1 | ESP32-**WROOM**-32 DevKit (bestätigt, F1) | 1 | Steuerung |
| 2 | WS2812B / WS2812ECO Matrix 8×32, 256 Pixel, 5050 SMD | 3 | zusammen 96×8 = **768 LEDs** |
| 3 | Netzteil 5 V / 3 A, Anschluss per Schraubklemmen (F6) | 1 | Stromversorgung Matrizen + ESP32 |
| 4 | Kabel & Breadboard | – | |

**Zubehör:** Widerstand 330 Ω und Elko 1000 µF sind vorhanden (F5) und werden eingebaut. Ein Pegelwandler ist nicht vorhanden; es wird zunächst ohne getestet.

| Bauteil | Zweck |
|---------|-------|
| Widerstand 330–470 Ω | in die Datenleitung direkt vor der ersten Matrix (schützt den ersten LED-Chip, dämpft Signalreflexionen) |
| Elko 1000 µF / ≥ 6,3 V | parallel an 5 V/GND am Eingang der ersten Matrix (fängt Einschalt-Stromspitzen ab) |
| Pegelwandler 74AHCT125 oder 74HCT245 (optional) | wandelt das 3,3-V-Datensignal des ESP32 auf 5 V. Läuft meistens auch ohne, mit Pegelwandler aber zuverlässiger |
| Kabel ≥ 0,75 mm² (bzw. AWG 18) | für die 5-V-/GND-Versorgung der Matrizen (**nicht** über das Breadboard führen) |

---

## 2. Wichtige technische Randbedingungen

### 2.1 Stromverbrauch – der kritischste Punkt

- Eine WS2812B-LED braucht bei voller Helligkeit ca. **20 mA pro Farbe** (Weiß ≈ 60 mA).
- 768 LEDs voll rot = 768 × 20 mA ≈ **15 A** – das Netzteil liefert nur **3 A**.
- Bei einer Laufschrift leuchten aber nur ca. 15–30 % der Pixel, und die Helligkeit wird ohnehin reduziert (bei 8×32-Matrizen ist schon Helligkeit 20–40 von 255 hell genug für innen).
- **Lösung in der Software:** `FastLED.setMaxPowerInVoltsAndMilliamps(5, 2500)` – FastLED dimmt automatisch, bevor das Netzteil überlastet wird (2,5 A für die LEDs, Rest als Reserve für den ESP32). So wird es auch bei den Wortuhren gemacht.
- Start-Helligkeit: ca. **30** (anpassbar).

### 2.2 Stromeinspeisung

- Jede Matrix hat **mittig** eigene Einspeisekabel für die Stromversorgung (bestätigt, F3); die JST-Stecker zum Verketten sitzen links und rechts.
- Das Netzteil hat **Schraubklemmen** (F6): Dort werden die Einspeisekabel aller drei Matrizen und die Versorgung des ESP32 direkt angeschraubt. Die 5 V/GND sollten **an jede der drei Matrizen direkt vom Netzteil** (sternförmig) geführt werden, nicht nur am Anfang der Kette – sonst Spannungsabfall, Farbverfälschung und warme Stecker.
- Die hohen Ströme **nicht über das Breadboard** führen (Breadboard-Kontakte vertragen nur ca. 1 A).
- **Gemeinsame Masse (GND)** von Netzteil, Matrizen und ESP32 ist Pflicht, sonst funktioniert die Datenleitung nicht.

### 2.3 ESP32-Versorgung / USB

- Im Betrieb: ESP32 über **5V/VIN-Pin** aus dem Netzteil versorgen.
- Beim Programmieren über USB: Die 5-V-Leitung vom Netzteil zum ESP32-VIN **abklemmen** (GND verbunden lassen), damit USB-5V und Netzteil-5V nicht gegeneinander arbeiten. Die Matrizen bleiben am Netzteil.

### 2.4 Datenleitung

- Daten-Pin: **GPIO 21** (wie bei allen Wortuhren – einheitlich für alle Projekte).
- Die drei Matrizen werden hintereinander geschaltet: ESP32 → DIN Matrix 1 → DOUT Matrix 1 → DIN Matrix 2 → DOUT Matrix 2 → DIN Matrix 3.
- Die Matrizen haben links und rechts JST-Stecker (F3). Welcher davon DIN (Eingang) und welcher DOUT (Ausgang) ist, steht auf der Platine bzw. zeigt ein Pfeil – **vor dem Anschließen prüfen**. Der Ausgang (DOUT) einer Matrix wird mit dem Eingang (DIN) der nächsten verbunden.
- Datenleitung vom ESP32 zur ersten Matrix möglichst kurz halten (< 50 cm).

### 2.5 Pixel-Anordnung (Mapping)

- Die 8×32-Matrizen sind intern fast immer **spaltenweise im Zickzack („Serpentine“)** verdrahtet: Spalte 1 von oben nach unten, Spalte 2 von unten nach oben usw.
- Dieses Mapping wird in Phase 2 mit einem Testprogramm **überprüft**, bevor die Laufschrift programmiert wird.

### 2.6 GPIO-Belegung (ESP32-WROOM-32 DevKit)

Alle Pins werden hier verbindlich festgelegt – auch die für spätere Erweiterungen, damit es beim Ausbau keine Konflikte gibt.

| GPIO | Funktion | Ab Version | Bemerkung |
|------|----------|-----------|-----------|
| **GPIO 21** | **Datenleitung zu den LED-Matrizen (DIN Matrix 1)** | **V1** | über Widerstand 330 Ω; einheitlich mit den Wortuhren |
| GPIO 2 | Status-LED (blaue LED auf dem DevKit) | später | z. B. Anzeige „WLAN verbunden“ |
| GPIO 32 | Taster 1 (z. B. Helligkeit / Modus) | später | Taster gegen GND, interner Pull-up |
| GPIO 33 | Taster 2 (z. B. Geschwindigkeit / nächster Text) | später | Taster gegen GND, interner Pull-up |
| GPIO 34 | Lichtsensor (LDR) für automatische Helligkeit | später | nur Eingang, ADC1 – funktioniert auch bei aktivem WLAN |
| GPIO 25 | I²C SDA (z. B. Echtzeituhr DS3231, Sensor BME280) | später | Standard-SDA wäre GPIO 21 – der ist aber schon für die LEDs belegt, daher umgelegt mit `Wire.begin(25, 26)` |
| GPIO 26 | I²C SCL | später | siehe GPIO 25 |
| 5V / VIN | Versorgung des ESP32 aus dem Netzteil | V1 | beim Programmieren über USB abklemmen |
| GND | gemeinsame Masse mit Netzteil und Matrizen | V1 | Pflicht |

**Nicht verwenden:** GPIO 6–11 (interner Flash-Speicher), GPIO 0, 2, 5, 12, 15 nur mit Vorsicht (Boot-Pins; GPIO 2 ist als Status-LED unkritisch), GPIO 34–39 haben keinen internen Pull-up und sind nur Eingänge.

---

## 3. Verdrahtung (Übersicht)

```
            +------------------------------- 5V Netzteil (3A) -------------------------------+
            |  +5V                                                                    GND   |
            |   |                                                                      |    |
            +---|----------------------------------------------------------------------|----+
                |                  |                     |                    |        |
                |                  +--- 5V Matrix 1      +--- 5V Matrix 2     +--- 5V Matrix 3
                |                  (Einspeisung jeweils mittig an der Matrix; GND ebenso direkt
                |                   von den Schraubklemmen des Netzteils an alle 3 Matrizen)
                |
                +--- VIN/5V ESP32 (beim Programmieren über USB abklemmen!)

   ESP32 GPIO 21 ---[330Ω]---> DIN Matrix 1   DOUT ---> DIN Matrix 2   DOUT ---> DIN Matrix 3
   ESP32 GND ------------------- GND (gemeinsame Masse mit Netzteil + Matrizen)

   Elko 1000µF: + an 5V, – an GND, direkt am Einspeisepunkt von Matrix 1
```

Anordnung der Matrizen (Blick von vorne):

```
   +---------- Matrix 1 ----------+---------- Matrix 2 ----------+---------- Matrix 3 ----------+
   |           32 × 8             |           32 × 8             |           32 × 8             |
   +------------------------------+------------------------------+------------------------------+
   ^ Dateneingang                                                    Gesamt: 96 × 8 Pixel
   Laufrichtung des Textes:  <-------------------------------------------------------------
```

(Auf welcher Seite der Dateneingang (DIN) von Matrix 1 liegt, ergibt sich aus der Beschriftung der JST-Stecker – beides geht, es ändert nur eine Einstellung im Programm. Der Pixel-Test in Phase 2 bestätigt die Anordnung.)

---

## 4. Software

| Punkt | Festlegung (Vorschlag) |
|-------|------------------------|
| Entwicklungsumgebung | Arduino IDE, **aktuellste Version** (F9) |
| Board-Paket | „esp32“ von Espressif, **aktuellste Version** (F9); Board-Auswahl: „ESP32 Dev Module“ |
| Daten-Pin | **GPIO 21** (F4) |
| LED-Bibliothek | **FastLED** (wie bei den Wortuhren); LED-Typ WS2812B, Farbreihenfolge GRB |
| Matrix/Text | **FastLED NeoMatrix** (Marc Merlin) + **Adafruit GFX Library** – übernimmt das Pixel-Mapping über mehrere Matrizen und bringt eine fertige 5×7-Schrift mit Scroll-Unterstützung mit |
| Schrift | Standard-Schrift von Adafruit GFX (5×7 Pixel + 1 Pixel Abstand – passt genau auf 8 Zeilen) |
| Farbe | Rot (255, 0, 0) |
| Helligkeit | 30 von 255 (Startwert) |
| Stromgrenze | 5 V / 2500 mA (per Software) |
| Laufrichtung | **von rechts nach links** (F3, geändert für bessere Lesbarkeit) |
| Scroll-Geschwindigkeit | Startwert 40 ms pro Pixel-Schritt – **wird beim Testen ausprobiert** (F8) |
| Ordner-/Dateiname | `LAUFSCHRIFT/Laufschrift_2026_V1/Laufschrift_2026_V1.ino` (analog zu den Wortuhren) |

---

## 5. Vorgehensplan

### Phase 0 – Klärung (siehe Abschnitt 6)
Offene Fragen beantworten, fehlendes Zubehör besorgen.

### Phase 1 – Aufbau einer einzelnen Matrix
1. **Nur Matrix 1** anschließen (5V, GND, DIN über 330 Ω an GPIO 21).
2. ESP32 per USB am Rechner, Matrix am Netzteil, GND gemeinsam.
3. Bibliotheken in der Arduino IDE installieren.

### Phase 2 – Testprogramm „Pixel-Test“ (`Laufschrift_Test_2026_V1`)

**Programm:** [`Laufschrift_Test_2026_V1/Laufschrift_Test_2026_V1.ino`](Laufschrift_Test_2026_V1/Laufschrift_Test_2026_V1.ino) – benötigt nur die Bibliothek **FastLED**.

Bedienung:
- Arduino IDE: Board **„ESP32 Dev Module“**, Port wählen, hochladen. Seriellen Monitor mit **115200 Baud** öffnen – dort steht bei jedem Test, was zu sehen sein muss.
- Daten-Pin **GPIO 21**, Helligkeit 30, Stromgrenze 2500 mA.
- `NUM_MATRICES` oben im Programm: **1** für Phase 2, **3** für Phase 3.
- Zeigt ein Test etwas anderes als erwartet, werden oben im Programm angepasst: `COLOR_ORDER` (Farben), `DATA_IN_LEFT` (LED 0 links/rechts), `FIRST_PIXEL_TOP` (LED 0 oben/unten), `SERPENTINE` (Zickzack ja/nein).

Ablauf (Endlosschleife):
1. Alle LEDs kurz in Rot, Grün, Blau (prüft Farbreihenfolge GRB und Funktion aller LEDs – bei sehr niedriger Helligkeit).
2. Ein einzelnes Pixel läuft nacheinander über alle LEDs → zeigt, wo LED 0 sitzt und wie die Zickzack-Verdrahtung verläuft.
3. Ergebnis wird hier im README dokumentiert (Mapping-Parameter).

### Phase 3 – Alle drei Matrizen
1. Matrix 2 und 3 anhängen, jede mit eigener Stromeinspeisung.
2. Pixel-Test für alle 768 LEDs wiederholen → prüft, dass die Kette und die Anordnung (96×8) stimmen.

### Phase 4 – Laufschrift (`Laufschrift_2026_V1`)
1. Text „Dies ist ein erster Test einer Laufschrift . . . “ in Rot, von rechts nach links, Endlosschleife.
2. Helligkeit, Geschwindigkeit und Stromgrenze als Konstanten oben im Programm, damit sie leicht anzupassen sind.
3. Test, Feinabstimmung, Ergebnis ins Repository übernehmen (Commit/Push).

### Spätere Ausbaustufen (nur als Ausblick, nicht Teil von V1)
- Text, Farbe, Geschwindigkeit und Helligkeit über eine **WLAN-Weboberfläche** einstellen (wie bei den Wortuhren, gespeichert mit `Preferences`).
- Deutsche **Umlaute** (ä, ö, ü, ß) – die Standard-Schrift braucht dafür eine Anpassung.
- Uhrzeit/Datum, Wetterdaten oder MQTT-Nachrichten als Laufschrift.
- Mehrfarbiger Text, Effekte.

---

## 6. Fragen und Antworten

### Geklärt (22.12.2026)

| Nr. | Frage | Antwort |
|-----|-------|---------|
| **F1** | Welches ESP32-Board genau? | **ESP32-WROOM-32** DevKit. |
| **F2** | Matrizen nebeneinander (eine Zeile, 96×8 Pixel)? | **Ja**, nebeneinander. |
| **F3** | Anschlüsse der Matrizen / Laufrichtung | JST-Verbindungsstecker sind **links und rechts** vorhanden, die Stromversorgung sitzt **mittig**. Laufrichtung: zuerst „links nach rechts“ gewünscht, dann **geändert auf rechts nach links**, damit der Text normal lesbar ist. |
| **F5** | Widerstand, Elko, Pegelwandler vorhanden? | **Widerstand 330 Ω** und **Elko 1000 µF** sind vorhanden. Kein Pegelwandler – es wird zunächst ohne getestet. |
| **F6** | Anschluss des Netzteils? | **Schraubklemmen**. |
| **F4** | Daten-Pin GPIO 21 in Ordnung? | **Ja**, GPIO 21. |
| **F7** | Startwert Helligkeit? | **30** (von 255). |
| **F9** | Arduino IDE und ESP32-Board-Paket? | Beides in der **aktuellsten Version** installiert. |
| **F10** | Später WLAN-Weboberfläche und Umlaute? | Den Vorschlägen wird gefolgt: Code wird von Anfang an so gegliedert (z. B. eigene Datei `LED_LAUFSCHRIFT.h`), dass das später leicht ergänzt werden kann. GPIOs für Erweiterungen siehe Abschnitt 2.6. |
| **F8** | Scroll-Geschwindigkeit? | **Wird ausprobiert.** Startwert 40 ms pro Pixel-Schritt; als Konstante `SCROLL_DELAY_MS` oben im Programm, damit sie leicht geändert werden kann. Text läuft komplett heraus, dann kurze Lücke und Neustart. |

> **Hinweis zur Laufrichtung (F3):** Der Text läuft von rechts nach links: Er kommt am rechten Rand herein, der Anfang des Satzes erscheint zuerst. So liest er sich ganz normal. Die Richtung wird im Programm trotzdem als Konstante angelegt und kann bei Bedarf umgestellt werden.

Alle Fragen sind geklärt.

---

## 7. Status

- [x] Verzeichnis angelegt
- [x] Plan erstellt
- [x] Phase 0 – alle Fragen F1–F10 geklärt (Tempo wird beim Testen ermittelt)
- [ ] Phase 1 – eine Matrix aufgebaut
- [ ] Phase 2 – Pixel-Test erfolgreich
- [ ] Phase 3 – drei Matrizen verkettet
- [ ] Phase 4 – Laufschrift V1 läuft
