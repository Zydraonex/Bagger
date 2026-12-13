# Bagger-Shield v2.2 (Arduino UNO R3, 4× A4988), nur Verdrahtung

Ein Shield mit 4 Lagen, 68,58 × 53,34 mm, also genau die Kontur des UNO (In1 = durchgehende GND-Fläche, In2 teilweise eine +12-V-Fläche), für einen klassischen **Arduino UNO R3** (ATmega328P, 5 V). Es trägt **keine aktiven Bauteile**, nur:

- die Stiftleisten zum UNO,
- 4 Sockel für A4988-Treiber im Pololu-Format: U1 Ausleger, U2 Stiel, U3 Löffel, U4 Drehkranz,
- Lötlöcher für jedes Kabel,
- Lötbrücken (offene Kupferpads) für die Mikroschritt-Einstellung, unter jedem Treibermodul,
- **Verpolschutz**: eine SMA-Diode und ein 47-µF-SMD-Elko pro Treiber (unter dem Modul) sowie Diode D1 für VIN am UNO.

Was v1.2 noch auf der Platine hatte, erledigen jetzt direkte UNO-Pins und Prüfungen in der Firmware: das Schieberegister 74HC165 für die Endschalter, den Joystick-Multiplexer CD4051B, die RC-Filter und Pull-ups und die Versorgungsschutzschaltung.

## Was gelötet wird

| Ref | Funktion | Löcher |
|---|---|---|
| J1 | Motorversorgung 12 V, Litze 1,5 mm² | 1 = +12 V (eckiges Pad), 2 = GND |
| D1 | Diode DO-214AC (SMA), z. B. SS14 / M7: VMOT → UNO VIN | Ring zu `VIN` |
| D11..D14 | Schottky DO-214AC (SMA), **SS34 oder SS24** (≥ 2 A): VMOT → VMOT des Treibers, unter jedem Modul | Ring zum `VMOT`-Pin (oben) |
| C11..C14 | SMD-Elko 47 µF 25 V, 6,3 × 5,4 mm (max. 5,8 mm hoch), unter jedem Modul | Markierung `+` |
| J11..J14 | Motor Ausleger / Stiel / Löffel / Drehkranz, 0,25 mm² (max. 0,5 mm², Löcher 1,0 mm) | 2B 2A \| 1A 1B (Spule 2 = Loch 1+2, Spule 1 = Loch 3+4) |
| J31, J32 | Joystick 1, Joystick 2 | 1 = +5 V (beide Potis), 2 = Schleifer X, 3 = Schleifer Y, 4 = GND (beide Potis) |
| J35 | Not-Aus (Wechsler) | 1 = **NC** (Öffner), 2 = **C** (Mittelkontakt), 3 = **NO** (Schließer); 1 ist +5 V, 3 ist GND |
| J21..J24 | Endschalter Ausleger / Stiel / Löffel / Drehkranz | 1 = Eingang, 2 = Mitte (beide Schalter), 3 = GND |
| JPx1..JPx3 | Mikroschritt-Lötbrücken MS1 / MS2 / MS3 pro Treiber | Brücke = HIGH |
| U1..U4 | 2 Buchsenleisten 1×8 pro Treiber | |
| A1 | Stiftleisten 1×10 + 1×8 + 1×8 + 1×6 zum UNO | |

Die Signal-Löcher liegen im 2,54-mm-Raster (Bohrung 1,0 mm). Wer lieber steckt, kann also auch Stiftleisten mit Dupont-Steckern verwenden.

### Joysticks (JH-D202X-R2, 2 Achsen, 5 kΩ)

Jeder Joystick hat ein Poti pro Achse und eine Lochgruppe mit 4 Löchern (`5V X Y GND`). Beide Potis teilen sich die Versorgung: Je ein äußerer Anschluss jedes Potis kommt an `5V`, die anderen äußeren Anschlüsse an `GND`, der X-Schleifer an `X` und der Y-Schleifer an `Y`. In den Löchern `5V` und `GND` stecken also jeweils zwei Drähte. Dafür dünne Litze (0,14 mm²) nehmen und die beiden Enden zusammen verdrillen und verzinnen, oder den zweiten Draht von oben auf das Pad löten. Bewegt sich ein Stick falsch herum, die beiden äußeren Anschlüsse tauschen oder in der Firmware `invertStick` setzen.

Standardbelegung (ISO-Baggerschema): **linker Stick JOY1**: X = Drehen, Y = Stiel. **Rechter Stick JOY2**: X = Löffel, Y = Ausleger.

### Not-Aus (16-mm-Pilztaster, 1 Schließer + 1 Öffner)

Als **Wechsler** anschließen: NC → Loch 1 (+5 V), C → Loch 2 (zu A4), NO → Loch 3 (GND).

- **Nicht gedrückt:** C ist mit NC verbunden, A4 ist HIGH (+5 V), **Fahren ist erlaubt**.
- **Gedrückt:** C ist mit NO verbunden, A4 ist LOW (GND). Der Schritt-Interrupt schaltet die Treiber innerhalb von 1 ms ab.
- **Kabelbruch:** Es gibt keinen Pull-down-Widerstand, ein gebrochener C- oder NC-Draht würde A4 also offen lassen. Die Firmware erkennt das mit dem ADC: Sie entlädt den Abtastkondensator des ADC auf 0 V und misst dann A4. Nur ein Pin, den der NC-Kontakt wirklich treibt, zeigt danach noch etwa 5 V. Alles andere stoppt die Maschine wie ein Not-Aus. Ein gebrochener NO-Draht spielt nur bei gedrücktem Taster eine Rolle, und dann greift die gleiche Prüfung.

Der Not-Aus schaltet nur über die Firmware. **Bei einem Aufsitz-Spielzeug zusätzlich mit einem Kontakt oder Relais die 12-V-Motorversorgung trennen**, damit das Anhalten nicht von der Software abhängt. Das Loch für den Hauptschalter ist hinten im linken Sitzrahmen, in Reichweite des Erwachsenen. UNO und Shield sitzen im Steuerkasten unter den Joysticks, USB- und Hohlstecker-Buchse sind durch die Rückwand des Kastens erreichbar.

### Endschalter

Es gibt einen Eingang pro Achse, und **beide Öffner einer Achse werden in Reihe geschaltet**: Eingang → Schalter A → Mitte → Schalter B → GND. Auf der Platine (`A  A+B  B`) kommt Schalter A zwischen Loch 1 und 2, Schalter B zwischen Loch 2 und 3. Je ein Draht beider Schalter teilt sich das mittlere Loch (zusammen verdrillen und verzinnen, oder den zweiten von oben auf das Pad löten). Der interne Pull-up des UNO zieht den Eingang auf HIGH, wenn die Kette offen ist.

Die Firmware unterscheidet die beiden Enden über die Bewegungsrichtung. Öffnet der Eingang, während die Achse in „+“ fährt, ist das „+“-Ende erreicht, und nur „+“ wird gesperrt. Das erreichte Ende wird im EEPROM gespeichert. Eine Achse, die beim Einschalten auf ihrem Schalter steht, weiß also trotzdem, in welche Richtung sie frei ist. Fährt eine Achse `releaseTurns` Motorumdrehungen vom Ende weg und der Eingang ist immer noch offen, muss das Kabel gebrochen sein. Die Firmware sperrt die Achse dann in beide Richtungen und meldet einen Kabelfehler.

### Mikroschritt-Lötbrücken

Der A4988 hat Pull-downs, eine offene Brücke ist also LOW. **Auf jedem Treiber MS2 brücken = 1/4-Schritt, die Voreinstellung der Firmware.**

| Gebrückt | keine | MS1 | MS2 | MS1+MS2 | alle |
|---|---|---|---|---|---|
| Schritt | Voll | 1/2 | **1/4** | 1/8 | 1/16 |

Bei einer anderen Einstellung `microsteps` in `config.h` passend setzen.

### Stromversorgung

- Der **UNO** liefert die +5 V für die Logik der A4988 und die Joystick-Potis (zusammen etwa 15 mA).
- Der UNO läuft immer aus der 12-V-Motorversorgung: VMOT → D1 (Diode DO-214AC/SMA, z. B. M7 oder SS14, Ring zu VIN) → VIN-Pin des UNO (dessen Regler erzeugt die 5 V). Jeder Verbraucher hat seine eigene Seriendiode (D1 für den UNO, D11..D14 für die Treiber), eine verpolte 12-V-Versorgung richtet also nichts an. Die Diode eines Treibers führt nur dessen Versorgungsstrom (unter dem eingestellten Phasenstrom). SS34 (3 A) hat deshalb reichlich Reserve, M7 / SS14 (1 A) nur bei einem Treiberstrom bis 0,8 A. VMOT muss deshalb zwischen 7 und 12 V bleiben. Keine zweite Versorgung in die Hohlbuchse des UNO stecken, USB gleichzeitig ist in Ordnung.
- **C11..C14 sind Pflicht**, nicht optional: Die Seriendioden verhindern, dass Bremsenergie der Motoren zurück in die Versorgung fließt. Diese Energie muss deshalb der 47-µF-Kondensator hinter der Diode jedes Treibers aufnehmen. Ohne ihn gibt es Spannungsspitzen an VMOT, die den A4988 zerstören. Der Spannungsabfall an der Diode (ca. 0,4 V bei Schottky) senkt die Motorspannung etwas.
- **Strombegrenzung:** mit dem Poti auf dem Treibermodul einstellen, üblicherweise Vref = I_max × 8 × R_sense. R_sense unterscheidet sich je nach Modul (0,05–0,2 Ω), also am eigenen Modul nachsehen. Ab etwa 1 A einen Kühlkörper aufsetzen.
- Der RESET-Pin jedes Treibers ist mit seinem SLEEP-Pin verbunden, den das Modul hochzieht. Der ERC meldet deshalb viermal „RESET not driven“. Das ist so gewollt.

## UNO-Pinbelegung

| UNO | ATmega | Funktion | | UNO | ATmega | Funktion |
|---|---|---|---|---|---|---|
| D2 | PD2 | STEP Ausleger | | D10 | PB2 | Endschalter-Eingang Ausleger |
| D3 | PD3 | STEP Stiel | | D11 | PB3 | Endschalter-Eingang Stiel |
| D4 | PD4 | STEP Löffel | | D12 | PB4 | Endschalter-Eingang Löffel |
| D5 | PD5 | STEP Drehkranz | | A5 | PC5 | Endschalter-Eingang Drehkranz |
| D6 | PD6 | DIR Ausleger | | D13 | PB5 | EN (alle Treiber, LOW = an) |
| D7 | PD7 | DIR Stiel | | A4 | PC4 | Not-Aus (HIGH = Fahren erlaubt) |
| D8 | PB0 | DIR Löffel | | A0 / A1 | PC0 / PC1 | JOY1 X / Y |
| D9 | PB1 | DIR Drehkranz | | A2 / A3 | PC2 / PC3 | JOY2 X / Y |

D0/D1 bleiben für die USB-Konsole frei. SDA/SCL und AREF bleiben offen: Beim UNO sind SDA/SCL dieselben Signale wie A4/A5, und der ADC nutzt die AVCC-Referenz, also dieselben 5 V, die auch die Potis versorgen. Die Messwerte sind damit ratiometrisch.

Hinweis zu D13: Während der UNO neu startet, lässt der Bootloader die LED an D13 blinken. Dadurch werden die Treiber kurz eingeschaltet. STEP wird in diesem Moment nicht angesteuert, in der Praxis bewegt sich also nichts. Ein 10-k-Pull-up von EN nach 5 V wie bei v1.2 würde das verhindern, wäre aber wieder ein Bauteil.

## Dateien

| Pfad | Inhalt |
|---|---|
| `shield/bagger_shield.kicad_pro/.kicad_sch/.kicad_pcb` | KiCad-10-Projekt: Schaltplan, geroutete Platine |
| `shield/fab/bagger_shield_gerbers_JLCPCB.zip` | Gerber- und Bohrdaten zum Hochladen bei JLCPCB (Leerplatine, ohne Bestückung) |

## Bestellung bei JLCPCB

`bagger_shield_gerbers_JLCPCB.zip` hochladen: 4 Lagen, 1,6 mm, HASL. 1 oz Kupfer reicht (die VMOT-Leiterbahn ist 1,5 mm breit). Eine Bestückung ist nicht nötig.

Von Hand löten:
- C11..C14 (47 µF 25 V SMD 6,3 × 5,4) und D11..D14 (SS34) unter jedem Treibersockel. Diese **vor** den Buchsenleisten löten.
- D1: Diode DO-214AC, Kathodenring zur Beschriftung `VIN`.
- Lötbrücken: MS2 auf jedem Treiber (unter dem Modul).
- 8 Buchsenleisten 1×8, 2,54 mm (2 pro Treiber).
- Arduino-Stiftleisten 1×10 + 1×8 + 1×8 + 1×6 (oder Stapel-Buchsenleisten), von oben gelötet, nach unten in den UNO zeigend.
