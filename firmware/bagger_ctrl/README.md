# bagger_ctrl: Baggersteuerung (Arduino UNO R3 + Bagger-Shield v2.2)

Proportionale Joysticksteuerung aller 4 Achsen (Ausleger, Stiel, Löffel, Drehkranz) mit A4988-Treibern, 2 Joysticks mit je 2 Achsen (JH-D202X, 5-kΩ-Potis), 1 Not-Aus und 2 Endschaltern pro Achse. Hardware und Verdrahtung: [`../../electronics/README.md`](../../electronics/README.md).

## Verhalten

* **Joystick → Geschwindigkeit.** Der Ausschlag des Sticks bestimmt die Motordrehzahl. Standard ist das ISO-Baggerschema:
  * Linker Stick (JOY1): X = Drehen, Y = Stiel.
  * Rechter Stick (JOY2): X = Löffel, Y = Ausleger.
  * Jede Achse hat eine Totzone (6 %), eine Expo-Kurve für Feinsteuerung um die Mitte und eine Rampe (U/min pro s). Mittelstellung heißt „nicht bewegen“.
* **Einschalten.** Die Motoren bleiben **aus**, bis jeder Stick 0,5 s lang in der Mitte stand. Das gilt auch nach einem Not-Aus oder einem Fehler.
* **Not-Aus** an A4: **HIGH = Fahren erlaubt**. LOW (gedrückt) schaltet die Treiber im Schritt-Interrupt innerhalb von 1 ms ab. Ein HIGH, das nicht vom Öffner kommt (ein offener Pin wegen Kabelbruch), erkennt der ADC innerhalb von etwa 0,1 s. Es zählt ebenfalls als Not-Aus.
* **Endschalter** (2 Öffner in Reihe pro Achse, ein Eingang). Die Achse stoppt **sofort**. Gesperrt wird nur die Richtung, in die sie gefahren ist, man kann also immer wegfahren. Das erreichte Ende wird für das nächste Einschalten im EEPROM gespeichert. Ein Eingang, der weit weg vom Ende offen bleibt (`releaseTurns`), wird als Kabelfehler gemeldet und sperrt die Achse in beide Richtungen. Die anderen Achsen arbeiten weiter.
* **Joystick-Kabel.** Jeder Wert wird zweimal gemessen: einmal, nachdem der Abtastkondensator des ADC auf 0 V geladen wurde, und einmal nach dem Laden auf 5 V. Ein angeschlossenes Poti liefert beide Male denselben Wert, ein offener Schleifer nicht. Werte direkt an den Grenzen (gebrochener +5-V- oder GND-Draht) sind ebenfalls Fehler. Bei einem Fehler steht alles, bis der Wert wieder plausibel ist und die Sticks in der Mitte stehen.

## Funktionsweise auf dem ATmega328P

* Ein **Timer1-Interrupt mit 20 kHz** erzeugt die Schritte. Jede Achse hat einen 16-Bit-Phasenakkumulator, und alle STEP-Pins (D2..D5 = PORTD) werden mit einem einzigen Schreibzugriff gesetzt. Maximal 10 000 Schritte/s pro Achse, die schnellste Voreinstellung braucht 5333.
* Derselbe Interrupt liest jede Millisekunde die **4 Endschalter-Eingänge** (PB2..PB4, PC5) und den **Not-Aus** (PC4) direkt aus den Port-Registern. Ein Schritt in eine gesperrte Richtung wird nie ausgegeben, auch wenn die Hauptschleife gerade beschäftigt ist. Entprellung: 2 ms zum Auslösen, 20 ms zum Freigeben.
* Die Hauptschleife bearbeitet alle 2 ms einen ADC-Slot: 4 Stick-Kanäle (je 4 Wandlungen, etwa 0,42 ms), dann die Not-Aus-Prüfung. Alle Sticks werden alle 10 ms aktualisiert.
* Speicherbedarf: 35 % RAM, 41 % Flash.

## Bauen und Hochladen (PlatformIO)

| Aufbau | |
|---|---|
| `platformio.ini` | `uno` (Arduino Uno, atmelavr) und `native` (Tests am PC) |
| `src/main.cpp` | Hauptprogramm, Zustandsautomat, EEPROM, Konsole |
| `include/config.h` | Alle Einstellungen |
| `include/axis.h` | Schritt-Interrupt, Endschalter-Logik (Schalter in Reihe), Achse mit Rampe |
| `include/adc_in.h` | Direkter ADC-Zugriff und die Kabelprüfungen |
| `test/test_logic/` | Logik-Tests am PC mit simuliertem Interrupt und einem ADC-Modell mit Abtastkondensator (Sticks, Endschalter, Einschalten auf einem Schalter, Kabelbruch an Endschalter, Not-Aus und Joystick) |

```
pio run                  # bauen
pio run -t upload        # per USB flashen
pio device monitor       # Konsole, 115200 Baud
pio test -e native       # Logik-Tests, ohne Hardware
```

## Einstellungen (`config.h`)

| Einstellung | Bedeutung |
|---|---|
| `AXIS_CFG[]` | Pro Achse: Joystick-Kanal (0–3), Stick- bzw. Motorrichtung umkehren, **Mikroschritte (müssen zu den MS-Lötbrücken passen)**, max. Drehzahl, Rampe, Übersetzung, `releaseTurns` (Kabelprüfung Endschalter) |
| `STICK_DEADBAND`, `STICK_EXPO` | Gefühl der Sticks |
| `STICK_SPAN_DEFAULT` | Ausschlag von der Mitte bis Vollausschlag in Zählwerten, gilt bis zur Kalibrierung mit `k` |
| `JOY_OPEN_DIFF`, `ESTOP_ADC_MIN` | Schwellen der Kabelprüfungen |
| `ESTOP_ENABLED` | 0 = Not-Aus ignorieren (nur für Tests auf dem Tisch!) |
| `DISABLE_WHEN_IDLE` | Treiber nach 3 s ohne Bewegung abschalten. Die Spindeln sind selbsthemmend, der Drehkranz kann sich aber verdrehen |

Voreingestellte Geschwindigkeiten: Ausleger 300 U/min, Stiel und Löffel 400 U/min, Drehkranz 30 U/min mit sanfter Rampe (er dreht den Sitz mit). Alle bei 1/4-Schritt (MS2 gebrückt).

## Erster Start (pro Achse)

1. Strombegrenzung der A4988 einstellen, auf jedem Treiber MS2 brücken und den Not-Aus anschließen (NC / C / NO).
2. Einschalten, Konsole öffnen und `i` eingeben. Erwartet: `estop=ok` mit einem ADC-Wert von etwa 1023, 4 Stick-Werte um 2048 und bei allen Endschaltern `closed free`.
3. **Stick-Bereich:** `k` eingeben und jeden Stick innerhalb von 10 s in alle Endlagen bewegen. Der gemessene Bereich wird im EEPROM gespeichert. Die Potis der JH-D202X nutzen eventuell nicht die vollen 0–5 V. Ohne diesen Schritt erreicht Vollausschlag dann womöglich nicht die volle Geschwindigkeit.
4. Jeden Endschalter von Hand drücken und mit `i` prüfen, dass die richtige Achse `OPEN` anzeigt.
5. Jede Achse mit ihrem Stick ein Stück bewegen und dann einen ihrer Endschalter drücken: Die Achse muss anhalten, in die Gegenrichtung muss sie weiter fahren.
6. Stickrichtung passt nicht → `invertStick` setzen. Motor dreht falsch herum → `invertDir` setzen. Anders als bei v1.2 ist eine vertauschte Motorrichtung nicht mehr gefährlich, weil sich das gesperrte Ende aus der tatsächlichen Bewegungsrichtung ergibt.
7. Geschwindigkeiten live mit `s<Achse> <U/min>` und Rampen mit `a<Achse> <U/min/s>` einstellen (Achse 0 = Ausleger, 1 = Stiel, 2 = Löffel, 3 = Drehkranz) und die Werte danach in `config.h` übernehmen.

## Konsolenbefehle

`h` Hilfe, `i` Status, `c` Stick-Mitten neu kalibrieren, `k` Stick-Bereich kalibrieren (10 s), `r` Fehler zurücksetzen, `z` Positionen nullen, `l3-` der Firmware mitteilen, dass Achse 3 (Drehkranz) an ihrem „−“-Ende steht (nach einem Kabelfehler, oder wenn eine Achse ohne gespeicherte Information auf ihrem Schalter startet), `s1 300` max. Drehzahl des Stiels setzen, `a3 30` Rampe des Drehkranzes setzen.
