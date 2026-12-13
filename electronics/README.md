# Bagger shield v2.2 (Arduino UNO R3, 4x A4988), wires only

A 68.58 x 53.34 mm, 4-layer shield (exactly the UNO outline; In1 = solid GND plane, In2 partly a +12 V pour) for a classic **Arduino UNO R3** (ATmega328P, 5 V). It holds **no electronic parts**, only:

- the UNO headers,
- 4 sockets for A4988 Pololu-style carriers: U1 boom, U2 stick, U3 bucket, U4 slew,
- solder holes for every wire,
- solder jumpers (bare copper pads) for the microstep setting (under each driver module),
- **reverse-polarity protection**: one SMA diode + one 47 uF SMD electrolytic per driver (under the module), and diode D1 for the UNO VIN.

The parts that v1.2 had on the board are replaced by direct UNO pins and firmware checks: the 74HC165 limit shift register, the CD4051B joystick mux, the RC filters and pull-ups, and the supply protection.

## What you solder

| Ref | Function | Holes |
|---|---|---|
| J1 | Motor supply 12 V, 1.5 mm² wire | 1 = +12 V (square), 2 = GND |
| D1 | DO-214AC (SMA) diode, e.g. SS14 / M7: VMOT -> UNO VIN | band towards `VIN` |
| D11..D14 | DO-214AC (SMA) Schottky, **SS34 or SS24** (>= 2 A): VMOT -> driver VMOT, under each module | band towards the `VMOT` pin (top) |
| C11..C14 | 47 uF 25 V SMD electrolytic, 6.3 x 5.4 mm (max 5.8 mm tall), under each module | `+` mark |
| J11..J14 | Motor boom / stick / bucket / slew, 0.25 mm² (0.5 mm² max, 1.0 mm holes) | 2B 2A \| 1A 1B (coil 2 = holes 1+2, coil 1 = holes 3+4) |
| J31, J32 | Joystick 1, joystick 2 | 1 = +5 V (both pots), 2 = X wiper, 3 = Y wiper, 4 = GND (both pots) |
| J35 | E-stop (changeover contact) | 1 = **NC**, 2 = **C**, 3 = **NO** (1 is +5 V, 3 is GND) |
| J21..J24 | Limit switches boom / stick / bucket / slew | 1 = input, 2 = middle (both switches), 3 = GND |
| JPx1..JPx3 | Microstep solder jumpers MS1 / MS2 / MS3 per driver | bridge = HIGH |
| U1..U4 | 2x female header 1x8 per driver | |
| A1 | Male headers 1x10 + 1x8 + 1x8 + 1x6 into the UNO | |

The signal holes are on a 2.54 mm grid (1.0 mm drill), so a pin header with Dupont plugs also fits if you prefer connectors.

### Joysticks (JH-D202X-R2, 2 axes, 5 kOhm)

Each joystick has one pot per axis and one 4-hole group (`5V X Y GND`). The two pots share the supply: one outer lug of each pot goes into `5V`, the other outer lugs into `GND`, the X wiper into `X` and the Y wiper into `Y`. Two wires share the `5V` and `GND` holes: use thin wire (0.14 mm²), twist and tin both ends together, or solder the second wire onto the pad from the top. If a stick moves the wrong way, swap the two outer lugs, or set `invertStick` in the firmware.

Default mapping (ISO excavator pattern): **left stick JOY1**: X = slew, Y = stick. **Right stick JOY2**: X = bucket, Y = boom.

### E-stop (16 mm mushroom, 1NO + 1NC)

Wire it as a **changeover**: NC → hole 1 (+5 V), C → hole 2 (to A4), NO → hole 3 (GND).

- **Released:** C is connected to NC, so A4 is HIGH (+5 V) and **movement is allowed**.
- **Pressed:** C is connected to NO, so A4 is LOW (GND). The drivers are switched off within 1 ms by the step interrupt.
- **Broken wire:** there is no pull-down resistor, so a broken C or NC wire would leave A4 floating. The firmware detects this with the ADC: it empties the ADC sample capacitor to 0 V and then measures A4. Only a pin really driven by the NC contact still reads about 5 V. Anything else stops the machine as an E-stop. A broken NO wire only matters while the button is pressed, and then the floating check catches it as well.

The E-stop only switches the firmware. **For a ride-on toy, also let a contact or relay cut the 12 V motor supply**, so stopping doesn't depend on software. The main power switch hole is in the rear of the left seat frame, within the adult's reach. The UNO + shield sit in the control box under the joysticks, USB and DC jack reachable through the box rear wall.

### Limit switches

There is one input per axis, and **both NC switches of an axis are wired in series**: input → switch A → middle → switch B → GND. On the board (`A  A+B  B`), switch A goes between holes 1 and 2, switch B between holes 2 and 3: one wire of each switch shares the middle hole (twist and tin them together, or solder the second one on the pad from the top). The UNO's internal pull-up holds the input HIGH when the chain is open.

The firmware tells the two ends apart by the direction of motion. If the input opens while the axis moves "+", the "+" end was reached, and only "+" is blocked. The end that was reached is stored in EEPROM, so an axis that stands on its switch at power-up still knows which way is free. If an axis moves `releaseTurns` motor turns away from the end and the input is still open, the wire must be broken. The firmware then blocks that axis in both directions and reports a wire fault.

### Microstep jumpers

The A4988 has pull-downs, so an open jumper reads LOW. **Bridge MS2 on every driver for 1/4 step, the firmware default.**

| Bridged | none | MS1 | MS2 | MS1+MS2 | all |
|---|---|---|---|---|---|
| Step | full | 1/2 | **1/4** | 1/8 | 1/16 |

If you choose a different setting, set `microsteps` in `config.h` to match.

### Power

- The **UNO** supplies +5 V to the A4988 logic and the joystick pots (about 15 mA in total).
- The UNO always runs from the 12 V motor supply: VMOT -> D1 (DO-214AC/SMA diode, e.g. M7 or SS14, band towards VIN) -> UNO VIN pin (its regulator makes the 5 V). Every consumer has its own series diode (D1 for the UNO, D11..D14 for the drivers), so a reversed 12 V supply does nothing. Each driver's diode only carries that driver's supply current (below its set phase current), so SS34 (3 A) has plenty of margin; M7 / SS14 (1 A) only if the driver current is set to <= 0.8 A. VMOT must therefore stay at 7..12 V. Don't plug a second supply into the UNO's barrel jack; USB at the same time is fine.
- **C11..C14 are required**, not optional: the series diodes stop braking energy from the motors flowing back into the supply, so each driver's 47 uF capacitor (behind its diode) has to absorb it. Without it, VMOT at the driver spikes and kills the A4988. The diode drop (~0.4 V Schottky) slightly lowers the motor voltage.
- **Current limit:** set it with the carrier's potentiometer, typically Vref = I_max x 8 x Rsense. Rsense differs between carriers (0.05-0.2 Ohm), so check yours. Add a heatsink above about 1 A.
- The RESET pin of each driver is tied to its SLEEP pin, which the carrier pulls up. ERC therefore reports "RESET not driven" 4 times; that is expected.

## Uno pin map

| Uno | ATmega | Function | | Uno | ATmega | Function |
|---|---|---|---|---|---|---|
| D2 | PD2 | STEP boom | | D10 | PB2 | limit input boom |
| D3 | PD3 | STEP stick | | D11 | PB3 | limit input stick |
| D4 | PD4 | STEP bucket | | D12 | PB4 | limit input bucket |
| D5 | PD5 | STEP slew | | A5 | PC5 | limit input slew |
| D6 | PD6 | DIR boom | | D13 | PB5 | EN (all drivers, LOW = on) |
| D7 | PD7 | DIR stick | | A4 | PC4 | E-stop (HIGH = run) |
| D8 | PB0 | DIR bucket | | A0 / A1 | PC0 / PC1 | JOY1 X / Y |
| D9 | PB1 | DIR slew | | A2 / A3 | PC2 / PC3 | JOY2 X / Y |

D0/D1 stay free for the USB console. SDA/SCL and AREF are left open: on the UNO, SDA/SCL are the same signals as A4/A5, and the ADC uses the AVCC reference, which is the same 5 V that feeds the pots, so the readings are ratiometric.

Note on D13: while the UNO resets, the bootloader blinks the D13 LED, which briefly enables the drivers. STEP is not driven at that moment, so nothing moves in practice. A v1.2-style 10 k pull-up from EN to 5 V would prevent it, but that is a part again.

## Files

| Path | Content |
|---|---|
| `shield/bagger_shield.kicad_pro/.kicad_sch/.kicad_pcb` | KiCad 10 project: schematic, routed PCB |
| `shield/fab/bagger_shield_gerbers_JLCPCB.zip` | Gerber and drill files, upload to JLCPCB (bare PCB, no assembly) |

## Ordering at JLCPCB

Upload `bagger_shield_gerbers_JLCPCB.zip`: 4 layers, 1.6 mm, HASL. 1 oz copper is enough (the VMOT trace is 1.5 mm wide). No PCB assembly is needed.

Hand-solder:
- Arduino male headers 1x10 + 1x8 + 1x8 + 1x6 (or stacking headers), soldered from the top and pointing down into the Uno,
- 8x female header 1x8, 2.54 mm (2 per driver),
- C11..C14 (47 uF 25 V SMD 6.3x5.4) and D11..D14 (SS34) under each driver socket - solder these BEFORE the female headers,
- solder bridges: MS2 on each driver (under the module).
- D1: DO-214AC diode, cathode band towards the `VIN` label.
