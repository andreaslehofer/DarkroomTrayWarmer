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
- Economic, nur Oberseite
- „Confirm Parts Placement" = Yes. JLC prüft die Drehung der ICs (SOIC, SOT-23, TSSOP) und korrigiert sie bei Bedarf.
- Erweiterte Teile (Extended) kosten je ca. 3 $ Rüstgebühr

## Selbst löten (THT, nicht in der BOM)
| Ref | Teil | Hinweis |
|---|---|---|
| J1 | Schraubklemme 2-polig, Raster 5,08 mm (Phoenix MKDS 1,5/2-5,08 oder kompatibel) | 24 V vom Netzteil, + rechts |
| J2–J5 | Schraubklemme 4-polig, Raster 5,08 mm (MKDS 1,5/4-5,08) | Platte 1–4: + / − / NTC / GND |
| J6 | Wannenstecker 2×5, Raster 2,54 mm | Flachband zu Display + Tastern, Pin 1 = Display-VCC |
| A1 | 2 × Buchsenleiste 1×15, Raster 2,54 mm | Arduino Nano ESP32 wird aufgesteckt |

## Belegung
- J2–J5 von links: 1 = +24 V (braun), 2 = Rückleiter Heizung (weiß), 3 = NTC (blau), 4 = GND/NTC (schwarz) – gleich wie M12-Pin 1–4
- J6: 1 VCC Display (geschaltet), 2 GND, 3 SCK, 4 MOSI, 5 DC, 6 CS, 7 RST, 8–10 Taster 1–3 (gegen GND)
