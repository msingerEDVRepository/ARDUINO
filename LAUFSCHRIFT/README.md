# LAUFSCHRIFT

Laufschrift auf drei in Reihe geschalteten WS2812B-LED-Matrizen (je 8×32 Pixel), gesteuert von einem ESP32.

**Ziel (Version 1):** Der fest einprogrammierte Text
`Dies ist ein erster Test einer Laufschrift . . . `
läuft in **Rot** von **links nach rechts** über alle drei Matrizen und wiederholt sich danach endlos.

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
   Laufrichtung des Textes:  ------------------------------------------------------------->
```

(Auf welcher Seite der Dateneingang (DIN) von Matrix 1 liegt, ergibt sich aus der Beschriftung der JST-Stecker – beides geht, es ändert nur eine Einstellung im Programm. Der Pixel-Test in Phase 2 bestätigt die Anordnung.)

---

## 4. Software

| Punkt | Festlegung (Vorschlag) |
|-------|------------------------|
| Entwicklungsumgebung | Arduino IDE 2.x |
| Board-Paket | „esp32“ von Espressif, Version 3.x |
| LED-Bibliothek | **FastLED** (wie bei den Wortuhren) |
| Matrix/Text | **FastLED NeoMatrix** (Marc Merlin) + **Adafruit GFX Library** – übernimmt das Pixel-Mapping über mehrere Matrizen und bringt eine fertige 5×7-Schrift mit Scroll-Unterstützung mit |
| Schrift | Standard-Schrift von Adafruit GFX (5×7 Pixel + 1 Pixel Abstand – passt genau auf 8 Zeilen) |
| Farbe | Rot (255, 0, 0) |
| Helligkeit | 30 von 255 (Startwert) |
| Stromgrenze | 5 V / 2500 mA (per Software) |
| Laufrichtung | **von links nach rechts** (F3) |
| Scroll-Geschwindigkeit | ca. 40 ms pro Pixel-Schritt (Startwert, anpassbar) |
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
1. Alle LEDs kurz in Rot, Grün, Blau (prüft Farbreihenfolge GRB und Funktion aller LEDs – bei sehr niedriger Helligkeit).
2. Ein einzelnes Pixel läuft nacheinander über alle LEDs → zeigt, wo LED 0 sitzt und wie die Zickzack-Verdrahtung verläuft.
3. Ergebnis wird hier im README dokumentiert (Mapping-Parameter).

### Phase 3 – Alle drei Matrizen
1. Matrix 2 und 3 anhängen, jede mit eigener Stromeinspeisung.
2. Pixel-Test für alle 768 LEDs wiederholen → prüft, dass die Kette und die Anordnung (96×8) stimmen.

### Phase 4 – Laufschrift (`Laufschrift_2026_V1`)
1. Text „Dies ist ein erster Test einer Laufschrift . . . “ in Rot, von links nach rechts, Endlosschleife.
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
| **F3** | Anschlüsse der Matrizen / Laufrichtung | JST-Verbindungsstecker sind **links und rechts** vorhanden, die Stromversorgung sitzt **mittig**. Die Schrift soll **von links nach rechts** laufen. |
| **F5** | Widerstand, Elko, Pegelwandler vorhanden? | **Widerstand 330 Ω** und **Elko 1000 µF** sind vorhanden. Kein Pegelwandler – es wird zunächst ohne getestet. |
| **F6** | Anschluss des Netzteils? | **Schraubklemmen**. |

> **Hinweis zur Laufrichtung (F3):** Läuft der Text von links nach rechts, erscheint am linken Rand zuerst das **Ende** des Textes; man liest also die Buchstaben in umgekehrter Reihenfolge des Erscheinens. Der Text bleibt lesbar, ist aber ungewohnter als die übliche Richtung (von rechts nach links). Die Richtung wird im Programm als Konstante angelegt und kann mit einer Änderung umgestellt werden.

### Noch offen (Vorschlag gilt, solange nichts anderes gesagt wird)

| Nr. | Frage | Vorschlag |
|-----|-------|-----------|
| **F4** | Daten-Pin **GPIO 21** in Ordnung? | GPIO 21, einheitlich mit den Wortuhren. |
| **F7** | Startwert Helligkeit 30 (von 255)? Betrieb innen / hinter Diffusor? | Helligkeit 30. |
| **F8** | Scroll-Geschwindigkeit; Text komplett herauslaufen lassen und neu beginnen? | 40 ms pro Schritt; Text läuft komplett heraus, dann kurze Lücke und Neustart. |
| **F9** | Arduino IDE 2.x und ESP32-Board-Paket installiert? Welche Version? | ESP32-Paket 3.x (wie bei den Wortuhren). |
| **F10** | Später WLAN-Weboberfläche und Umlaute? | Code wird von Anfang an so gegliedert (z. B. eigene Datei `LED_LAUFSCHRIFT.h`), dass das später leicht ergänzt werden kann. |

---

## 7. Status

- [x] Verzeichnis angelegt
- [x] Plan erstellt
- [x] Phase 0 – wesentliche Fragen geklärt (F1, F2, F3, F5, F6); F4, F7–F10 mit Vorschlagswerten
- [ ] Phase 1 – eine Matrix aufgebaut
- [ ] Phase 2 – Pixel-Test erfolgreich
- [ ] Phase 3 – drei Matrizen verkettet
- [ ] Phase 4 – Laufschrift V1 läuft
