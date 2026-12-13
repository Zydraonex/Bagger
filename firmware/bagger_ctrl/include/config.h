#pragma once
// ---------------------------------------------------------------------------
// Bagger controller - Arduino UNO R3 (ATmega328P, 16 MHz, 5 V) + Bagger shield v2.0
// ("wires only" shield: no parts besides the A4988 carriers).
// All settings in this file. Pin numbers match the shield, do not change them
// unless you modify the PCB.
// ---------------------------------------------------------------------------
#include <Arduino.h>

// ----- axes (order = driver slot U1..U4 on the shield) ---------------------
enum AxisId : uint8_t { AX_BOOM = 0, AX_STICK = 1, AX_BUCKET = 2, AX_SLEW = 3, AXIS_COUNT = 4 };

// ----- shield pins -----------------------------------------------------------
// STEP must stay on D2..D5 (= PORTD bits 2..5): the step interrupt sets all of them in one write.
constexpr uint8_t PIN_STEP[AXIS_COUNT]  = {2, 3, 4, 5};
constexpr uint8_t STEP_PORT_SHIFT       = 2;            // D2 = PD2
constexpr uint8_t PIN_DIR[AXIS_COUNT]   = {6, 7, 8, 9};
constexpr uint8_t PIN_EN_N              = 13;           // common, LOW = drivers on
// Limit switches: both NC switches of an axis in series to GND, internal pull-up.
// closed = LOW = ok, open (a limit reached, or a broken wire) = HIGH.
// The interrupt reads them straight from the port registers: D10/D11/D12 = PB2/PB3/PB4, A5 = PC5.
constexpr uint8_t PIN_LIMIT[AXIS_COUNT] = {10, 11, 12, A5};
// E-stop: changeover contact, NC -> +5V, NO -> GND, C -> A4 (= PC4).
// released = HIGH = movement allowed, pressed = LOW = stop. No pull resistor: the firmware
// checks with the ADC that the pin is really driven (a broken wire reads "stop").
constexpr uint8_t PIN_ESTOP             = A4;
constexpr uint8_t ESTOP_ADC_CH          = 4;            // A4
// joystick pot wipers: A0..A3 = ADC channel 0..3 (AVCC reference = the pots' supply -> ratiometric)
constexpr uint8_t JOY_CHANNELS          = 4;
#define ESTOP_ENABLED 1        // 0 = ignore the E-stop input (bench testing only!)

// ----- joystick -> axis mapping ---------------------------------------------
// Channels: 0 = JOY1 X (A0), 1 = JOY1 Y (A1), 2 = JOY2 X (A2), 3 = JOY2 Y (A3)
// Default = ISO excavator pattern:
//   left stick  (JOY1): X = slew,   Y = stick
//   right stick (JOY2): X = bucket, Y = boom
struct AxisConfig {
  const char *name;
  uint8_t adcChannel;     // 0..3
  bool invertStick;       // swap joystick direction
  bool invertDir;         // swap motor direction
  uint8_t microsteps;     // must match the MS solder jumpers of this driver (1,2,4,8,16)
  float maxRpm;           // motor rpm at full stick deflection
  float accelRpmS;        // ramp in rpm per second (up and down)
  float gearRatio;        // motor turns per lead-screw turn (display only)
  float releaseTurns;     // limit still open after this many motor turns AWAY from it -> wire fault
};

constexpr AxisConfig AXIS_CFG[AXIS_COUNT] = {
  //  name      ch  invS   invD   ustep maxRpm accel  gear  release
  {"boom",      3, false, false,   4,   300.f, 600.f, 2.75f, 3.0f},
  {"stick",     1, false, false,   4,   400.f, 800.f, 1.5f,  2.0f},
  {"bucket",    2, false, false,   4,   400.f, 800.f, 1.5f,  2.0f},
  {"slew",      0, false, false,   4,    30.f,  40.f, 7.5f,  1.0f},   // turns the seat: keep it gentle
};

constexpr uint16_t FULL_STEPS_PER_REV = 200;   // 1.8 deg motors
constexpr float LEAD_MM = 2.0f;                // lead screw pitch (display only)

// ----- joystick shaping (values scaled to 0..4095) ---------------------------------
constexpr float STICK_DEADBAND = 0.06f;     // fraction of full deflection around centre
constexpr float STICK_EXPO = 0.6f;          // 0 = linear, 1 = fully cubic (fine control near centre)
// Counts from centre to full deflection. The JH-D202X pots may not use the full 0..5 V:
// measure with the console command 'k' (stored in EEPROM), this is only the default.
constexpr uint16_t STICK_SPAN_DEFAULT = 1740;
constexpr uint16_t STICK_SPAN_MIN = 200;    // smaller measured span = calibration rejected
constexpr uint16_t CENTER_MIN = 1600;       // a centre outside this window at start-up = fault
constexpr uint16_t CENTER_MAX = 2500;

// ----- wiring checks (ADC, 10 bit counts) ---------------------------------------
// Every joystick channel is converted twice: once after the ADC sample capacitor was charged
// to GND, once after it was charged to the E-stop pin (5 V). A pot wiper reads the same both
// times; an open (floating) input follows the sample capacitor -> difference -> fault.
constexpr uint16_t JOY_OPEN_DIFF = 16;      // |a - b| above this = input not driven
constexpr uint16_t JOY_RAW_MIN = 10;        // a pot reading this close to the rails = broken
constexpr uint16_t JOY_RAW_MAX = 1013;      //   end wire (5V or GND) of the pot
constexpr uint16_t ESTOP_ADC_MIN = 900;     // released E-stop (NC -> 5V) reads ~1023 even right
                                            // after a GND conversion; a floating pin drops
constexpr uint8_t WIRE_FAULT_COUNT = 3;     // consecutive bad checks before a fault

// ----- step generation (Timer1 interrupt) --------------------------------------
// Every tick each axis adds its rate to a 16 bit phase accumulator; overflow = one step.
// The STEP pulse lasts one tick (50 us). Max rate = TICK/2 = 10000 steps/s per axis
// (400 rpm at 1/4 step needs 5333).
constexpr uint32_t STEP_TICK_HZ = 20000;
constexpr uint8_t LIMIT_READ_TICKS = 20;    // limit switches + E-stop read in the interrupt every 1 ms
constexpr uint8_t LIMIT_TRIP_READS = 2;     // open for 2 reads (2 ms) = limit reached
constexpr uint8_t LIMIT_CLEAR_READS = 20;   // closed for 20 reads (20 ms) = limit released

// ----- timing ------------------------------------------------------------------
constexpr uint32_t ADC_PERIOD_US = 2000;    // one ADC slot per period: 4 sticks + E-stop -> 10 ms
constexpr uint32_t RAMP_PERIOD_US = 2000;   // speed ramp update
constexpr uint32_t STATUS_MS = 500;         // status print interval while moving (0 = off)
constexpr uint32_t START_CENTERED_MS = 500; // sticks must rest centred this long before motors are enabled
constexpr uint32_t STICK_CAL_MS = 10000;    // 'k': move every stick to all ends within this time
constexpr bool DISABLE_WHEN_IDLE = false;   // true = de-energise drivers when nothing moves (lead screws self-lock)
constexpr uint32_t IDLE_DISABLE_MS = 3000;
constexpr long SERIAL_BAUD = 115200;
