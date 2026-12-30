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

- Daten-Pin: **GPIO 26** (am 26.12.2026 von GPIO 21 auf GPIO 26 geändert).
- Die drei Matrizen werden hintereinander geschaltet: ESP32 → DIN Matrix 1 → DOUT Matrix 1 → DIN Matrix 2 → DOUT Matrix 2 → DIN Matrix 3.
- Die Matrizen haben links und rechts JST-Stecker (F3). Welcher davon DIN (Eingang) und welcher DOUT (Ausgang) ist, steht auf der Platine bzw. zeigt ein Pfeil – **vor dem Anschließen prüfen**. Der Ausgang (DOUT) einer Matrix wird mit dem Eingang (DIN) der nächsten verbunden.
- Datenleitung vom ESP32 zur ersten Matrix möglichst kurz halten (< 50 cm).

### 2.5 Pixel-Anordnung (Mapping)

- Die 8×32-Matrizen sind intern fast immer **spaltenweise im Zickzack („Serpentine“)** verdrahtet: Spalte 1 von oben nach unten, Spalte 2 von unten nach oben usw.
- **Ergebnis Pixel-Test (26.12.2026, Matrix 1):** LED 0 liegt **unten rechts** (von vorne gesehen). Die Spalten sind im Zickzack verdrahtet und beginnen unten (rauf, runter, rauf …), die Kette läuft von rechts nach links. Die Matrix ist also gegenüber der Annahme um 180° gedreht.
- Einstellungen im Programm: `DATA_IN_LEFT false`, `FIRST_PIXEL_TOP false`, `SERPENTINE true`, `COLOR_ORDER GRB` (Farbtest erfolgreich).
- Folge für drei Matrizen: Der Dateneingang liegt **rechts**. **Matrix 1 sitzt rechts**, Matrix 2 in der Mitte, Matrix 3 links (von vorne gesehen).

### 2.6 GPIO-Belegung (ESP32-WROOM-32 DevKit)

Alle Pins werden hier verbindlich festgelegt – auch die für spätere Erweiterungen, damit es beim Ausbau keine Konflikte gibt.

| GPIO | Funktion | Ab Version | Bemerkung |
|------|----------|-----------|-----------|
| **GPIO 26** | **Datenleitung zu den LED-Matrizen (DIN Matrix 1)** | **V1** | über Widerstand 330 Ω (geändert von GPIO 21) |
| GPIO 2 | Status-LED (blaue LED auf dem DevKit) | später | z. B. Anzeige „WLAN verbunden“ |
| GPIO 32 | Taster 1 (z. B. Helligkeit / Modus) | später | Taster gegen GND, interner Pull-up |
| GPIO 33 | Taster 2 (z. B. Geschwindigkeit / nächster Text) | später | Taster gegen GND, interner Pull-up |
| GPIO 34 | Lichtsensor (LDR) für automatische Helligkeit | später | nur Eingang, ADC1 – funktioniert auch bei aktivem WLAN |
| GPIO 21 | I²C SDA (z. B. Echtzeituhr DS3231, Sensor BME280) | später | Standard-Pin, da GPIO 21 nicht mehr für die LEDs gebraucht wird |
| GPIO 22 | I²C SCL | später | Standard-Pin |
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

   ESP32 GPIO 26 ---[330Ω]---> DIN Matrix 1   DOUT ---> DIN Matrix 2   DOUT ---> DIN Matrix 3
   ESP32 GND ------------------- GND (gemeinsame Masse mit Netzteil + Matrizen)

   Elko 1000µF: + an 5V, – an GND, direkt am Einspeisepunkt von Matrix 1
```

Anordnung der Matrizen (Blick von vorne):

```
   +---------- Matrix 3 ----------+---------- Matrix 2 ----------+---------- Matrix 1 ----------+
   |           32 × 8             |           32 × 8             |           32 × 8             |
   +------------------------------+------------------------------+------------------------------+
   Gesamt: 96 × 8 Pixel                                               Dateneingang (LED 0 unten) ^
   Datenfluss:  DOUT M2 ---> DIN M3        DOUT M1 ---> DIN M2        DIN M1 <--- GPIO 26
   Laufrichtung des Textes:  <-------------------------------------------------------------
```

(Laut Pixel-Test liegt der Dateneingang (DIN) **rechts**; siehe Abschnitt 2.5.)

### 3.1 Stückliste (komplett)

**Vorhanden**

| Nr. | Teil | Anzahl | Verwendung |
|-----|------|--------|------------|
| H1 | ESP32-WROOM-32 DevKit | 1 | Steuerung, Daten an **GPIO 26** |
| H2 | WS2812B-Matrix 8×32 (JST links + rechts, Einspeisekabel mittig) | 3 | Anzeige 96×8 |
| H3 | Netzteil 5 V / 3 A mit Schraubklemmen | 1 | Versorgung |
| H4 | Widerstand 330 Ω | 1 | Datenleitung GPIO 26 → DIN Matrix 1 |
| H5 | Elko 1000 µF (≥ 6,3 V) | 1 | an 5 V/GND am Einspeisepunkt |
| H6 | Breadboard | 1 | nur für ESP32, Widerstand und Signalleitung |
| H7 | Kabel | – | siehe unten |

**Noch zu prüfen bzw. ggf. besorgen**

| Nr. | Teil | Anzahl | Wofür | Hinweis |
|-----|------|--------|-------|---------|
| Z1 | Verbindungsklemmen 5-fach (z. B. WAGO 221-415) | 2 | Verteiler: eine Klemme für **5 V**, eine für **GND** | An jede Klemme: Netzteil + 3 Matrizen + ESP32 = 5 Leitungen. Die Schraubklemmen des Netzteils nehmen meist nicht so viele Adern auf. |
| Z2 | Litze 0,75 mm² rot und schwarz | je ca. 2 m | Netzteil → Klemmen → Matrizen | Nicht dünner; **nicht** übers Breadboard |
| Z3 | Dupont-Steckkabel (Stecker–Stecker und Stecker–Buchse) | ca. 10 | ESP32 ↔ Breadboard ↔ Matrix 1 | |
| Z4 | JST-SM-Kabel 3-polig, passend zum **DIN**-Stecker von Matrix 1 | 1 | Signal vom Breadboard an Matrix 1 | Liegt Matrizen oft bei. Sonst die Dupont-Kabel in die Buchse des JST-Gegensteckers stecken. |
| Z5 | USB-Kabel mit **Datenleitungen** (nicht nur zum Laden) | 1 | Programmieren des ESP32 | Stecker passend zum Board (Micro-USB oder USB-C) |
| Z6 | Multimeter | 1 | Polarität und 5 V vor dem ersten Einschalten prüfen | sehr empfohlen |
| Z7 | Träger für die Matrizen (Holzleiste, Alu-Profil, Hartfaserplatte ca. 100 × 10 cm) + doppelseitiges Klebeband / Kabelbinder | 1 | die drei Matrizen bündig nebeneinander befestigen | Matrizen sind biegsam – ohne Träger knicken die Lötstellen |
| Z8 | Optional: Pegelwandler 74AHCT125 | 1 | falls die Daten mit 3,3 V nicht stabil ankommen (flackernde/falsche Pixel) | erst ohne testen |
| Z9 | Optional: Diffusor (Rauchglas-Acryl, Transparentpapier) | 1 | schöneres, weicheres Schriftbild | |

### 3.2 Anschlussliste (Punkt zu Punkt)

**Wichtig:** Die Farben der Matrix-Kabel sind je nach Hersteller unterschiedlich (oft rot = 5 V, weiß oder grün = Daten, schwarz oder weiß = GND). **Immer die Beschriftung auf der Platine prüfen** (`5V`, `DIN`/`DOUT`, `GND`).

| Nr. | Von | Nach | Leitung |
|-----|-----|------|---------|
| V1 | Netzteil **+5V** (Schraubklemme) | Klemme Z1 „5V“ | Litze rot 0,75 mm² |
| V2 | Netzteil **GND / –** (Schraubklemme) | Klemme Z1 „GND“ | Litze schwarz 0,75 mm² |
| V3 | Klemme „5V“ | Einspeisung **5V Matrix 1** (mittig) | Litze rot |
| V4 | Klemme „5V“ | Einspeisung **5V Matrix 2** (mittig) | Litze rot |
| V5 | Klemme „5V“ | Einspeisung **5V Matrix 3** (mittig) | Litze rot |
| V6 | Klemme „GND“ | Einspeisung **GND Matrix 1** | Litze schwarz |
| V7 | Klemme „GND“ | Einspeisung **GND Matrix 2** | Litze schwarz |
| V8 | Klemme „GND“ | Einspeisung **GND Matrix 3** | Litze schwarz |
| V9 | Elko **+** (langes Bein) | 5V an der Einspeisung von Matrix 1 | direkt anlöten oder mit in die Klemme |
| V10 | Elko **–** (Streifen auf dem Gehäuse) | GND an der Einspeisung von Matrix 1 | **Polung beachten!** |
| V11 | ESP32 **GPIO 26** | Breadboard, Widerstand 330 Ω (Anfang) | Dupont |
| V12 | Widerstand 330 Ω (Ende) | **DIN** Matrix 1 (JST, Datenader) | Dupont / JST-Kabel |
| V13 | ESP32 **GND** | Klemme „GND“ (bzw. GND-Ader des DIN-JST von Matrix 1) | Dupont / Litze – **gemeinsame Masse, Pflicht** |
| V14 | ESP32 **VIN (5V)** | Klemme „5V“ | Dupont / Litze – **beim Programmieren über USB abziehen!** |
| V15 | Matrix 1 **DOUT** (JST) | Matrix 2 **DIN** (JST) | JST-Stecker direkt verbinden |
| V16 | Matrix 2 **DOUT** (JST) | Matrix 3 **DIN** (JST) | JST-Stecker direkt verbinden |
| – | Matrix 3 **DOUT** | bleibt frei | |
| – | 5V-Ader am DIN-JST von Matrix 1 | **nicht** mit dem ESP32 verbinden, isolieren | Matrix wird über die mittige Einspeisung versorgt |

### 3.3 Aufbau Schritt für Schritt

1. **Netzteil vom Stromnetz trennen.** Alle Arbeiten nur stromlos.
2. Matrizen **gleich herum** auf den Träger legen: Bei allen dreien zeigt der Pfeil bzw. der DIN-Stecker zur selben Seite (laut Pixel-Test: **DIN rechts**, von vorne gesehen; Matrix 1 ganz rechts). Bündig aneinanderstoßen lassen und befestigen.
3. Klemmen Z1 für 5V und GND setzen, Leitungen V1–V8 anschließen (Netzteil → Klemmen → mittige Einspeisungen).
4. Elko an Matrix 1 anschließen (V9, V10) – **Minus-Streifen an GND**.
5. **Phase 1 (eine Matrix):** zunächst nur Matrix 1 per V3/V6 anschließen, V15/V16 noch nicht stecken.
6. ESP32 auf das Breadboard stecken, Widerstand setzen, V11–V13 verdrahten. **V14 (VIN) noch nicht** anschließen.
7. **Prüfen mit dem Multimeter** (Netzteil eingeschaltet, ESP32 noch nicht angeschlossen): an der Einspeisung jeder Matrix ca. **5 V**, richtige Polung.
8. ESP32 per USB an den Rechner, Testprogramm `Laufschrift_Test_2026_V1` hochladen (`NUM_MATRICES 1`).
9. **Phase 3:** Netzteil aus, V15/V16 stecken, V4/V5/V7/V8 anschließen, im Programm `NUM_MATRICES 3`, erneut testen.
10. Für den Dauerbetrieb ohne Rechner: USB abziehen, dann **V14 (VIN)** anschließen – der ESP32 läuft dann aus dem Netzteil.

---

## 4. Software

| Punkt | Festlegung (Vorschlag) |
|-------|------------------------|
| Entwicklungsumgebung | Arduino IDE, **aktuellste Version** (F9) |
| Board-Paket | „esp32“ von Espressif, **aktuellste Version** (F9); Board-Auswahl: „ESP32 Dev Module“ |
| Daten-Pin | **GPIO 26** (F4, geändert von GPIO 21) |
| LED-Bibliothek | **FastLED** (wie bei den Wortuhren); LED-Typ WS2812B, Farbreihenfolge GRB |
| Matrix/Text | **Adafruit GFX Library** – bringt die fertige 5×7-Schrift mit. Die Verbindung zu FastLED und das Pixel-Mapping übernimmt eine eigene kleine Klasse `LedMatrix` in `LED_LAUFSCHRIFT.h` (keine weitere Bibliothek nötig) |
| Schrift | Standard-Schrift von Adafruit GFX (5×7 Pixel + 1 Pixel Abstand – passt genau auf 8 Zeilen) |
| Farbe | Rot (255, 0, 0) |
| Helligkeit | 30 von 255 (Startwert) |
| Stromgrenze | 5 V / 2500 mA (per Software) |
| Laufrichtung | **von rechts nach links** (F3, geändert für bessere Lesbarkeit) |
| Scroll-Geschwindigkeit | Startwert 40 ms pro Pixel-Schritt – **wird beim Testen ausprobiert** (F8) |
| Ordner-/Dateiname | `LAUFSCHRIFT/Laufschrift_2026_V1/Laufschrift_2026_V1.ino` + `LED_LAUFSCHRIFT.h` (analog zu den Wortuhren) |

---

## 5. Vorgehensplan

### Phase 0 – Klärung (siehe Abschnitt 6)
Offene Fragen beantworten, fehlendes Zubehör besorgen.

### Phase 1 – Aufbau einer einzelnen Matrix
1. **Nur Matrix 1** anschließen (5V, GND, DIN über 330 Ω an GPIO 26).
2. ESP32 per USB am Rechner, Matrix am Netzteil, GND gemeinsam.
3. Bibliotheken in der Arduino IDE installieren.

### Phase 2 – Testprogramm „Pixel-Test“ (`Laufschrift_Test_2026_V1`)

**Programm:** [`Laufschrift_Test_2026_V1/Laufschrift_Test_2026_V1.ino`](Laufschrift_Test_2026_V1/Laufschrift_Test_2026_V1.ino) – benötigt nur die Bibliothek **FastLED**.

Bedienung:
- Arduino IDE: Board **„ESP32 Dev Module“**, Port wählen, hochladen. Seriellen Monitor mit **115200 Baud** öffnen – dort steht bei jedem Test, was zu sehen sein muss.
- Daten-Pin **GPIO 26**, Helligkeit 30, Stromgrenze 2500 mA.
- `NUM_MATRICES` oben im Programm: **1** für Phase 2, **3** für Phase 3.
- Zeigt ein Test etwas anderes als erwartet, werden oben im Programm angepasst: `COLOR_ORDER` (Farben), `DATA_IN_LEFT` (LED 0 links/rechts), `FIRST_PIXEL_TOP` (LED 0 oben/unten), `SERPENTINE` (Zickzack ja/nein).

Ablauf (Endlosschleife):
1. Alle LEDs kurz in Rot, Grün, Blau (prüft Farbreihenfolge GRB und Funktion aller LEDs – bei sehr niedriger Helligkeit).
2. Ein einzelnes Pixel läuft nacheinander über alle LEDs → zeigt, wo LED 0 sitzt und wie die Zickzack-Verdrahtung verläuft.
3. Ergebnis wird hier im README dokumentiert (Mapping-Parameter).

**Testergebnis 26.12.2026 (eine Matrix, Einstellungen vorher: DIN links, LED 0 oben):**

| Test | Beobachtung | Folgerung |
|------|-------------|-----------|
| 1 Farbtest | erfolgreich | `COLOR_ORDER GRB` stimmt |
| 2 LED 0 / Reihenfolge | LED 0 unten rechts; Pixel läuft rauf, runter, rauf … | Zickzack spaltenweise, Beginn unten rechts |
| 3a Ecken | weißes „L“ unten rechts, oben rechts grün, oben links blau, unten links rot | Bild um 180° gedreht |
| 3b senkrechter Balken | läuft von rechts nach links | x gespiegelt → `DATA_IN_LEFT false` |
| 3c waagrechter Balken | läuft von unten nach oben | y gespiegelt → `FIRST_PIXEL_TOP false` |

Korrektur im Programm übernommen. **Kontrolltest mit den neuen Einstellungen erfolgreich** – alle Testbilder wie erwartet.

### Phase 3 – Alle drei Matrizen
1. Matrix 2 und 3 anhängen, jede mit eigener Stromeinspeisung.
2. Pixel-Test für alle 768 LEDs wiederholen → prüft, dass die Kette und die Anordnung (96×8) stimmen.

### Phase 4 – Laufschrift (`Laufschrift_2026_V1`)
1. Text „Dies ist ein erster Test einer Laufschrift . . . “ in Rot, von rechts nach links, Endlosschleife.
2. Helligkeit, Geschwindigkeit und Stromgrenze als Konstanten oben im Programm, damit sie leicht anzupassen sind.
3. Test, Feinabstimmung, Ergebnis ins Repository übernehmen (Commit/Push).

**Programm:** [`Laufschrift_2026_V1/`](Laufschrift_2026_V1/)

| Datei | Inhalt |
|-------|--------|
| `Laufschrift_2026_V1.ino` | alle Einstellungen (Pin, Matrizen, Helligkeit, Text, Farbe, Tempo) + `setup()`/`loop()` |
| `LED_LAUFSCHRIFT.h` | Pixel-Mapping, Klasse `LedMatrix` (Adafruit GFX → FastLED), Laufschrift-Logik |

Bibliotheken: **FastLED** und **Adafruit GFX Library** (beide über den Bibliotheksverwalter).

Einstellungen oben in der `.ino`:

| Konstante | Wert | Bedeutung |
|-----------|------|-----------|
| `DATA_PIN` | 26 | **GPIO 26** – Datenleitung zu DIN Matrix 1 |
| `NUM_MATRICES` | 3 | alle drei Matrizen (96×8 Pixel); zum Testen einer einzelnen Matrix: 1 |
| `BRIGHTNESS` | 30 | Helligkeit 0–255 |
| `LAUFTEXT` | „\*\*\* Prost Neujahr 2027 \*\*\*“ | angezeigter Text (vorher: „Dies ist ein erster Test einer Laufschrift . . . “) |
| `TEXT_COLORS` | Rot, Grün, Blau | Farbwechsel: jeder Durchlauf in der nächsten Farbe, danach wieder von vorne (bis zu 8 Farben) |
| `SCROLL_DELAY_MS` | 60 | ms pro Pixel-Schritt – **kleiner = schneller** (vorher 40, etwas langsamer gestellt) |
| `SCROLL_GAP_MS` | 500 | Pause, nachdem der Text ganz herausgelaufen ist |
| `SCROLL_RIGHT_TO_LEFT` | true | Laufrichtung von rechts nach links |
| `FIREWORKS` | true | die Sterne `*` im Text werden als explodierende Silvester-Raketen animiert (false = normale Sterne) |
| `FIREWORK_PERIOD_MS` | 1500 | Dauer einer Rakete in ms (Aufstieg, Explosion, Pause) – kleiner = häufigeres Feuerwerk |
| `START_CHECK_MS` | 3000 | beim Start 3 s „M1“, „M2“, „M3“ auf den Matrizen anzeigen (0 = aus) |

**Feuerwerk-Effekt:** An jeder Stern-Position steigt eine kleine Rakete (orange Leuchtspur) von unten auf, zerplatzt mit einem weißen Blitz, die Funken fliegen in 8 Richtungen nach außen, werden bunt, sinken ab, funkeln und verglühen. Die Sterne zünden zeitversetzt, jede neue Rakete hat eine andere Farbe. Die Animation wird alle 20 ms neu gezeichnet, unabhängig vom Scroll-Tempo.

**Startkontrolle:** Nach dem Einschalten steht von vorne gesehen links „M3“, in der Mitte „M2“ und rechts „M1“. Sitzt eine Nummer falsch oder bleibt eine Matrix dunkel, stimmen Reihenfolge oder Verkettung (DOUT → DIN) nicht.

Die Laufschrift arbeitet ohne `delay()` (nicht blockierend), damit später WLAN und Weboberfläche nebenher laufen können. Der Serielle Monitor (115200 Baud) zeigt Einstellungen, Textbreite und jeden beendeten Durchlauf.

### Phase 5 – Zeitgesteuerte Laufschrift (`Laufschrift_2027_V1`)

Kopie von `Laufschrift_2026_V1`, erweitert um WLAN, Uhrzeit per NTP und eine Anzeige je nach Uhrzeit.

**Programm:** [`Laufschrift_2027_V1/`](Laufschrift_2027_V1/)

| Datei | Inhalt |
|-------|--------|
| `Laufschrift_2027_V1.ino` | Einstellungen (WLAN, Zeit, Texte, Hardware), Zeitplan und Ablauf |
| `LED_LAUFSCHRIFT.h` | wie V1, zusätzlich Countdown-Anzeige auf der mittleren Matrix und großes Feuerwerk |
| `ZEIT_WLAN.h` | WLAN-Verbindung (mit automatischem Neuverbinden), NTP-Zeit, Testmodus |

**Zeitplan** (deutsche Zeit, Sommerzeit wird automatisch berücksichtigt):

| Uhrzeit | Anzeige |
|---------|---------|
| 02:00:00 – 18:00:59 | a) dunkel (später evtl. News-Stream) |
| 18:01:00 – 23:49:59 | b) „\*\*\* Herzlich Willkommen Brigitta und Andreas \*\*\*“ – Laufschrift mit Farbwechsel und Feuerwerk-Sternen wie V1 |
| 23:50:00 – 23:59:00 | c) Countdown im 10-Sekunden-Takt auf der **mittleren Matrix**: `10:00`, `09:50` … `01:00` (gold) |
| 23:59:01 – 23:59:59 | d) Countdown im Sekundentakt `59` … `1` auf der mittleren Matrix (die letzten 10 Sekunden rot) |
| 00:00:00 | `0` (Ende des Countdowns, 1 Sekunde) |
| 00:00:01 – 00:00:59 | e) großes Feuerwerk über alle 3 Matrizen (10 Raketen gleichzeitig, zufällige Positionen und Farben) |
| 00:01:00 – 01:59:59 | f) „\*\*\* Prost Neujahr 2027 \*\*\*“ – wie V1 |
| ohne gültige Uhrzeit | Begrüßungstext b), bis WLAN und NTP-Zeit da sind |

**WLAN:** SSID `FoehrFriends`. Das Passwort wird erst beim Aufspielen in `WIFI_PASSWORD` eingetragen – **die Datei danach nicht mit Passwort committen** (vor dem Commit wieder `""` eintragen).

**Testmodus:** Damit man nicht bis Mitternacht warten muss: `TEST_START_TIME` z. B. auf `"23:49:30"` setzen. Dann läuft ab dem Einschalten eine simulierte Uhr ab dieser Zeit (WLAN wird dafür nicht gebraucht). Für den echten Betrieb wieder `""` eintragen.

Der Serielle Monitor (115200 Baud) zeigt WLAN-Status, IP-Adresse, jeden Moduswechsel mit Uhrzeit und die Countdown-Werte.

GPIO-Belegung unverändert: **GPIO 26** = Datenleitung zu den Matrizen; WLAN braucht keine GPIOs.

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
| **F4** | Daten-Pin? | Zuerst GPIO 21, am 26.12.2026 **geändert auf GPIO 26**. |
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
- [x] Hardware-Stückliste, Anschlussliste und Aufbauanleitung erstellt (Abschnitt 3.1–3.3)
- [x] Phase 0 – alle Fragen F1–F10 geklärt (Tempo wird beim Testen ermittelt)
- [ ] Phase 1 – eine Matrix aufgebaut
- [x] Phase 2 – Pixel-Test erfolgreich (Mapping korrigiert, Kontrolltest OK)
- [ ] Phase 3 – drei Matrizen verkettet (Programm auf 3 Matrizen umgestellt, Test steht aus)
- [ ] Phase 4 – Laufschrift V1 läuft (Programm erstellt, Test mit 1 Matrix steht aus)
- [ ] Phase 5 – zeitgesteuerte Laufschrift 2027_V1 (Programm erstellt, Test steht aus)
