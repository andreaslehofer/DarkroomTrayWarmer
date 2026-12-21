# Heizplatte 360 × 240 – Bauplan

Stand 21.12.2026 · Export des Bauplans

> **Hinweis:** Steckverbinder inzwischen **CONEC M12 A-codiert, 4-polig** (Kabelstecker 43-00100, Einbaubuchse 43-01000 an der Box) statt GX16-4. Pinbelegung bleibt gleich (1 braun, 2 weiß, 3 blau, 4 schwarz). Dateipfade in diesem Text beziehen sich auf `heizplatte/` im Repo.

## Kurzfassung

Vier gleiche, wasserdichte Heizplatten, 360 × 240 mm, Bauhöhe ca. **21,5 mm**. Oben eine 3-mm-Aluplatte mit aufgeklebter JLC-Heizfolie (24 V, 70 W, damit auch RA-4 mit 35 °C Chemie geht; NTC und Thermoschalter auf der Folie), darunter Dämmung, unten eine flache, aus einem Stück gefräste Wanne aus Acryl (PMMA) mit eingelassenem Deckel. Die Aluplatte wird **verklebt statt verschraubt**, weil in der Platte nichts gewartet werden muss. Ein festes PUR-Kabel 4 × 0,5 mm² geht ohne Verschraubung durch eine Bohrung hinein und ist innen vergossen. Am anderen Ende sitzt ein GX16-4-Stecker für die Reglerbox.

Änderungen gegenüber dem 3D-Modell:

- Bauhöhe 21,5 statt 18 mm: 13-mm-Dämmung (auf 12 mm gepresst) und eingelassener Deckel.
- Deckel verklebt statt von unten verschraubt. Schrauben durch 3 mm Alu wären Durchgangslöcher, also zusätzliche Leckstellen.
- PUR- statt Silikonkabel. Silikon haftet an keiner Vergussmasse, PUR schon. 60 °C hält PUR problemlos aus.

## 1. JLC-Bestellparameter Heizfolie

Bestellung unter flexheater.jlcpcb.com, Polyimid-Heizfolie (Standard-PI, bis 150 °C).

| Parameter | Wert |
| --- | --- |
| Menge | **5** (4 + 1 Reserve) |
| Material | PI (Polyimid), Standard |
| Größe | **340 × 220 mm**, Rechteck, Eckenradius R5 |
| Auslegung | **By Power: 24 V, 70 W** (ergibt ca. 8,2 Ω, 2,9 A) |
| Leistungsdichte | 0,094 W/cm², niedrig, also unkritisch für den Kleber |
| Anschlussfahnen / Lead Wire | **Yes**, in der Anschlussecke (siehe Zeichnung), Silikonlitze UL3239, **150 mm** lang, Heizung AWG 20 rot/schwarz |
| Solder NTC | **Yes**, aus der FH NTC Library: **10 kΩ, B3950, 1 %**, Gehäuse **0805** (0603 geht auch). Position: (−40 \| 0). Eigene zwei Litzen, 150 mm, galvanisch getrennt von der Heizbahn |
| Solder Thermostat Switch | **Yes**, im Bestellhinweis angeben: **KSD9700, 70 °C, Öffner (NC), selbst rückstellend, ≥ 5 A**. Position: (+40 \| 0), 80 mm neben dem NTC, in Reihe mit der Heizbahn (kein eigenes Kabel) |
| Adhesive Backing | **3M 468MP** |
| Sonst | alles Standard lassen |

Zeichnung und Bestellhinweis liegen in den Projektdateien unter heizfolie/ (DXF für JLC, PDF zum Ansehen, order\_remark.txt). Die Lagen beziehen sich auf die Bauteilseite: Die Anschlussecke liegt dort oben links und damit in der Wanne über der Anschlusskammer. Bestellhinweis (Order Remark), Kurzfassung:

> 24 V / 70 W, approx. 8.2 Ω. Please solder thermostat KSD9700, 70 °C, normally closed, auto reset, rated ≥ 5 A, in series with the heating element, near the centre. NTC 10k B3950 1 % on separate leads, galvanically isolated from the heater. Pads and lead wires (150 mm) in the connection zone at the top-left corner, see DXF. Components on the side opposite the adhesive.

Warum 70 W und 70 °C: Für S/W (20 °C) braucht die Platte 25 bis 35 °C, die Box regelt die Mehrleistung einfach weg. Für RA-4 (35 °C Chemie) muss die Platte 45 bis 50 °C haben, weil der Kunststoffboden der Schale etwa 10 K kostet, und eine offene kleine Schale verliert bei 35 °C grob 80 bis 90 W, vor allem durch Verdunstung. Mit Deckel auf der Schale reichen 70 W. Bleibt der Regler hängen und es steht keine Schale drauf, würde die Platte weit über 70 °C steigen. Der Thermoschalter öffnet bei 70 °C, die Box schaltet schon vorher bei 58 °C ab. Die Verlustwerte sind geschätzt, nicht gemessen.

Was JLC nicht bestätigt: Die Fähigkeitsseite nennt weder Werte noch Ströme für Thermoschalter, sie verlangen das Modell im Bestellhinweis. Im Angebot bitte prüfen, ob sie den KSD9700 wirklich so bestücken.

## 2. Aufbau einer Platte

Von oben nach unten:

| Schicht | Material | Dicke |
| --- | --- | --- |
| Deckel | Alu EN AW-5754 (AlMg3), eloxiert, 354 × 234 mm, Ecken R3,5, bündig im Falz der Wanne | 3 mm |
| Heizfolie | JLC PI 340 × 220, mit 3M 468MP mittig auf die Unterseite geklebt | ca. 0,3 mm |
| Dämmung | Kautschukschaum 13 mm (z. B. Armaflex, bis 105 °C), auf 12 mm gepresst, 344 × 224, mit Aussparungen für NTC, Thermoschalter (ca. 5 mm hoch) und Litzen | 12 mm |
| Wanne | Acryl, aus einem Stück gefräst, Boden 3 mm, Tasche 344 × 224 × 12,5 mm, Falz für den Deckel | 19 mm (Deckel liegt darin) |
| Füße | 6 Gummifüße selbstklebend, Ø 20 × 3 mm, in 0,5 mm tiefen Mulden (4 Ecken + 2 Mitte Langseite) | 2,5 mm sichtbar |
| **gesamt** |  | **ca. 21,5 mm** |

Anschlussecke: An der Schmalseite, wo die Litzen der Folie herauskommen, hat die Wanne eine Anschlusskammer (40 × 35 mm, durch 3-mm-Wände von der Dämmung getrennt). Dort kommt das Kabel durch die Wand, wird an die Litzen gelötet und vergossen.

Warum 5754 eloxiert: AlMg3 ist das korrosionsbeständigste gängige Blech, die Eloxalschicht schützt gegen Stopbad und Fixierer. Alkalischer Entwickler greift Alu und Eloxal trotzdem langsam an. Verschüttetes also gleich abspülen. Wer ganz sicher gehen will, legt eine dünne PP-Folie (0,3 mm) als Schutz auf, das kostet etwas Wärmeübergang.

## 3. Gehäuse und Dichtung

### Wanne

Hauptvariante: **Wanne aus einem Stück Acryl (PMMA, nicht Polycarbonat) gefräst**, bei JLCCNC zusammen mit Deckel und Heizfolie. Es gibt keine Klebenähte. Der Deckel liegt bündig in einem Falz, rundum bleibt ein 2 mm breiter Acrylrand stehen. Die STEP-Dateien liegen in den Projektdateien unter `cad/`.

| Merkmal | Maß |
| --- | --- |
| Außen | 360 × 240 × 19 mm, Ecken R6 (2 mm Rand rund um die R3,5-Ecken des Deckels) |
| Falz für den Deckel | 356 × 236 mm, 3,5 mm tief (3 mm Alu + 0,5 mm Kleber), Ecken R4 |
| Auflage für den Deckel | 6 mm breit rundum |
| Tasche für Folie und Dämmung | 344 × 224 mm, 12,5 mm tief, Ecken R3 |
| Boden | 3 mm |
| Anschlusskammer | 40 × 35 mm in einer Ecke, Wände 3 mm, 11,5 mm hoch |
| Kabelbohrung | Ø 6,5 mm durch die Schmalseite in die Kammer, Mitte 7 mm über Unterkante, außen 1 mm Fase |
| Deckel (Alu 5754) | 354 × 234 × 3 mm, Ecken R3,5, also 1 mm Fuge rundum. Das gleicht die Fertigungstoleranz der Wanne aus (ISO 2768-m erlaubt bei 356 mm ±0,5 mm). |

Alternative, falls das Fräsen zu teuer ist: eine aus Acryl-Zuschnitten geklebte Wanne (Boden 3 mm plus Randstreifen 10 mm) mit Acrifix 2R 0190.

Konstruktionsdetails:

- Unterseite: 6 Mulden Ø 20,5 mm, 0,5 mm tief, für die Gummifüße (4 Ecken bei ±155/±95 mm, 2 in der Mitte der Langseiten).
- Material im JLC-Formular: PMMA (Acrylic), klar. Falls JLC die Wahl lässt: gegossenes Acryl (GS), es bekommt weniger leicht Spannungsrisse.

### Deckel-Dichtung

Der Deckel wird mit **MS-Polymer-Kleber** (z. B. Sikaflex-521 UV oder Soudal Fix ALL) aufgeklebt. Der haftet auf Alu und Acryl und bleibt elastisch, sodass die unterschiedliche Wärmeausdehnung die Naht nicht abreißt. Danach außen rundum eine dünne Raupe in die Fuge ziehen und glätten. Zum Aushärten mit Gewichten (z. B. Bücher) 24 h beschweren.

Das heißt: Die Platte ist danach nicht mehr zu öffnen. Das ist gewollt, weil drin nur Folie, Dämmung und vergossene Lötstellen sind.

### Kabeleinführung

- **Ohne Verschraubung:** Das PUR-Kabel geht durch die 6,5-mm-Bohrung in die Anschlusskammer. Den Mantel dort leicht anschleifen und mit Isopropanol reinigen.
- In der Kammer einen Kabelbinder eng um das Kabel als Zugentlastung, dann die Litzen der Folie anlöten, jede Lötstelle mit Schrumpfschlauch.
- Die Bohrung außen kurz mit Klebeband abdichten, dann die Kammer mit **2K-PU-Vergussmasse** bis knapp unter die Wandoberkante füllen. PU haftet am PUR-Mantel und am Acryl.
- Außen als Knickschutz 20 mm Kleber-Schrumpfschlauch (Innenkleber) über das Kabel an der Austrittsstelle.

### Dichtheitsprüfung (vor dem Einsatz)

1. Platte an der Box ca. 15 min auf 40 °C heizen.
2. Sofort in kaltes Wasser legen, Kabelseite ganz unter Wasser. Beim Abkühlen entsteht innen Unterdruck: Steigen Bläschen auf oder zieht Wasser ein, ist die Naht undicht.
3. Nach 30 min herausnehmen, abtrocknen, Isolationswiderstand Heizung zu Aluplatte messen (sollte mehrere MΩ sein).

## 4. Kabel und Stecker

Abgestimmt mit dem Reglerbox-Thread:

| GX16-4 Pin | Ader | Funktion |
| --- | --- | --- |
| 1 | braun | Heizung +24 V |
| 2 | weiß | Heizung Rückleiter (über Thermoschalter) |
| 3 | blau | NTC |
| 4 | schwarz | NTC |

- Kabel: **PUR 4 × 0,5 mm²**, Außendurchmesser ca. 5,5–6 mm, Länge **2,5 m** (anpassen, je nachdem wo die Box steht). Spannungsfall bei 2,9 A und 2,5 m: ca. 0,5 V, vernachlässigbar.
- Stecker: **GX16-4 Kabelstecker** (männlich), die Buchse sitzt an der Box. Nur stecken, wenn der Kanal aus ist.
- Sicherheit: Das 24-V-Netzteil muss ein SELV-Netzteil sein (Kleinspannung mit sicherer Trennung). Die Steckdose sollte über FI/RCD laufen. Die Box steht außerhalb des Waschbeckens.

## 5. Teileliste (für 4 Platten)

| Pos | Teil | Menge | Bezug |
| --- | --- | --- | --- |
| 1 | JLC PI-Heizfolie 340 × 220, 24 V 70 W, NTC 10k B3950, KSD9700 70 °C, 3M 468MP, Litzen 150 mm | 5 | JLC Flex Heater |
| 2 | Alublech EN AW-5754, 3 mm, 354 × 234, Ecken R3,5, eloxiert (STEP deckel\_alu\_354x234x3) | 4 | Online-Zuschnitt (Alu-Händler) oder JLC CNC/Sheet Metal |
| 3 | Acryl-Wanne PMMA, einteilig gefräst (STEP wanne\_acryl\_360x240) | 4 | JLCCNC (PMMA ist dort CNC-Material), am besten als einteilige, aus dem Vollen gefräste Wanne ohne Klebenähte; sonst Online-Acrylzuschnitt mit Acrifix 2R 0190 |
| 4 | Kautschukschaum-Platte 13 mm (z. B. Armaflex), auf 344 × 224 zugeschnitten | 1 Platte reicht | Baumarkt |
| 5 | Kleber-Schrumpfschlauch 9/3 mm als Knickschutz, Kabelbinder klein | 4 (+1) | Elektronikhandel |
| 6 | PUR-Steuerleitung 4 × 0,5 mm² | 10 m (4 × 2,5 m) | Elektronikhandel |
| 7 | GX16-4 Kabelstecker männlich | 4 (+1) | Elektronikhandel; Buchsen gehören zur Box |
| 8 | 2K-PU-Vergussmasse, klein | 1 Set (ca. 100 ml) | Elektronikhandel |
| 9 | MS-Polymer-Kleber/Dichtstoff, z. B. Sikaflex-521 UV | 1 Kartusche | Baumarkt |
| 10 | Gummifüße selbstklebend, Ø 20 mm, 3 mm hoch | 24 | Baumarkt |
| 11 | Schrumpfschlauch, Lötzinn | wenig | vorhanden |

Preise habe ich nicht geprüft. Bei der Heizfolie zeigt JLC den Preis erst im Bestellformular.

## 6. Bauablauf

1. Heizfolie prüfen: Widerstand messen (8,2 Ω ± 5 %), NTC (ca. 10 kΩ bei 25 °C), Thermoschalter (Durchgang).
2. Aluplatte entfetten (Isopropanol), Folie mittig aufkleben, mit Rolle fest andrücken, 24 h ruhen lassen.
3. Dämmung zuschneiden, Aussparungen für NTC, Thermoschalter und Litzen ausschneiden.
4. Kabel durch die Bohrung in die Kammer führen, Mantel anschleifen, Kabelbinder als Zugentlastung setzen.
5. Litzen an das Kabel löten (Belegung siehe Tabelle), Schrumpfschlauch, Funktion an der Box testen.
6. Anschlusskammer mit PU vergießen, aushärten lassen.
7. Dämmung einlegen, Kleberaupe auf die Auflage im Falz, Deckel aufsetzen, beschweren, 24 h aushärten, außen nachfugen.
8. Füße in die Mulden kleben, Knickschutz aufschrumpfen, GX16-Stecker anlöten.
9. Dichtheitsprüfung wie oben.

## Offene Punkte

- Kabellänge: 2,5 m angenommen. Wie weit steht die Box vom Waschbecken weg?
- Für RA-4 einen Deckel für die Schalen vorsehen, sonst reicht die Leistung bei 35 °C knapp nicht.
- Preis der gefrästen Wanne bei JLCCNC (Angebot mit der STEP-Datei)?

Quellen: [JLC Flex Heater Fähigkeiten](https://flexheater.jlcpcb.com/de/capabilities), [JLC Bestellanleitung](https://jlcpcb.com/help/article/how-to-place-flexible-heater-order)
