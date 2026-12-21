# Reglerbox Platine – JLC-Bestellung

## Dateien
- `heizbox-gerber.zip` – Gerber + Bohrdaten (bei JLCPCB hochladen)
- `heizbox-BOM-JLC.csv` – Stückliste mit LCSC-Nummern (nur SMD, 56 Teile / 18 Positionen)
- `heizbox-CPL-JLC.csv` – Bestückungsdaten (Top)
- `heizbox-schaltplan.pdf`, `kicad/` – Quelldateien

## Leiterplatte
- 2 Lagen, 160 × 70 mm, 1,6 mm FR-4
- 1 oz Kupfer reicht (Plattenstrom 2,9 A über 2–2,5 mm breite Bahnen, 24-V-Schiene 4 mm + Fläche)
- HASL bleifrei oder ENIG, Lötstopp beliebig (grün ist am billigsten)
- Mindestabstand im Layout 0,15 mm, kleinste Bahn 0,2 mm, Vias 0,3 mm Bohrung – Standard bei JLC

## Bestückung (PCBA)
- nur Oberseite, inkl. THT-Teile (ggf. Standard-PCBA nötig)
- „Confirm Parts Placement" = Yes. JLC prüft die Drehung der ICs (SOIC, SOT-23, TSSOP) und korrigiert sie bei Bedarf.
- Erweiterte Teile (Extended) kosten je ca. 3 $ Rüstgebühr

## THT-Teile (von JLC mitbestückt, in BOM/CPL enthalten)
| Ref | Teil | LCSC |
|---|---|---|
| J1 | Phoenix MKDS 1,5/2-5,08 (24 V vom Netzteil, + rechts) | C480516 |
| J2–J5 | Phoenix MKDS 1,5/4-5,08 (Platte 1–4) | C5443561 |
| J6 | Wannenstecker 2×5 BH254V-10P | C492442 |
| J7, J8 | Buchsenleiste 1×15, 2,54 mm, 8,5 mm hoch (für den Nano, liegen auf den A1-Löchern) | C22373901 |

Falls JLC die THT-Teile bei „Economic" nicht anbietet, auf „Standard" umstellen. Den Arduino Nano ESP32 in der Variante **mit Stiftleisten** kaufen und aufstecken.

## Belegung
- J2–J5 von links: 1 = +24 V (braun), 2 = Rückleiter Heizung (weiß), 3 = NTC (blau), 4 = GND/NTC (schwarz) – gleich wie M12-Pin 1–4
- J6: 1 VCC Display (geschaltet), 2 GND, 3 SCK, 4 MOSI, 5 DC, 6 CS, 7 RST, 8–10 Taster 1–3 (gegen GND)
