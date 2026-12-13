# bagger_ctrl: excavator controller (Arduino UNO R3 + Bagger shield v2.2)

Proportional joystick control of all 4 axes (boom, stick, bucket, slew), with A4988 drivers, 2 two-axis joysticks (JH-D202X, 5 kOhm pots), 1 E-stop and 2 limit switches per axis. Hardware and wiring: `../../electronics/README.md`.

## Behaviour

* **Joystick to speed.** Stick deflection sets the motor speed. Default ISO excavator pattern:
  * Left stick (JOY1): X = slew, Y = stick.
  * Right stick (JOY2): X = bucket, Y = boom.
  * Each axis has a deadband (6 %), an expo curve for fine control near the centre, and a ramp (rpm/s). The centre position means "don't move".
* **Start-up.** Motors stay **off** until every stick has rested centred for 0.5 s. The same applies after an E-stop or fault.
* **E-stop** on A4: **HIGH = movement allowed**. LOW (pressed) switches the drivers off in the step interrupt within 1 ms. A HIGH that doesn't come from the NC contact (a floating pin because of a broken wire) is detected by the ADC within about 0.1 s and also counts as E-stop.
* **Limit switches** (2 NC in series per axis, one input). The axis stops **immediately**. Only the direction it was moving in is blocked, so you can always drive away. The reached end is stored in EEPROM for the next power-up. An input that stays open far from the end (`releaseTurns`) is reported as a wire fault and blocks the axis in both directions. The other axes keep working.
* **Joystick wires.** Every reading is taken twice, once after the ADC sample capacitor was charged to 0 V and once after it was charged to 5 V. A connected pot reads the same both times; an open wiper doesn't. Readings at the rails (a broken +5 V or GND wire) are also faults. On a fault, everything stops until the reading is plausible again and the sticks are centred.

## How it works on the ATmega328P

* **Timer1 interrupt at 20 kHz** generates the steps. Each axis has a 16 bit phase accumulator, and all STEP pins (D2..D5 = PORTD) are set in one write. Max 10 000 steps/s per axis; the fastest default needs 5333.
* The same interrupt reads the **4 limit inputs** (PB2..PB4, PC5) and the **E-stop** (PC4) from the port registers every 1 ms. A step into a blocked direction is never issued, even if the main loop is busy. Debounce: 2 ms to trip, 20 ms to release.
* The main loop runs one ADC slot every 2 ms: 4 stick channels (4 conversions each, about 0.42 ms), then the E-stop check. All sticks are updated every 10 ms.
* Build: 35 % RAM, 41 % flash.

## Build and upload (PlatformIO)

| Layout | |
|---|---|
| `platformio.ini` | `uno` (Arduino Uno, atmelavr) and `native` (tests on the PC) |
| `src/main.cpp` | Main program, state machine, EEPROM, console |
| `include/config.h` | All settings |
| `include/axis.h` | Step interrupt, limit logic (series switches), ramped axis |
| `include/adc_in.h` | Direct ADC access and the wire checks |
| `test/test_logic/` | Logic tests on the PC with a simulated interrupt and an ADC model with a sample capacitor (sticks, limits, power-up on a switch, broken limit/E-stop/joystick wires) |

```
pio run                  # build
pio run -t upload        # flash over USB
pio device monitor       # console, 115200 baud
pio test -e native       # logic tests, no hardware needed
```

## Settings (`config.h`)

| Setting | Meaning |
|---|---|
| `AXIS_CFG[]` | Per axis: joystick channel (0-3), stick/motor direction invert, **microsteps (must match the MS solder jumpers)**, max rpm, ramp, gear ratio, `releaseTurns` (limit wire check) |
| `STICK_DEADBAND`, `STICK_EXPO` | Feel of the sticks |
| `STICK_SPAN_DEFAULT` | Counts from centre to full deflection until you run the `k` calibration |
| `JOY_OPEN_DIFF`, `ESTOP_ADC_MIN` | Thresholds of the wire checks |
| `ESTOP_ENABLED` | 0 = ignore the E-stop (testing on the bench only) |
| `DISABLE_WHEN_IDLE` | Switch the drivers off after 3 s without motion. The lead screws self-lock; the slew may drift |

Default speeds: boom 300 rpm, stick/bucket 400 rpm, slew 30 rpm with a soft ramp (it turns the seat). All at 1/4 step (MS2 bridged).

## First start (per axis)

1. Set the A4988 current limit, bridge MS2 on every driver, and wire the E-stop (NC / C / NO).
2. Power up, open the console and type `i`. You should see `estop=ok` with an ADC value of about 1023, 4 stick values around 2048, and every limit `closed free`.
3. **Stick range:** type `k` and move every stick to all of its ends within 10 s. The measured span is stored in EEPROM. The JH-D202X pots may not swing the full 0-5 V; without this step, full deflection might not reach full speed.
4. Press each limit switch by hand and check with `i` that the right axis shows `OPEN`.
5. Move each axis a little with its stick, then press one of its limit switches: the axis must stop, and moving the stick the other way must still work.
6. Wrong stick direction for your taste: set `invertStick`. Wrong motor direction: set `invertDir`. Unlike v1.2, a swapped motor direction is no longer dangerous, because the blocked end follows from the actual direction of motion.
7. Tune speeds live with `s<axis> <rpm>` and ramps with `a<axis> <rpm/s>` (axis 0 = boom, 1 = stick, 2 = bucket, 3 = slew), then copy the values into `config.h`.

## Console commands

`h` help, `i` status, `c` re-calibrate stick centres, `k` stick range calibration (10 s), `r` reset after fault, `z` zero positions, `l3-` tell the firmware that axis 3 (slew) stands at its "-" end (after a wire fault, or when an axis starts on its switch without stored information), `s1 300` set the stick max rpm, `a3 30` set the slew ramp.
