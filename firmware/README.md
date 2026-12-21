# Firmware Reglerbox (Heizbox)

Firmware für die Reglerplatine `reglerbox/jlc` (Rev 1) mit aufgestecktem **Arduino Nano ESP32**:
4 Heizplatten 24 V / 70 W, je ein NTC 10k B3950 über ADS1115, rundes GC9A01-Display (nur Rot),
3 Taster (ab / OK / auf). Kein WLAN, keine Menüs.

## Ordner

| Ordner | Inhalt |
|---|---|
| `heizbox/` | Arduino-Sketch |
| `simulator/` | Browser-Simulator: derselbe Anzeige-, Tasten-, Regel- und Überwachungscode als WebAssembly |
| `test/` | PC-Test der Regelung und Überwachung mit Plattenmodell |

## Flashen (Arduino IDE 2)

1. Boardverwalter: **esp32 by Espressif Systems** ab 3.3 installieren (oder „Arduino ESP32 Boards“).
2. Board **Arduino Nano ESP32** wählen. „Pin Numbering“ ist egal, der Code funktioniert in beiden Modi.
3. `heizbox/heizbox.ino` öffnen, hochladen. Keine zusätzlichen Bibliotheken nötig.

Über USB (115200 Baud) kommen alle 5 s die Messwerte: NTC-Spannung, Temperatur, Leistung, Fehler.

## Pinbelegung (aus heizbox.kicad_pcb)

| Nano | Signal | Funktion |
|---|---|---|
| D2–D5 | HEAT1–4 | Heizkanal 1–4 über TC4427 → AO4406A, HIGH = an |
| D6 / D7 / D12 | BTN1 / BTN2 / BTN3 | Taster links = ab, Mitte = OK, rechts = auf, gegen GND |
| D8 / D9 / D10 | DISP_RST / DC / CS | Display |
| D11 / D13 | MOSI / SCK | Display-SPI |
| A1 | DISP_EN | LOW = Display-Versorgung an (AO3401A) |
| A4 / A5 | SDA / SCL | ADS1115, Adresse 0x48 |

Taster 1–3 müssen im Deckel von links nach rechts sitzen. Sonst in `config.h` die `PIN_BTN_*` tauschen.

## Bedienung

- **Anzeige:** nur eine 2×2-Tabelle mit den 4 Platten (1 2 / 3 4). Die Zieltemperatur (gilt für alle Platten)
  erscheint nur beim Ändern. In der Tabelle:
  Isttemperatur, `--` = nicht gesteckt, bei einem Fehler ein Kurzzeichen (z. B. `heiß!`, `12 h`).
- **Heizen** beginnt automatisch, sobald eine Platte gesteckt ist (Fühler misst 5 s stabil). Kein Ein/Aus,
  keine Leistungsgrenze.
- **auf / ab** ändern die Zieltemperatur sofort in der Anzeige (0,5 °C, halten = 1 °C-Schritte,
  15–55 °C). Der Wert blinkt groß mit „OK = übernehmen“; ohne OK verfällt er nach 15 s.
- **OK** übernimmt den neuen Wert. Ohne Änderung quittiert OK alle Fehler, deren Ursache weg ist.
- Display-Abschaltung ist vorerst aus (Display immer an, `displayTimeout` in `settings.h`). Mit z. B. 30 wird
  nach 30 s ohne Taste die **Display-Versorgung ganz getrennt**. Dann weckt nur **OK** das Display,
  auf/ab tun nichts. Eine nicht übernommene Änderung wird beim Abschalten verworfen.
- Fest eingestellt (in `settings.h`): Übertemperatur 58 °C, Helligkeit 4 von 10, Display immer an.
- Die Zieltemperatur wird 5 s nach der Übernahme im Flash gespeichert.

## Regelung und Sicherheit

- Messung alle 250 ms, PID jede Sekunde, Leistung je Platte bis 100 % (Kp 15 %/K, Tn 600 s, Anti-Windup).
  Geregelt wird die Temperatur am NTC der Heizfolie, nicht die Flüssigkeit.
- Zeitproportionale Ansteuerung mit 2-s-Fenster. Die Einschaltzeiten der Kanäle werden hintereinander gelegt;
  so sind nie mehr Platten gleichzeitig an, als das Netzteil trägt
  (350 W × 95 % / 70 W = 4). Bei kleinerem Netzteil wird gleichmäßig gekürzt.
- Offener Fühler = Platte nicht gesteckt: Kanal aus, kein Fehler.
- Fehler schalten den Kanal ab und bleiben, bis man mit OK quittiert (und die Ursache weg ist):
  NTC kurz, sprunghafte Werte oder 3× ab-/angesteckt in etwa einer halben Minute (Wackelkontakt),
  Übertemperatur, „heizt nicht“ (10 min ≥ 80 % Leistung und weniger als 1,5 K Anstieg), ADS1115 antwortet nicht.
- **12-h-Abschaltung:** jeder Kanal schaltet nach 12 h Heizbetrieb ab (Anzeige `12 h`). OK startet die
  12 h neu, Abstecken der Platte ebenfalls.
- Watchdog 8 s. Hängt die Regelung länger als 5 s, gehen alle Ausgänge aus. Bei jedem Neustart halten die
  100k-Pulldowns die Treiber aus. Der Thermoschalter (70 °C) in der Platte bleibt die letzte Sicherung.
- Die RGB-LED des Nano wird abgeschaltet. Die grüne Power-LED und die gelbe LED an D13 (blinkt mit dem
  Display-Takt) lassen sich per Software nicht abschalten; sie sitzen im geschlossenen Gehäuse.

## Inbetriebnahme

1. Ohne Platten einschalten: alle Kanäle zeigen `--`.
2. Zeigt das Display Blau statt Rot: `Settings::bgr` in `settings.h` umstellen. Steht das Bild schief:
   `rotation` (0–3).
3. Eine Platte stecken (heizt nach 5 s), im seriellen Monitor Temperatur prüfen
   (1,65 V am NTC entsprechen 25 °C).
4. Die PID-Werte sind aus einem geschätzten Plattenmodell. Schwingt eine Platte, `pid.kp` in `settings.h`
   verkleinern, kommt sie zu langsam, vergrößern.

## Simulator

`simulator/heizbox-simulator.html` im Browser öffnen. Tasten mit Maus, Touch oder ↓ Enter ↑.
Platten einzeln stecken/abziehen, Zeitraffer bis 300× (12 h in 2,4 min), Störungen je Kanal
(Fühler offen/kurz/lose, Heizung defekt), Netzteilgrenze und ADS1115-Ausfall zum Testen. Neu bauen: `simulator/build.sh` (braucht Emscripten).

## PC-Test

```sh
cd test
g++ -O2 -I../heizbox sim_test.cpp ../heizbox/control_core.cpp -o sim_test && ./sim_test
```

Prüft NTC-Umrechnung, Leistungsplanung (Spitzenlast nie über dem Netzteil), Stecken/Abziehen,
Fehlererkennung, 12-h-Abschaltung und das Einschwingen bei 20, 25 und 48 °C.

Schriften: GNU FreeFont (FreeSans), umgewandelt mit Adafruit-GFX `fontconvert`.
