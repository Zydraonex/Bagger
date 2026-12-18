# Bagger – 3D-gedruckter Aufsitz-Sandkastenbagger

Ein elektrisch angetriebener Baggerarm für den Sandkasten, mit Sitzbank für ein Kind. Alle Strukturteile sind in PETG gedruckt. Vier NEMA-17-Schrittmotoren treiben drei gedruckte Spindel-„Hydraulikzylinder“ und den Drehkranz an. Gesteuert wird mit zwei Joysticks über einen Arduino UNO mit eigener Shield-Platine.

![Gesamtansicht](docs/img/overview_iso.png)

![Seitenansicht](docs/img/overview_side.png)

| Eckdaten | |
|---|---|
| Ausleger (Boom) | 735 mm Bolzenabstand, 3 Druckteile |
| Stiel (Stick) | 500 mm, 2 Druckteile |
| Tieflöffel | ca. 25 × 25 × 25 cm |
| Drehbereich | ca. ±155° (Endschalter), mechanischer Anschlag bei ca. ±160° – kein Vollkreis, die Kabel bleiben heil |
| Antrieb | 4× NEMA 17 (42 × 42 × 47 mm), 3 Spindelzylinder (Gewindestange M10, 2 mm Steigung) + Drehkranz 16:120 |
| Drehkranz | gedrucktes Kugellager, 98 Stahlkugeln 6 mm auf Ø 200 mm |
| Steuerung | Arduino UNO R3 + Bagger-Shield v2.2 + 4× A4988, 2 Joysticks, Not-Aus |
| Versorgung | 12 V |
| Material | PETG, ca. 8,4 kg Filament (Schätzung, ohne Gabelstapler) |

> [!WARNING]
> **Das ist ein Spielzeug, auf dem ein Kind sitzt, und dessen Motoren erhebliche Kräfte erzeugen.** Nur unter Aufsicht eines Erwachsenen betreiben. Der Not-Aus-Taster wirkt über die Firmware. Baue zusätzlich einen Schalter oder ein Relais ein, das die 12-V-Motorversorgung **hart** trennt. Der Hauptschalter sitzt dafür hinten am linken Sitzrahmen, außer Reichweite des Kindes. Die Basis muss auf ein schweres Brett bzw. den Sandkastenrahmen geschraubt werden, sonst kippt der Bagger.

## Inhalt

- [Repository-Aufbau](#repository-aufbau)
- [Drucken](#drucken)
- [Druckteile](#druckteile)
- [Stückliste (BOM)](#stückliste-bom)
- [Zusammenbau](#zusammenbau)
- [Elektronik / Platine](#elektronik--platine)
- [Firmware](#firmware)
- [Inbetriebnahme](#inbetriebnahme)
- [Lizenz](#lizenz)

## Repository-Aufbau

| Pfad | Inhalt |
|---|---|
| `*.stl`, `*.step` | Druckteile (STL zum Slicen, STEP zum Weiterkonstruieren) |
| `arm.FCStd` | Gesamtbaugruppe (FreeCAD) |
| `hardware_bom.md` | Schraubenliste, aus dem CAD-Modell erzeugt |
| `electronics/` | KiCad-Projekt der Shield-Platine, Gerber für JLCPCB |
| `firmware/bagger_ctrl/` | PlatformIO-Firmware für den Arduino UNO |
| `docs/img/` | Bilder für diese Anleitung |

## Drucken

- **Material: PETG** für alle Teile. Die Festigkeitsrechnungen der Konstruktion gehen von PETG aus.
- **Druckbett: mindestens ca. 310 × 310 mm.** Das größte Teil (Sitzrahmen) misst 305 mm.
- Die Bilder unten zeigen die Teile so, wie sie exportiert sind. Die Zylinderstangen, Schaltstangen und Stifte liegen bereits flach in Druckorientierung, Querbohrungen senkrecht.
- **Stützmaterial:** Wo nötig, im Slicer „Stützen nur auf dem Druckbett“ wählen. Gut bewährt hat sich PLA als Stützmaterial unter PETG (PLA haftet auf dem Bett und löst sich sauber vom PETG). Bei `tt_base` ist dafür unter dem Motorkäfig ein Fenster im Flansch, durch das die Stütze für das Käfigdach auf dem Bett steht. Durch dasselbe Fenster wird später der Motor von unten eingesetzt.
- Dateien mit `_xN` im Namen enthalten **ein** Teil, das **N-mal** gedruckt wird.
- In Zylinderrohr und Zahnradnaben sind M3/M4-Gewinde direkt mitgedruckt. Die Schrauben beim ersten Mal vorsichtig eindrehen.

## Druckteile

Volumen = Volumen des Volumenkörpers (100 % gefüllt). Das tatsächliche Filamentgewicht hängt von Wandstärke und Infill ab.

#### Drehkranz (Turntable)

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/tt_base.png" width="220"> | `tt_base.stl` | Feste Basis: Flansch 300×300 mit innerem Kugellaufring und Motorkäfig. Wird auf ein schweres Brett geschraubt. | **1×** | 300 x 300 x 83 mm | 877 |
| <img src="docs/img/tt_gear_ring_120T.png" width="220"> | `tt_gear_ring_120T.stl` | Zahnkranz 120 Z (Modul 2), unterer äußerer Laufring, dreht sich mit | **1×** | 244 x 244 x 12 mm | 149 |
| <img src="docs/img/tt_race_top.png" width="220"> | `tt_race_top.stl` | Oberer äußerer Laufring | **1×** | 232 x 232 x 6 mm | 55 |
| <img src="docs/img/tt_plate.png" width="220"> | `tt_plate.stl` | Drehplatte Ø 290 / 16 mm mit massivem Bock: Ausleger-Gabel oben, Lager für den Auslegerzylinder vorne, volle Gabelbreite 74 mm bis zum Teller | **1×** | 290 x 290 x 280 mm | 2087 |
| <img src="docs/img/tt_pinion_16T.png" width="220"> | `tt_pinion_16T.stl` | Ritzel 16 Z auf der Motorwelle (1:7,5) | **1×** | 36 x 36 x 20 mm | 11 |
| <img src="docs/img/tt_gear_guard.png" width="220"> | `tt_gear_guard.stl` | Abdeckung über Ritzel und Motorkäfig | **1×** | 67 x 67 x 40 mm | 37 |
| <img src="docs/img/tt_slew_dog.png" width="220"> | `tt_slew_dog.stl` | Schaltnocken unter der Platte für die Drehendschalter | **1×** | 36 x 36 x 50 mm | 27 |

#### Ausleger (Boom)

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/boom_1_foot.png" width="220"> | `boom_1_foot.stl` | Ausleger Teil 1 (Fuß, auf der Drehplatte) | **1×** | 249 x 253 x 48 mm | 887 |
| <img src="docs/img/boom_2_mid.png" width="220"> | `boom_2_mid.stl` | Ausleger Teil 2 (Mitte) | **1×** | 264 x 261 x 48 mm | 1178 |
| <img src="docs/img/boom_3_tip.png" width="220"> | `boom_3_tip.stl` | Ausleger Teil 3 (Spitze, Gabel für den Stiel) | **1×** | 242 x 241 x 90 mm | 631 |
| <img src="docs/img/boom_spacer_T_x2.png" width="220"> | `boom_spacer_T_x2.stl` | Distanzring am Stielbolzen T | **2×** | 18 x 18 x 11 mm | 2 |

#### Stiel (Stick) und Löffelgestänge

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/stick_boom_half.png" width="220"> | `stick_boom_half.stl` | Stiel, Hälfte zum Ausleger | **1×** | 268 x 156 x 48 mm | 788 |
| <img src="docs/img/stick_bucket_half.png" width="220"> | `stick_bucket_half.stl` | Stiel, Hälfte zum Löffel | **1×** | 299 x 64 x 48 mm | 662 |
| <img src="docs/img/link_side_x2.png" width="220"> | `link_side_x2.stl` | Seitenlasche Löffelgestänge | **2×** | 102 x 136 x 8 mm | 24 |
| <img src="docs/img/link_h.png" width="220"> | `link_h.stl` | H-Lasche (Umlenkhebel) | **1×** | 102 x 127 x 48 mm | 166 |
| <img src="docs/img/link_spacer_P_x2.png" width="220"> | `link_spacer_P_x2.stl` | Distanzring am Bolzen P | **2×** | 18 x 18 x 11 mm | 2 |
| <img src="docs/img/bucket.png" width="220"> | `bucket.stl` | Tieflöffel 25 cm | **1×** | 248 x 240 x 267 mm | 811 |
| <img src="docs/img/pin_collar_x22.png" width="220"> | `pin_collar_x22.stl` | Stellring für die 10-mm-Bolzen (2 pro Bolzen) | **22×** | 22 x 22 x 8 mm | 2 |

#### Löffelzylinder (Bucket), Zahnräder 30/45 – Präfix `act_`

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/act_end_cap.png" width="220"> | `act_end_cap.stl` | Endkappe Getriebekammer | **1×** | 40 x 122 x 80 mm | 66 |
| <img src="docs/img/act_housing.png" width="220"> | `act_housing.stl` | Gehäuse: Motor, Getriebe, 2× 608ZZ, 4 Muttertaschen M4 für die Endkappe | **1×** | 73 x 122 x 80 mm | 275 |
| <img src="docs/img/act_barrel.png" width="220"> | `act_barrel.stl` | Zylinderrohr mit Schalterdeck | **1×** | 172 x 71 x 85 mm | 225 |
| <img src="docs/img/act_piston.png" width="220"> | `act_piston.stl` | Kolben (Flanschmutter, verdrehgesichert) | **1×** | 48 x 48 x 30 mm | 40 |
| <img src="docs/img/act_piston_tr10.png" width="220"> | `act_piston_tr10.stl` | **Alternative** zu Kolben + Flanschmutter: Kolben mit gedrucktem Tr10×2-Gewinde, spart Flanschmutter und 6× M4×30 + 6 Muttern (einfetten!) | (1×) | 48 x 48 x 40 mm | 65 |
| <img src="docs/img/act_rod_printed.png" width="220"> | `act_rod_printed.stl` | Kolbenstange 20 mm | **1×** | 158 x 20 x 20 mm | 30 |
| <img src="docs/img/act_rod_end.png" width="220"> | `act_rod_end.stl` | Gabelkopf | **1×** | 59 x 66 x 75 mm | 68 |
| <img src="docs/img/act_rod_pin_printed_x2.png" width="220"> | `act_rod_pin_printed_x2.stl` | Stift Stange↔Kolben | **2×** | 18 x 5 x 5 mm | 0 |
| <img src="docs/img/act_switch_dog.png" width="220"> | `act_switch_dog.stl` | Schaltnocken (verstellbar) | **1×** | 10 x 37 x 18 mm | 6 |
| <img src="docs/img/act_trip_rod_printed.png" width="220"> | `act_trip_rod_printed.stl` | Schaltstange 6 mm | **1×** | 252 x 6 x 6 mm | 7 |
| <img src="docs/img/act_gear_motor_30T.png" width="220"> | `act_gear_motor_30T.stl` | Motorzahnrad | **1×** | 48 x 48 x 16 mm | 16 |
| <img src="docs/img/act_gear_screw_45T.png" width="220"> | `act_gear_screw_45T.stl` | Spindelzahnrad | **1×** | 70 x 70 x 16 mm | 43 |

#### Stielzylinder (Stick), Zahnräder 30/45 – Präfix `act_stick_`

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/act_stick_end_cap.png" width="220"> | `act_stick_end_cap.stl` | Endkappe Getriebekammer | **1×** | 40 x 122 x 80 mm | 66 |
| <img src="docs/img/act_stick_housing.png" width="220"> | `act_stick_housing.stl` | Gehäuse: Motor, Getriebe, 2× 608ZZ, 4 Muttertaschen M4 für die Endkappe | **1×** | 73 x 122 x 80 mm | 275 |
| <img src="docs/img/act_stick_barrel.png" width="220"> | `act_stick_barrel.stl` | Zylinderrohr mit Schalterdeck | **1×** | 193 x 71 x 85 mm | 240 |
| <img src="docs/img/act_stick_piston.png" width="220"> | `act_stick_piston.stl` | Kolben (Flanschmutter, verdrehgesichert) | **1×** | 48 x 48 x 30 mm | 40 |
| <img src="docs/img/act_stick_piston_tr10.png" width="220"> | `act_stick_piston_tr10.stl` | **Alternative** zu Kolben + Flanschmutter: Kolben mit gedrucktem Tr10×2-Gewinde, spart Flanschmutter und 6× M4×30 + 6 Muttern (einfetten!) | (1×) | 48 x 48 x 40 mm | 65 |
| <img src="docs/img/act_stick_rod_printed.png" width="220"> | `act_stick_rod_printed.stl` | Kolbenstange 20 mm | **1×** | 179 x 20 x 20 mm | 35 |
| <img src="docs/img/act_stick_rod_end.png" width="220"> | `act_stick_rod_end.stl` | Gabelkopf | **1×** | 69 x 66 x 75 mm | 87 |
| <img src="docs/img/act_stick_rod_pin_printed_x2.png" width="220"> | `act_stick_rod_pin_printed_x2.stl` | Stift Stange↔Kolben | **2×** | 18 x 5 x 5 mm | 0 |
| <img src="docs/img/act_stick_switch_dog.png" width="220"> | `act_stick_switch_dog.stl` | Schaltnocken (verstellbar) | **1×** | 10 x 37 x 18 mm | 6 |
| <img src="docs/img/act_stick_trip_rod_printed.png" width="220"> | `act_stick_trip_rod_printed.stl` | Schaltstange 6 mm | **1×** | 273 x 6 x 6 mm | 8 |
| <img src="docs/img/act_stick_gear_motor_30T.png" width="220"> | `act_stick_gear_motor_30T.stl` | Motorzahnrad | **1×** | 48 x 48 x 16 mm | 16 |
| <img src="docs/img/act_stick_gear_screw_45T.png" width="220"> | `act_stick_gear_screw_45T.stl` | Spindelzahnrad | **1×** | 70 x 70 x 16 mm | 43 |

#### Auslegerzylinder (Boom), Zahnräder 20/55 = 1:2,75 – Präfix `act_boom_`

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/act_boom_end_cap.png" width="220"> | `act_boom_end_cap.stl` | Endkappe Getriebekammer | **1×** | 40 x 130 x 94 mm | 81 |
| <img src="docs/img/act_boom_housing.png" width="220"> | `act_boom_housing.stl` | Gehäuse: Motor, Getriebe, 2× 608ZZ, 4 Muttertaschen M4 für die Endkappe | **1×** | 73 x 130 x 94 mm | 318 |
| <img src="docs/img/act_boom_barrel.png" width="220"> | `act_boom_barrel.stl` | Zylinderrohr mit Schalterdeck | **1×** | 213 x 71 x 93 mm | 283 |
| <img src="docs/img/act_boom_piston.png" width="220"> | `act_boom_piston.stl` | Kolben (Flanschmutter, verdrehgesichert) | **1×** | 48 x 48 x 30 mm | 40 |
| <img src="docs/img/act_boom_piston_tr10.png" width="220"> | `act_boom_piston_tr10.stl` | **Alternative** zu Kolben + Flanschmutter: Kolben mit gedrucktem Tr10×2-Gewinde, spart Flanschmutter und 6× M4×30 + 6 Muttern (einfetten!) | (1×) | 48 x 48 x 40 mm | 65 |
| <img src="docs/img/act_boom_rod_printed.png" width="220"> | `act_boom_rod_printed.stl` | Kolbenstange 20 mm | **1×** | 199 x 20 x 20 mm | 39 |
| <img src="docs/img/act_boom_rod_end.png" width="220"> | `act_boom_rod_end.stl` | Gabelkopf | **1×** | 68 x 66 x 82 mm | 87 |
| <img src="docs/img/act_boom_rod_pin_printed_x2.png" width="220"> | `act_boom_rod_pin_printed_x2.stl` | Stift Stange↔Kolben | **2×** | 18 x 5 x 5 mm | 0 |
| <img src="docs/img/act_boom_switch_dog.png" width="220"> | `act_boom_switch_dog.stl` | Schaltnocken (verstellbar) | **1×** | 10 x 37 x 18 mm | 6 |
| <img src="docs/img/act_boom_trip_rod_printed.png" width="220"> | `act_boom_trip_rod_printed.stl` | Schaltstange 6 mm | **1×** | 293 x 6 x 6 mm | 8 |
| <img src="docs/img/act_boom_gear_motor_20T.png" width="220"> | `act_boom_gear_motor_20T.stl` | Motorzahnrad | **1×** | 33 x 33 x 16 mm | 7 |
| <img src="docs/img/act_boom_gear_screw_55T.png" width="220"> | `act_boom_gear_screw_55T.stl` | Spindelzahnrad | **1×** | 85 x 85 x 16 mm | 65 |

#### Kindersitz und Steuerkasten

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/seat_frame_L.png" width="220"> | `seat_frame_L.stl` | Seitenrahmen links (mit Loch für den Hauptschalter) | **1×** | 305 x 295 x 32 mm | 847 |
| <img src="docs/img/seat_frame_R.png" width="220"> | `seat_frame_R.stl` | Seitenrahmen rechts | **1×** | 305 x 295 x 32 mm | 851 |
| <img src="docs/img/seat_bench.png" width="220"> | `seat_bench.stl` | Sitzbank 200×170 | **1×** | 170 x 200 x 15 mm | 498 |
| <img src="docs/img/seat_footrest_L.png" width="220"> | `seat_footrest_L.stl` | Fußstütze links | **1×** | 190 x 250 x 110 mm | 643 |
| <img src="docs/img/seat_footrest_R.png" width="220"> | `seat_footrest_R.stl` | Fußstütze rechts | **1×** | 190 x 250 x 110 mm | 643 |
| <img src="docs/img/seat_box.png" width="220"> | `seat_box.stl` | Steuerkasten (UNO + Shield + Treiber) | **1×** | 86 x 175 x 120 mm | 285 |
| <img src="docs/img/seat_box_lid.png" width="220"> | `seat_box_lid.stl` | Bedienpult-Deckel: 2 Joysticks + Not-Aus | **1×** | 86 x 175 x 7 mm | 49 |

#### Optional: Gabelstapler-Anbaugerät

| Bild | Datei | Beschreibung | Anzahl | Maße (wie exportiert) | Volumen cm³ |
|---|---|---|---:|---|---:|
| <img src="docs/img/forklift_carriage.png" width="220"> | `forklift_carriage.stl` | Gabelträger | **1×** | 245 x 200 x 267 mm | 1620 |
| <img src="docs/img/forklift_connector_x2.png" width="220"> | `forklift_connector_x2.stl` | Verbinder | **2×** | 99 x 20 x 25 mm | 47 |
| <img src="docs/img/forklift_forktip_x2.png" width="220"> | `forklift_forktip_x2.stl` | Gabelzinke | **2×** | 235 x 50 x 25 mm | 204 |

## Stückliste (BOM)

Die Schraubenliste wird automatisch aus dem CAD-Modell erzeugt, siehe [`hardware_bom.md`](hardware_bom.md). Die Schraubenlängen passen zu den gedruckten Teilen.

### Schrauben, Muttern, Scheiben (ohne Gabelstapler)

| Anzahl | Teil | Norm |
|---:|---|---|
| 18 | BHCS M4x30 | Linsenkopf ISO 7380 |
| 3 | Grub M3x4 | Gewindestift ISO 4029 (DIN 916) |
| 6 | Grub M3x5 | Gewindestift ISO 4029 (DIN 916) |
| 1 | Grub M3x6 | Gewindestift ISO 4029 (DIN 916) |
| 4 | Nut M2 | Sechskantmutter DIN 934 / ISO 4032 |
| 74 | Nut M4 | Sechskantmutter DIN 934 / ISO 4032 |
| 21 | Nut M5 | Sechskantmutter DIN 934 / ISO 4032 |
| 12 | Nut M6 | Sechskantmutter DIN 934 / ISO 4032 |
| 6 | Nut M8 | Sechskantmutter DIN 934 / ISO 4032 |
| 2 | Pan M3x16 | Kreuz-Flachkopf ISO 7045 / DIN 7985 |
| 2 | Pan M4x25 | Kreuz-Flachkopf ISO 7045 / DIN 7985 |
| 12 | Pan M4x30 | Kreuz-Flachkopf ISO 7045 / DIN 7985 |
| 6 | Pan M5x20 | Kreuz-Flachkopf ISO 7045 / DIN 7985 |
| 4 | SHCS M2x14 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 8 | SHCS M3x8 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 12 | SHCS M3x10 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 4 | SHCS M3x12 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 6 | SHCS M4x8 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 18 | SHCS M4x20 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 24 | SHCS M4x35 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 8 | SHCS M5x30 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 4 | SHCS M5x35 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 3 | SHCS M5x65 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 12 | SHCS M6x45 | Zylinderkopf Innensechskant ISO 4762 (DIN 912) |
| 3 | Shim 8x12x0.5 | Passscheibe DIN 988 (nur am 608-Innenring) |
| 8 | Washer M5 | Unterlegscheibe ISO 7089 (DIN 125) |
| 8 | Wood 5x40 | Holz-/Spanplattenschraube, Flachkopf |

### Bolzen

Alle Gelenkbolzen bestehen aus **10-mm-Rundstahl**. Jeder Bolzen bekommt 2 gedruckte Stellringe `pin_collar_x22`, 2 Gewindestifte M3×6 und 2 Muttern M3.

| Bolzen | Verbindet | Länge mm |
|---|---|---:|
| O | Löffel / Stiel | 88 |
| H | Löffel / H-Lasche | 88 |
| P | Seitenlaschen / Stiel | 105 |
| J | H-Lasche / Seitenlaschen / Löffelzylinder | 105 |
| B | Löffelzylinder / Stiel | 84 |
| T | Stiel / Auslegerspitze | 108 |
| F | Auslegerfuß / Drehplatte | 92 |
| S | Stielzylinder / Ausleger | 84 |
| SC | Stielzylinder / Stielhorn | 84 |
| R | Auslegerzylinder / Ausleger | 84 |
| C | Auslegerzylinder / Drehplatte | 84 |

**Summe: 11 Bolzen, ca. 1006 mm Rundstahl, 22 Stellringe, 22 Gewindestifte M3×6, 22 Muttern M3.** Die Stellringe aufschieben, an das Teil andrücken (0,2 mm Spiel) und den Gewindestift mit Schraubensicherung festziehen. Eine kleine Fläche, die unter dem Gewindestift in den Bolzen gefeilt wird, verhindert das Wandern.

### Mechanik (Zukaufteile)

| Anzahl | Teil | Hinweis |
|---:|---|---|
| 4 | Schrittmotor NEMA 17, 42,2 × 42,2 × 47,3 mm, Befestigung M3 | 3 Zylinder + Drehkranz |
| 3 | Gewindestange M10, 400 mm, **2 mm Steigung** | ein Ende auf 8 mm abgedreht (ca. 33 mm Zapfen), davon ca. 17 mm mit M8-Gewinde (Schneideisen) |
| 3 | Flanschmutter für die Gewindestange: Flansch Ø 42 × 10, Körper Ø 25 × 15, 6 Löcher 5 mm auf Lochkreis 35 (entfällt mit `*_piston_tr10`, dann auch je 6× BHCS M4×30 + 6× Mutter M4 weniger) | |
| 6 | Kugellager 608ZZ | 2 pro Zylinder |
| 6 | Mutter M8 | 2 pro Zylinder (Lager vorspannen, Stahl auf Stahl gekontert), in der Liste oben enthalten |
| 6 | Rollenstößel-Endschalter ME-8112 (1 Öffner + 1 Schließer) | 2 pro Zylinder |
| 2 | Rollenhebel-Mikroschalter, ca. 20 × 10 × 6,4 mm (Typ KW12-3 / SS-5GL) | Endschalter Drehkranz |
| 98 | Stahlkugel 6 mm | Kugeldrehkranz |
| ~1,1 m | Rundstahl 10 mm | Gelenkbolzen, siehe oben |
| 1 | Schweres Brett / Sandkastenrahmen | Basis wird mit 8 Holzschrauben 5×40 befestigt |

### Elektronik (Zukaufteile)

| Anzahl | Teil | Hinweis |
|---:|---|---|
| 1 | Bagger-Shield v2.2 (Platine) | Gerber: `electronics/shield/fab/bagger_shield_gerbers_JLCPCB.zip` |
| 1 | Arduino UNO R3 (ATmega328P) | |
| 4 | A4988-Treibermodul (Pololu-Format) | ab ca. 1 A mit Kühlkörper |
| 4 | Schottky-Diode SS34 (oder SS24), SMA / DO-214AC | Verpolschutz je Treiber (D11–D14) |
| 1 | Diode SS14 oder M7, SMA / DO-214AC | 12 V → UNO VIN (D1) |
| 4 | Elko 47 µF 25 V SMD, 6,3 × 5,4 mm (max. 5,8 mm hoch) | **Pflicht**, unter jedem Treiber (C11–C14) |
| 1 Satz | Stiftleisten 1×10 + 1×8 + 1×8 + 1×6 (oder Stapel-Buchsenleisten) | Shield → UNO |
| 8 | Buchsenleiste 1×8, 2,54 mm | 2 pro Treiber |
| 2 | Joystick JH-D202X-R2, 2 Achsen, 5 kΩ | im Pultdeckel |
| 1 | Not-Aus-Pilztaster 16 mm, 1 Schließer + 1 Öffner | als Wechsler verdrahtet |
| 1 | Kippschalter 12 mm | Hauptschalter im linken Sitzrahmen |
| 1 | Netzteil / Akku 12 V | Strom passend zu den eingestellten Motorströmen |
| | Litze 1,5 mm² (12 V), 0,25 mm² (Motoren), 0,14 mm² (Joysticks, Schalter) | |

### Optional: Gabelstapler-Anbaugerät

8× Zylinderkopfschraube M6×45 + 8× Mutter M6. Der Gabelstapler nutzt die Bolzen O und H des Löffels.

## Zusammenbau

### 1. Drehkranz

Aufbau von unten nach oben: **Basis** (fest) → **Kugelring** → **Zahnkranz** + **oberer Laufring** + **Drehplatte** (drehen sich gemeinsam).

1. `tt_base` mit 8 Holzschrauben 5×40 auf ein schweres Brett schrauben.
2. Die beiden **Drehendschalter** an ihren Säulen neben dem Motorkäfig montieren (M2×14 von innen, Muttern außen, Langlöcher ±2,5 mm in der Höhe). Das muss **vor** dem Zahnkranz passieren. Die Kabel flach am Flansch entlang in den Schlitz der Säule legen.
3. **Motor von unten** durch das Fenster im Flansch in den Käfig schieben und mit 4× M3×8 von oben am Käfigdach festschrauben. Über die Langlöcher wird später das Zahnflankenspiel eingestellt.
4. `tt_pinion_16T` auf die Motorwelle stecken und mit dem Gewindestift M3 sichern.
5. Zahnkranz `tt_gear_ring_120T` auflegen, die 98 Kugeln einlegen, `tt_race_top` aufsetzen, `tt_plate` darauf. Alles wird mit **12× Kreuz-Flachkopf M4×30** von unten verspannt (Mutterntaschen in der Platte; die beiden hinteren liegen direkt hinter dem Bock und sind von oben frei zugänglich). Der Spalt von 0,4 mm zwischen Zahnkranz und oberem Laufring stellt die Vorspannung ein: **gleichmäßig** anziehen, bis sich der Kranz spielfrei, aber leicht dreht.
6. `tt_slew_dog` mit 2× Flachkopf M4×25 unter die Platte schrauben. Die Schalterhöhe so einstellen, dass der Nocken die Rolle ca. 2 mm eindrückt.
7. `tt_gear_guard` mit 2× Flachkopf M3×16 auf den Motorkäfig setzen.

Die Kabel laufen durch die hohle Säule und das Ø-50-Loch in der Platte nach oben.

### 2. Zylinder (3×)

Alle drei Zylinder sind gleich aufgebaut, nur Länge und Übersetzung unterscheiden sich (Präfix `act_` = Löffel, `act_stick_` = Stiel, `act_boom_` = Ausleger).

1. Die Gewindestange am hinteren Ende auf 8 mm abdrehen (ca. 33 mm Zapfen) und ein M8-Gewinde schneiden (ca. 17 mm).
2. Zwei 608ZZ ins Gehäuse. Die Schubkraft nimmt die Stufe 10 → 8 mm auf, die Zugkraft Mutter 1 (M8) über die Passscheibe 8×12×0,5 am Innenring. Mutter 1 handfest anziehen, das nimmt auch das Axialspiel aus den Lagern.
3. **Kontern, Stahl auf Stahl:** Mutter 1 von Hand bis ans Lager drehen. Mutter 1 mit einem flachen 13er-Gabelschlüssel gegenhalten und die Kontermutter direkt dagegen festziehen (ca. 8–10 Nm). Dabei auf die Stellung der Ecken achten (von hinten gesehen): Die Ecken der Kontermutter müssen **0–40° gegen den Uhrzeigersinn hinter** den Ecken von Mutter 1 stehen, also kurz bevor die Flächen fluchten. Nicht über die Flucht hinaus anziehen. Wenn das doch passiert, entweder weiterziehen bis ins nächste Fenster oder neu kontern. Tipp: vorher je eine Ecke beider Muttern mit Edding markieren.
   Danach das Spindelzahnrad von hinten aufschieben. Es hat **eine** um 40° geschwenkte Sechskanttasche über beide Muttern und hinten eine Lippe, die auf der Kontermutter liegt. Das Rad wird nicht geklemmt, die Endkappe hält es (1,5 mm Spiel). So treibt das Rad im Uhrzeigersinn (von hinten) nur die Kontermutter und gegen den Uhrzeigersinn nur Mutter 1. In beiden Richtungen drückt es die Muttern fester gegeneinander. Kontrolle: Das Rad lässt sich bei festgehaltener Stange um höchstens 40° hin und her drehen. Mittelfeste Schraubensicherung auf beiden Muttern schadet nicht.
4. Motor seitlich ans Gehäuse (4× M3, Köpfe in der Getriebekammer versenkt), Motorzahnrad mit Gewindestift M3 sichern.
5. **Endkappe:** 4 Muttern M4 (DIN 934) von oben und unten in die seitlichen Taschen des Gehäuses schieben (Schlitze in der Ober- und Unterseite, 11 mm hinter der Rückfläche). Endkappe aufsetzen und mit 4× M4×20 in die Muttern schrauben. Die Endkappe trägt die volle Zugkraft des hinteren Gabelkopfs, deshalb hält sie in Stahlmuttern und nicht in Kunststoffgewinden. Tipp: Die Mutter mit einem Inbus durch das Schraubenloch ausrichten, bevor die Schraube greift.
6. **Kolben:** 6 Muttern M4 (DIN 934) von außen in die radialen Schlitze des Kolbens stecken (15,5 mm vor der Rückfläche). Flanschmutter aufsetzen und mit 6× M4×30 (Linsenkopf) durch den Flansch in die Muttern schrauben. Beim Einfahren geht die volle Zugkraft über diese Schrauben, deshalb halten sie in Stahlmuttern und nicht in Kunststoffgewinden. Im Zylinderrohr sind die Muttern gefangen. Zwei Rippen im Zylinderrohr verhindern das Verdrehen.
   **Alternative `*_piston_tr10`:** Kolben mit gedrucktem Tr10×2-Gewinde (25 mm lang, ISO-2904-Mutterprofil + 0,3 mm radial / 0,2 mm Flankenspiel je Seite, ca. 0,4 mm Axialspiel). Ersetzt Kolben, Flanschmutter und die 6 Schrauben + Muttern; Länge und Lage sind identisch. Stehend drucken (wie exportiert). Die obere Gewindeflanke ist dabei ein 75°-Überhang und hängt etwas durch, deshalb das größere Spiel (0,1 mm war zu eng, die Spindel ließ sich nicht eindrehen). **Vorher testen:** `tr10_test_nut_f015/f020/f025/f030.stl` sind 10 mm lange Testringe mit 0,15 / 0,20 / 0,25 / 0,30 mm Flankenspiel (1 bis 4 Kerben außen), gleiche Druckeinstellungen wie für den Kolben. Passt ein anderer Ring als f020 am besten, `TR_CLR_F` in `actuator.py` entsprechend setzen und neu exportieren. Gewinde nicht nacharbeiten, sondern mit der Spindel einige Male durchdrehen und **gut fetten** (PTFE- oder Lithiumfett). PETG auf Stahl hat mehr Reibung als die Kaufmutter: gefettet ca. 80 % der Schubkraft (Wirkungsgrad ~0,25 statt ~0,31), trocken nur ~50 %. Für Löffel- und Stielzylinder reicht das. Beim Auslegerzylinder (Bedarf 612 N) wird es bei 0,3 Nm Motormoment knapp (~600 N), mit 0,45 Nm (~900 N) passt es. Dort lieber den Motorstrom etwas höher stellen oder die Kaufmutter nehmen.
7. Kolbenstange in den Kolben stecken und mit den beiden gedruckten Stiften `rod_pin_printed_x2` von außen sichern. Das Zylinderrohr hält die Stifte gefangen.
8. Gabelkopf mit einer M5-Querschraube an die Stange.
9. **Endschalter:** zwei ME-8112 auf das Deck am Zylinderrohr. Die Schaltstange sitzt in der Lasche am Gabelkopf. Eingefahren drückt die Lasche Schalter R, ausgefahren drückt der verstellbare Nocken Schalter E. Feineinstellung über Langlöcher (±3 mm) und Nockenposition.

### 3. Arm

1. **Ausleger:** `boom_1_foot`, `boom_2_mid` und `boom_3_tip` werden mit Nut und Feder gesteckt und mit M6-Schrauben verbunden.
2. **Stiel:** `stick_boom_half` und `stick_bucket_half` ebenso (Nut + Feder, 4× M6).
3. **Löffelgestänge:** 2 Seitenlaschen + H-Lasche zwischen Stiel und Löffel, Distanzringe `link_spacer_P_x2` am Bolzen P.
4. Alle Gelenke mit den 10-mm-Bolzen nach Tabelle verbinden und mit Stellringen sichern.
5. Ausleger mit Bolzen F auf die Gabel der Drehplatte, Auslegerzylinder zwischen Platte (C) und Ausleger (R), Stielzylinder zwischen Ausleger (S) und Stielhorn (SC), Löffelzylinder zwischen Stiel (B) und Gestänge (J).

> [!NOTE]
> Bekannte Grenze: Steht der Ausleger sehr tief (unter ca. −20°) und ist der Stiel ganz eingeklappt (über 120°), trifft der Löffel die Basis. Diese Stellung nicht anfahren.

### 4. Sitz und Steuerkasten

Das Kind sitzt hinter dem Ausleger mit Blick auf den Arm und sitzt **rittlings** auf der 200 mm breiten Bank, die Füße stehen auf den seitlichen Fußstützen.

1. Die Seitenrahmen `seat_frame_L/R` mit je 3× Flachkopf M5×20 auf die Drehplatte schrauben (Mutterntaschen in der Platte).
2. Sitzbank mit 2× M5 pro Seite in die Mutternschlitze der Rahmen.
3. Fußstützen mit je 4× M5 durch Flansch und Rahmen.
4. Steuerkasten mit 3× M4 pro Seite zwischen die Rahmen. Der UNO mit Shield sitzt auf 4 gedruckten Abstandshaltern (M3) am Kastenboden. USB- und Hohlstecker-Buchse sind durch die Rückwand erreichbar, die Kabel kommen durch 2 Löcher im Boden.
5. Joysticks von unten in den Deckel (Loch 41 mm, Andruckring mit 4× M2,5), Not-Aus (16 mm) einsetzen. Den Deckel mit 4× M3 befestigen. Die Kabel bleiben beim Abnehmen angeschlossen.
6. Hauptschalter (12 mm) hinten in den linken Rahmen.

![Bedienpult mit Joysticks und Not-Aus](docs/img/control_panel.png)

*Joysticks und Not-Aus sind in der Baugruppe nur als vereinfachte Platzhalter dargestellt.*

## Elektronik / Platine

| Oberseite | Unterseite |
|---|---|
| ![PCB oben](docs/img/pcb_top.png) | ![PCB unten](docs/img/pcb_bottom.png) |

Das **Bagger-Shield v2.2** hat genau die Größe des Arduino UNO (68,58 × 53,34 mm), 4 Lagen (In1 = durchgehende GND-Fläche). Es trägt **keine aktiven Bauteile**, nur die 4 Sockel für die A4988-Treiber, Lötpads für alle Kabel, Lötbrücken für die Mikroschritt-Einstellung und den Verpolschutz (eine Diode + ein Elko pro Treiber, Diode D1 für den UNO). Ausführliche Doku: [`electronics/README.md`](electronics/README.md).

### Bestellen

`electronics/shield/fab/bagger_shield_gerbers_JLCPCB.zip` bei JLCPCB hochladen: 4 Lagen, 1,6 mm, HASL, 1 oz Kupfer. Keine Bestückung nötig. DRC: 0 Fehler.

### Löten (in dieser Reihenfolge)

1. **C11–C14** (47 µF) und **D11–D14** (SS34) unter den Treibersockeln. Diese **vor** den Buchsenleisten löten, Ring der Diode zum `VMOT`-Pin.
2. **D1** (SS14/M7), Ring zur Beschriftung `VIN`.
3. Lötbrücke **MS2** unter jedem Treiber schließen (= 1/4-Schritt, Firmware-Standard).
4. 8 Buchsenleisten 1×8 für die Treiber.
5. Stiftleisten zum UNO (von oben gelötet, nach unten zeigend).

### Anschlüsse

| Ref | Funktion | Belegung |
|---|---|---|
| J1 | 12 V Motorversorgung, 1,5 mm² | 1 = +12 V (eckiges Pad), 2 = GND |
| J11–J14 | Motor Ausleger / Stiel / Löffel / Drehkranz | 2B 2A \| 1A 1B |
| J31, J32 | Joystick 1, Joystick 2 | 5V, X, Y, GND |
| J35 | Not-Aus (Wechsler) | 1 = **NC** (Öffner), 2 = **C**, 3 = **NO** (Schließer) |
| J21–J24 | Endschalter Ausleger / Stiel / Löffel / Drehkranz | A, A+B, B – **beide Öffner einer Achse in Reihe** |

Standardbelegung (ISO-Baggerschema): **linker Stick** X = Drehen, Y = Stiel. **Rechter Stick** X = Löffel, Y = Ausleger.

Der UNO wird immer aus den 12 V versorgt (über D1 an VIN). Keine zweite Quelle in die Hohlbuchse stecken, USB gleichzeitig ist in Ordnung. VMOT muss zwischen 7 und 12 V bleiben.

### UNO-Pinbelegung

| UNO | Funktion | | UNO | Funktion |
|---|---|---|---|---|
| D2–D5 | STEP Ausleger / Stiel / Löffel / Drehen | | D10, D11, D12, A5 | Endschalter Ausleger / Stiel / Löffel / Drehen |
| D6–D9 | DIR Ausleger / Stiel / Löffel / Drehen | | D13 | EN (alle Treiber, LOW = an) |
| A0 / A1 | Joystick 1 X / Y | | A4 | Not-Aus (HIGH = Fahren erlaubt) |
| A2 / A3 | Joystick 2 X / Y | | D0 / D1 | frei (USB-Konsole) |

## Firmware

PlatformIO-Projekt in [`firmware/bagger_ctrl/`](firmware/bagger_ctrl/README.md).

- **Joystick → Geschwindigkeit**, mit Totzone (6 %), Expo-Kurve für Feinsteuerung und Rampe.
- **Anlaufschutz:** Die Motoren bleiben aus, bis alle Sticks 0,5 s in der Mitte standen. Das gilt auch nach Not-Aus oder Fehler.
- **Not-Aus** schaltet die Treiber im Schritt-Interrupt innerhalb von 1 ms ab. Ein Kabelbruch wird über den ADC erkannt und wirkt wie Not-Aus.
- **Endschalter:** Die Achse stoppt sofort, gesperrt wird nur die Richtung, in die sie gefahren ist. Das erreichte Ende wird im EEPROM gespeichert. Ein offener Eingang weit weg vom Ende wird als Kabelbruch gemeldet.
- **Joystick-Kabelbruch** wird erkannt, dann bleibt alles stehen.
- Schritterzeugung per Timer1-Interrupt mit 20 kHz, max. 10 000 Schritte/s pro Achse.
- Standardgeschwindigkeiten: Ausleger 300 U/min, Stiel und Löffel 400 U/min, Drehen 30 U/min mit sanfter Rampe (dreht den Sitz mit).

```bash
cd firmware/bagger_ctrl
pio run                  # bauen
pio run -t upload        # per USB flashen
pio device monitor       # Konsole, 115200 Baud
pio test -e native       # Logik-Tests am PC, ohne Hardware
```

Alle Einstellungen stehen in `include/config.h` (Achsen, Richtung, Mikroschritte, Geschwindigkeit, Rampen, Totzone).

## Inbetriebnahme

1. **Strombegrenzung** an jedem A4988 mit dem Poti einstellen (Vref = I_max × 8 × R_sense, R_sense je nach Modul 0,05–0,2 Ω).
2. Einschalten, Konsole öffnen und `i` eingeben. Erwartet: `estop=ok` (ADC ca. 1023), 4 Stick-Werte um 2048, alle Endschalter `closed free`.
3. **Stick-Bereich kalibrieren:** `k` eingeben und innerhalb von 10 s jeden Stick in alle Endlagen bewegen (wird im EEPROM gespeichert).
4. Jeden Endschalter von Hand drücken und mit `i` prüfen, dass die richtige Achse `OPEN` meldet.
5. Jede Achse ein Stück bewegen und dann einen ihrer Endschalter drücken: Die Achse muss stoppen, in die Gegenrichtung muss sie weiter fahren.
6. Falsche Stickrichtung → `invertStick`, falsche Motorrichtung → `invertDir` in `config.h`.
7. Geschwindigkeiten live mit `s<Achse> <U/min>` und Rampen mit `a<Achse> <U/min/s>` testen (0 = Ausleger, 1 = Stiel, 2 = Löffel, 3 = Drehen), danach in `config.h` übernehmen.

Konsolenbefehle: `h` Hilfe, `i` Status, `c` Stick-Mitten neu kalibrieren, `k` Stick-Bereich kalibrieren, `r` Fehler zurücksetzen, `z` Positionen nullen, `l3-` Achse 3 steht am „−“-Ende.

## Lizenz

© 2026 Timo Klein

| Teil | Lizenz |
|---|---|
| Konstruktion (STL, STEP, FCStd), Platine (KiCad, Gerber), Bilder, Dokumentation | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/deed.de) – siehe [`LICENSE`](LICENSE) |
| Firmware (`firmware/`) | [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0) – siehe [`firmware/LICENSE`](firmware/LICENSE) |

Du darfst das Projekt nachbauen, verändern und weitergeben, **aber nicht kommerziell nutzen**. Dazu gehört auch, dass du keine gedruckten Teile, Bausätze, Platinen oder fertigen Bagger verkaufen darfst. Bei jeder Weitergabe musst du den Urheber nennen, zum Beispiel so:

> Bagger von Timo Klein, CC BY-NC 4.0, mit Link auf dieses Projekt

Bei geänderten Versionen musst du angeben, dass sie verändert wurden. Für eine kommerzielle Nutzung frag bitte beim Autor nach.

**Kontakt:** [info@etechnik-klein.de](mailto:info@etechnik-klein.de)

