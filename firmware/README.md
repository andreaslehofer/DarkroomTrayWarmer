# Firmware Reglerbox (Heizbox)

Firmware für die Reglerplatine `reglerbox/jlc` (Rev 1) mit aufgestecktem **Arduino Nano ESP32**:
4 Heizplatten 24 V / 70 W, je ein NTC 10k B3950 über ADS1115, rundes GC9A01-Display (nur Rot),
3 Taster (auf / ab / OK). Kein WLAN.

## Ordner

| Ordner | Inhalt |
|---|---|
| `heizbox/` | Arduino-Sketch |
| `simulator/` | Browser-Simulator: derselbe Menü-, Tasten-, Regel- und Überwachungscode als WebAssembly |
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
| D6 / D7 / D12 | BTN1 / BTN2 / BTN3 | Taster auf / ab / OK, gegen GND |
| D8 / D9 / D10 | DISP_RST / DC / CS | Display |
| D11 / D13 | MOSI / SCK | Display-SPI |
| A1 | DISP_EN | LOW = Display-Versorgung an (AO3401A) |
| A4 / A5 | SDA / SCL | ADS1115, Adresse 0x48 |

Falls die Taster in der Box anders herum sitzen: `config.h`, `PIN_BTN_*` tauschen.

## Bedienung

- **Hauptanzeige:** 4 Zeilen mit Isttemperatur, rechts Sollwert und Leistung, „aus“ oder Fehler.
  Auf/ab wählt den Kanal (Ring um die Nummer).
- **OK kurz:** Kanalmenü – Sollwert (15–55 °C, 0,5er-Schritte), Heizen an/aus, Leistungsgrenze (10–100 %),
  Fehler quittieren.
- **OK lang (0,7 s):** Einstellungen – Übertemperatur (30–65 °C, Standard 58), Helligkeit 1–10,
  Display-Abschaltung (10 s … 5 min oder nie), alle Fehler quittieren, Info. In Menüs: zurück.
- **Bearbeiten:** auf/ab ändert (halten = schnell), OK kurz speichert, OK lang bricht ab.
- Nach der eingestellten Zeit wird die **Display-Versorgung ganz getrennt**. Der erste Tastendruck weckt
  nur das Display und löst sonst nichts aus.
- Einstellungen werden 5 s nach der letzten Änderung im Flash gespeichert, auch welche Kanäle an sind.

## Regelung und Sicherheit

- Messung alle 250 ms, PID jede Sekunde (Kp 15 %/K, Tn 600 s, Anti-Windup).
  Geregelt wird die Temperatur am NTC der Heizfolie, nicht die Flüssigkeit.
- Zeitproportionale Ansteuerung mit 2-s-Fenster. Die Einschaltzeiten der Kanäle werden hintereinander gelegt;
  so sind nie mehr Platten gleichzeitig an, als das Netzteil trägt
  (350 W × 95 % / 70 W = 4). Bei kleinerem Netzteil wird gleichmäßig gekürzt.
- Fehler schalten den Kanal ab und bleiben, bis man quittiert (und die Ursache weg ist):
  NTC offen / kurz (3 Fehlmessungen in Folge oder häufige einzelne), sprunghafte Werte,
  Übertemperatur, „heizt nicht“ (10 min ≥ 80 % Leistung und weniger als 1,5 K Anstieg), ADS1115 antwortet nicht.
- Ausgeschaltete Kanäle merken sich keine Fehler, Platten also nur bei ausgeschaltetem Kanal stecken.
- Watchdog 8 s. Hängt die Regelung länger als 5 s, gehen alle Ausgänge aus. Bei jedem Neustart halten die
  100k-Pulldowns die Treiber aus. Der Thermoschalter (70 °C) in der Platte bleibt die letzte Sicherung.
- Die RGB-LED des Nano wird abgeschaltet. Die grüne Power-LED und die gelbe LED an D13 (blinkt mit dem
  Display-Takt) lassen sich per Software nicht abschalten; sie sitzen im geschlossenen Gehäuse.

## Inbetriebnahme

1. Ohne Platten einschalten: alle Kanäle „aus“, Display zeigt „--,-“.
2. Zeigt das Display Blau statt Rot: `Settings::bgr` in `settings.h` umstellen. Steht das Bild schief:
   `rotation` (0–3).
3. Eine Platte stecken, Kanal einschalten, im seriellen Monitor Temperatur prüfen
   (1,65 V am NTC entsprechen 25 °C).
4. Die PID-Werte sind aus einem geschätzten Plattenmodell. Schwingt eine Platte, `pid.kp` in `settings.h`
   verkleinern, kommt sie zu langsam, vergrößern.

## Simulator

`simulator/heizbox-simulator.html` im Browser öffnen. Tasten mit Maus, Touch oder ↑ ↓ Enter.
Zeitraffer bis 300×, Störungen je Kanal auslösbar (Fühler offen/kurz/lose, Heizung defekt, abgesteckt),
Netzteilgrenze und ADS1115-Ausfall zum Testen. Neu bauen: `simulator/build.sh` (braucht Emscripten).

## PC-Test

```sh
cd test
g++ -O2 -I../heizbox sim_test.cpp ../heizbox/control_core.cpp -o sim_test && ./sim_test
```

Prüft NTC-Umrechnung, Leistungsplanung (Spitzenlast nie über dem Netzteil), Fehlererkennung und
das Einschwingen bei 20, 25 und 48 °C.

Schriften: GNU FreeFont (FreeSans), umgewandelt mit Adafruit-GFX `fontconvert`.
