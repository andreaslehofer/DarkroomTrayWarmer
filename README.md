# DarkroomTrayWarmer

Heizplatten für Entwicklerschalen in der Dunkelkammer, mit externer Reglerbox.

- **4 gleiche Heizplatten** 360 × 240 × 21,5 mm, wasserdicht, für den Einsatz im Waschbecken. Zwei nebeneinander tragen eine große Schale (50 × 38 cm), eine Platte trägt eine kleine Schale (36 × 29 cm).
- **Reglerbox** außerhalb des Beckens: eingebautes Netzteil, 4 Kanäle, jeder Kanal regelt eine Platte einzeln per PID. Bedienung über rundes rotes Display mit 3 Tastern und per WebUI am Handy.
- Ausgelegt für S/W (Chemie 20–26 °C) und RA-4 (Chemie ca. 35 °C, Platte 45–50 °C).

Stand: 21.12.2026. Noch nicht gebaut oder getestet.

## Heizplatte

| Teil | Ausführung |
| --- | --- |
| Deckel | Alu 3 mm, 354 × 234 mm, eloxiert, bündig im Falz der Wanne verklebt (MS-Polymer) |
| Heizfolie | JLC Polyimid 340 × 220 mm, 24 V / 70 W (ca. 8,2 Ω, 2,9 A), NTC 10k B3950, Thermoschalter KSD9700 70 °C NC in Reihe |
| Dämmung | Kautschukschaum 13 mm |
| Wanne | Acryl (PMMA) 360 × 240 × 19 mm, einteilig gefräst, Anschlusskammer 40 × 35 mm |
| Kabel | PUR 4 × 0,5 mm², 2,5 m, durch Ø 6,5-mm-Bohrung, in der Kammer mit 2K-PU vergossen |
| Stecker | CONEC M12 A-codiert, 4-polig |

Details, Teileliste, Bauablauf und Dichtheitsprüfung: [docs/heizplatte-bauplan.md](docs/heizplatte-bauplan.md)

| Datei | Inhalt |
| --- | --- |
| [heizplatte/cad/wanne_acryl_360x240.step](heizplatte/cad/wanne_acryl_360x240.step) | Acryl-Wanne (JLCCNC) |
| [heizplatte/cad/deckel_alu_354x234x3.step](heizplatte/cad/deckel_alu_354x234x3.step) | Alu-Deckel (JLC Sheet Metal / CNC) |
| [heizplatte/heizfolie/heizfolie_340x220.dxf](heizplatte/heizfolie/heizfolie_340x220.dxf) | Heizfolien-Kontur für JLC Flex Heater |
| [heizplatte/heizfolie/heizfolie_340x220_zeichnung.pdf](heizplatte/heizfolie/heizfolie_340x220_zeichnung.pdf) | Zeichnung (auch als PNG) |
| [heizplatte/heizfolie/order_remark.txt](heizplatte/heizfolie/order_remark.txt) | Bestellhinweis für JLC |
| [heizplatte/modell/](heizplatte/modell/) | 3D-Modelle im Browser (HTML) |

## Reglerbox

| Teil | Ausführung |
| --- | --- |
| Gehäuse | Hammond 1598FBK (Kunststoff), Alu-Montageplatte 1,5 mm am Boden |
| Netzteil | Mean Well UHP-350-24 (24 V, 350 W, lüfterlos), festes Netzkabel, Netzschalter, Sicherung |
| Steuerung | eigene Platine (JLCPCB, 2 Lagen, 160 × 70 mm) mit aufgestecktem Arduino Nano ESP32 |
| Kanäle | 4 × N-MOSFET low-side, je bis 3 A, Sicherung 4 A, NTC-Messung über ADS1115 |
| Anzeige | rundes 1,28"-TFT GC9A01, nur rote Pixel, über P-MOSFET ganz abschaltbar; 3 Taster |
| Plattenanschluss | 4 × CONEC M12 A-codiert Einbaubuchse |

Sicherheit: Sollwert bis 55 °C, einstellbare Übertemperatur-Abschaltung (Standard 58 °C), Thermoschalter 70 °C in jeder Platte, NTC offen/kurz schaltet den Kanal ab, SELV-Netzteil.

| Datei | Inhalt |
| --- | --- |
| [reglerbox/jlc/BESTELLHINWEISE.md](reglerbox/jlc/BESTELLHINWEISE.md) | JLC-Einstellungen, selbst zu lötende Teile, Klemmenbelegung |
| [reglerbox/jlc/heizbox-gerber.zip](reglerbox/jlc/heizbox-gerber.zip) | Gerber + Bohrdaten |
| [reglerbox/jlc/heizbox-BOM-JLC.csv](reglerbox/jlc/heizbox-BOM-JLC.csv), [heizbox-CPL-JLC.csv](reglerbox/jlc/heizbox-CPL-JLC.csv) | Stückliste und Bestückungsdaten (CPL mit korrigierten Drehungen) |
| [reglerbox/jlc/heizbox-schaltplan.pdf](reglerbox/jlc/heizbox-schaltplan.pdf) | Schaltplan |
| [reglerbox/jlc/kicad/](reglerbox/jlc/kicad/) | KiCad-Projekt |
| [reglerbox/mechanik/alu-montageplatte-1.5mm.step](reglerbox/mechanik/alu-montageplatte-1.5mm.step), [.dxf](reglerbox/mechanik/alu-montageplatte.dxf) | Alu-Montageplatte (nicht eloxieren) |
| [reglerbox/mechanik/bohrschablonen-1zu1.pdf](reglerbox/mechanik/bohrschablonen-1zu1.pdf) | Bohrschablonen 1:1 für Gehäuse und Deckel |
| [reglerbox/reglerbox-3d.html](reglerbox/reglerbox-3d.html) | 3D-Modell der Box im Browser |
| [reglerbox/reichelt_warenkorb.csv](reglerbox/reichelt_warenkorb.csv) | reichelt-Warenkorb (Zwischenstand; die tatsächliche Bestellung enthält zusätzlich 4 × CONEC 43-01000 + 4 × 43-00100) |

## Schnittstelle Platte ↔ Box

| M12-Pin | Ader | Funktion |
| --- | --- | --- |
| 1 | braun | +24 V Heizung |
| 2 | weiß | Rückleiter Heizung (über Thermoschalter), MOSFET nach GND |
| 3 | blau | NTC |
| 4 | schwarz | NTC / Messmasse |

Stecker nur bei ausgeschaltetem Kanal ziehen.

## Offen

- Firmware (Arduino Nano ESP32, PID, WebUI)
- rote Filterscheibe für das Display
- Kabellänge der Platten (2,5 m angenommen)
