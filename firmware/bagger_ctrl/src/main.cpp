// Bagger controller for Arduino UNO R3 (ATmega328P) + Bagger shield v2.0 ("wires only")
//
// 4 stepper axes (boom, stick, bucket, slew) driven by A4988 drivers, controlled
// proportionally by two 2-axis joysticks (JH-D202X, 5k pots) on A0..A3.
// Steps are generated in a Timer1 interrupt (20 kHz); the same interrupt reads the
// 4 limit inputs and the E-stop every 1 ms, so a busy main loop can never drive an
// axis past its end.
//
//  - stick deflection -> motor speed (deadband + expo curve), with ramps
//  - limit switches: 2 NC in series per axis; the end that was reached follows from the
//    direction of motion and only that direction is blocked (stored in EEPROM for power-up)
//  - E-stop on A4: HIGH = movement allowed. LOW (pressed) -> drivers off in the interrupt.
//    The ADC checks that HIGH really comes from the NC contact (a floating pin = stop).
//  - joystick wires are checked (open wiper / broken end wire -> fault, everything stops)
//  - at power-up and after E-stop/fault the motors stay off until all sticks rest centred
//
// Settings: config.h. Serial console: type 'h'.

#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"
#include "adc_in.h"
#include "axis.h"

// shared with the step interrupt (see axis.h)
StepState gStep[AXIS_COUNT];
LimitTrack gLim[AXIS_COUNT];
volatile uint8_t gLimitOpen = 0;
volatile int8_t gBlock[AXIS_COUNT];
volatile uint8_t gLimitWireFault = 0;
int8_t gBootBlock[AXIS_COUNT];
volatile bool gEstop = true;          // stopped until the first read
volatile bool gLimitsValid = false;

Axis axes[AXIS_COUNT];

#if defined(__AVR__)
ISR(TIMER1_COMPA_vect) { stepperTick(); }

static void startStepTimer() {        // Timer1 CTC, no prescaler
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  OCR1A = F_CPU / STEP_TICK_HZ - 1;
  TCCR1B = _BV(WGM12) | _BV(CS10);
  TIMSK1 = _BV(OCIE1A);
  interrupts();
}
#else
static void startStepTimer() {}       // host test calls stepperTick() itself
#endif

// ----- EEPROM ------------------------------------------------------------------------
struct Persist {
  uint16_t magic;
  int8_t block[AXIS_COUNT];           // end at which each axis stopped last (+1 / -1 / 0)
  uint16_t spanPos[JOY_CHANNELS];     // stick calibration: counts centre -> full deflection
  uint16_t spanNeg[JOY_CHANNELS];
};
constexpr uint16_t PERSIST_MAGIC = 0xBA20;
Persist persist;

void persistLoad() {
  EEPROM.get(0, persist);
  if (persist.magic != PERSIST_MAGIC) {
    persist.magic = PERSIST_MAGIC;
    for (auto &b : persist.block) b = 0;
    for (uint8_t c = 0; c < JOY_CHANNELS; c++) persist.spanPos[c] = persist.spanNeg[c] = STICK_SPAN_DEFAULT;
  }
  for (uint8_t i = 0; i < AXIS_COUNT; i++) gBootBlock[i] = persist.block[i];
}
void persistSave() { EEPROM.put(0, persist); }   // put() only writes bytes that changed

// ----- joystick state ---------------------------------------------------------
uint16_t raw[JOY_CHANNELS];           // latest value 0..4095
uint16_t center[JOY_CHANNELS];        // calibrated centre per channel
float stick[JOY_CHANNELS];            // shaped stick value per channel, -1..+1
uint8_t wireBad[JOY_CHANNELS];        // consecutive failed wire checks
bool joyWired[JOY_CHANNELS];
uint8_t estopBad = 0;
bool estopWireFault = false;          // released reads HIGH digitally, but the ADC says not driven
uint16_t estopAdc = 0;
uint8_t adcSlot = 0;
uint32_t lastAdcUs = 0;

// ----- stick calibration ('k') -----------------------------------------------------
bool calRunning = false;
uint32_t calStartMs = 0;
uint16_t calMin[JOY_CHANNELS], calMax[JOY_CHANNELS];

// ----- system state ---------------------------------------------------------------
enum State : uint8_t { ST_WAIT_CENTER, ST_RUN, ST_ESTOP, ST_FAULT };
State state = ST_WAIT_CENTER;
const char *faultText = "";
uint32_t centeredSinceMs = 0, lastRampUs = 0, lastStatusMs = 0, lastMotionMs = 0;
bool driversOn = false;
uint8_t reportedWireFault = 0;

// -----------------------------------------------------------------------------------
static inline bool estopActive() { return gEstop || estopWireFault; }

void setDrivers(bool on) {
  driversOn = on;
  digitalWrite(PIN_EN_N, on ? LOW : HIGH);
}

void stopAll() {
  for (auto &a : axes) a.hardStop();
}

// stick deflection -1..+1 with deadband and expo
float stickValue(uint8_t ch) {
  float c = center[ch];
  float d = float(raw[ch]) - c;
  float span = d > 0 ? persist.spanPos[ch] : persist.spanNeg[ch];
  float v = d / span;
  float mag = fabsf(v);
  if (mag < STICK_DEADBAND) return 0.f;
  mag = (mag - STICK_DEADBAND) / (1.f - STICK_DEADBAND);
  if (mag > 1.f) mag = 1.f;
  mag = STICK_EXPO * mag * mag * mag + (1.f - STICK_EXPO) * mag;
  return v < 0 ? -mag : mag;
}

bool allCentered() {
  for (uint8_t i = 0; i < AXIS_COUNT; i++)
    if (stick[AXIS_CFG[i].adcChannel] != 0.f) return false;
  return true;
}

bool allWired() {
  for (bool w : joyWired) if (!w) return false;
  return true;
}

bool calibrateCenters() {
  bool ok = true;
  for (uint8_t ch = 0; ch < JOY_CHANNELS; ch++) {
    uint32_t sum = 0;
    bool eHigh;
    for (uint8_t k = 0; k < 16; k++) sum += readStick(ch, eHigh).value;
    uint16_t c = sum / 16;
    if (c < CENTER_MIN || c > CENTER_MAX) { c = 2048; ok = false; }
    center[ch] = c;
    raw[ch] = c;
    stick[ch] = 0.f;
  }
  return ok;
}

// one ADC slot every ADC_PERIOD_US: slots 0..3 = joystick channels, slot 4 = E-stop check
void adcStep() {
  if (adcSlot < JOY_CHANNELS) {
    uint8_t ch = adcSlot;
    bool eHigh;
    StickSample s = readStick(ch, eHigh);
    if (s.wired) {
      wireBad[ch] = 0;
      joyWired[ch] = true;
      raw[ch] = s.value;
      stick[ch] = stickValue(ch);
      if (calRunning) {
        if (s.value < calMin[ch]) calMin[ch] = s.value;
        if (s.value > calMax[ch]) calMax[ch] = s.value;
      }
    } else if (++wireBad[ch] >= WIRE_FAULT_COUNT) {
      wireBad[ch] = WIRE_FAULT_COUNT;
      joyWired[ch] = false;
      stick[ch] = 0.f;
    }
  } else {
    estopAdc = readEstopAdc();
#if ESTOP_ENABLED
    // digital HIGH (released) but not driven to 5 V = broken wire. Digital LOW is handled
    // by the interrupt anyway.
    bool bad = !gEstop && estopAdc < ESTOP_ADC_MIN;
    if (!bad) estopBad = 0;
    else if (estopBad < WIRE_FAULT_COUNT) estopBad++;
    estopWireFault = estopBad >= WIRE_FAULT_COUNT;
    if (estopWireFault) digitalWrite(PIN_EN_N, HIGH);
#endif
  }
  adcSlot = adcSlot >= JOY_CHANNELS ? 0 : adcSlot + 1;
}

void finishStickCal() {
  calRunning = false;
  bool ok = true;
  for (uint8_t ch = 0; ch < JOY_CHANNELS; ch++) {
    uint16_t c = center[ch];
    uint16_t p = calMax[ch] > c ? uint16_t((calMax[ch] - c) * 0.95f) : 0;
    uint16_t n = c > calMin[ch] ? uint16_t((c - calMin[ch]) * 0.95f) : 0;
    Serial.print(F("  ch")); Serial.print(int(ch));
    Serial.print(F(": -")); Serial.print(int(n)); Serial.print(F(" / +")); Serial.print(int(p));
    if (p < STICK_SPAN_MIN || n < STICK_SPAN_MIN) {
      ok = false;
      Serial.println(F("  too small, kept old values"));
      continue;
    }
    Serial.println("");
    persist.spanPos[ch] = p;
    persist.spanNeg[ch] = n;
  }
  persistSave();
  Serial.println(ok ? F("stick calibration saved") : F("stick calibration: not all channels moved"));
}

// -----------------------------------------------------------------------------------
void printHelp() {
  Serial.println(F("Bagger controller - commands:"));
  Serial.println(F("  h        help"));
  Serial.println(F("  i        status (state, sticks, positions, limits)"));
  Serial.println(F("  c        re-calibrate stick centres (sticks released!)"));
  Serial.println(F("  k        stick range: move every stick to all ends within 10 s"));
  Serial.println(F("  r        reset fault / leave E-stop state (sticks centred)"));
  Serial.println(F("  z        zero all positions"));
  Serial.println(F("  l<a><+|-> axis a stands at its + or - end, e.g. 'l3-' (after a wire fault)"));
  Serial.println(F("  s<a> <rpm>  max speed of axis a (0..3), e.g. 's1 300'"));
  Serial.println(F("  a<a> <rpm/s> ramp of axis a, e.g. 'a3 30'"));
}

const char *stateName() {
  switch (state) {
    case ST_WAIT_CENTER: return "WAIT (release sticks)";
    case ST_RUN: return "RUN";
    case ST_ESTOP: return "E-STOP";
    default: return "FAULT";
  }
}

const char *blockName(int8_t b) {
  switch (b) {
    case 1: return "+END";
    case -1: return "-END";
    case BLOCK_BOTH: return "BLOCKED";
    default: return "free";
  }
}

void printStatus() {
  Serial.print(F("state=")); Serial.print(stateName());
  if (state == ST_FAULT) { Serial.print(F(" (")); Serial.print(faultText); Serial.print(')'); }
  Serial.print(F(" drivers=")); Serial.print(driversOn ? F("on") : F("off"));
  Serial.print(F(" estop=")); Serial.print(gEstop ? F("PRESSED") : estopWireFault ? F("WIRE?") : F("ok"));
  Serial.print(F(" (adc ")); Serial.print(int(estopAdc)); Serial.println(F(")"));
  Serial.print(F("sticks:"));
  for (uint8_t ch = 0; ch < JOY_CHANNELS; ch++) {
    Serial.print(' '); Serial.print(int(raw[ch]));
    if (!joyWired[ch]) Serial.print(F("(WIRE?)"));
  }
  Serial.println("");
  for (uint8_t i = 0; i < AXIS_COUNT; i++) {
    const Axis &a = axes[i];
    Serial.print(F("  ")); Serial.print(AXIS_CFG[i].name);
    Serial.print(F(": rpm=")); Serial.print(a.rpm(), 0);
    Serial.print(F(" pos=")); Serial.print(a.position());
    Serial.print(F(" (")); Serial.print(a.positionMm(), 1); Serial.print(F(" mm)"));
    Serial.print(F(" limit=")); Serial.print((gLimitOpen >> i) & 1 ? F("OPEN ") : F("closed "));
    Serial.print(blockName(gBlock[i]));
    if ((gLimitWireFault >> i) & 1) Serial.print(F(" WIRE FAULT"));
    Serial.print(F(" max=")); Serial.print(a.maxRpm, 0); Serial.println(F("rpm"));
  }
}

void handleSerial() {
  static char buf[24];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (len < sizeof(buf) - 1) buf[len++] = c;
      continue;
    }
    buf[len] = 0;
    len = 0;
    if (!buf[0]) continue;
    switch (buf[0]) {
      case 'h': printHelp(); break;
      case 'i': printStatus(); break;
      case 'c':
        stopAll();
        Serial.println(calibrateCenters() ? F("centres calibrated") : F("calibration: stick not centred"));
        break;
      case 'k':
        stopAll(); setDrivers(false); state = ST_WAIT_CENTER; centeredSinceMs = 0;
        for (uint8_t ch = 0; ch < JOY_CHANNELS; ch++) calMin[ch] = calMax[ch] = center[ch];
        calRunning = true;
        calStartMs = millis();
        Serial.println(F("move every stick to all ends now (10 s), motors are off"));
        break;
      case 'r':
        if (state == ST_FAULT || state == ST_ESTOP) { state = ST_WAIT_CENTER; centeredSinceMs = 0; }
        Serial.println(F("reset -> release sticks"));
        break;
      case 'z':
        for (auto &a : axes) a.zero();
        Serial.println(F("positions zeroed"));
        break;
      case 'l': {
        int ax = buf[1] - '0';
        if (ax < 0 || ax >= AXIS_COUNT || (buf[2] != '+' && buf[2] != '-')) {
          Serial.println(F("usage: l<axis><+|->")); break;
        }
        noInterrupts();
        if ((gLimitOpen >> ax) & 1) {
          gBlock[ax] = buf[2] == '+' ? 1 : -1;
          gLim[ax].away = 0;
          gLimitWireFault &= ~(1 << ax);
        }
        interrupts();
        printStatus();
        break;
      }
      case 's':
      case 'a': {
        int ax = buf[1] - '0';
        float v = atof(buf + 2);
        if (ax < 0 || ax >= AXIS_COUNT || v <= 0) { Serial.println(F("usage: s<axis> <rpm> / a<axis> <rpm/s>")); break; }
        if (buf[0] == 's') axes[ax].maxRpm = v; else axes[ax].accelRpmS = v;
        printStatus();
        break;
      }
      default: Serial.println(F("? (h = help)"));
    }
  }
}

// -----------------------------------------------------------------------------------
void setup() {
  pinMode(PIN_EN_N, OUTPUT);           // drivers off first
  setDrivers(false);
  persistLoad();
  for (uint8_t i = 0; i < AXIS_COUNT; i++) {
    gBlock[i] = 0;
    axes[i].begin(i);                  // also sets the limit inputs to INPUT_PULLUP
  }
  pinMode(PIN_ESTOP, INPUT);           // no pull-up: the E-stop contact drives the pin both ways

  Serial.begin(SERIAL_BAUD);
  adcBegin();
  delay(20);

  for (uint8_t ch = 0; ch < JOY_CHANNELS; ch++) { center[ch] = 2048; joyWired[ch] = true; wireBad[ch] = 0; }
  if (!calibrateCenters()) {
    Serial.println(F("WARNING: stick not centred at start-up - using 2048"));
  }
  startStepTimer();
  printHelp();
  printStatus();
}

void loop() {
  uint32_t nowUs = micros();
  uint32_t nowMs = millis();

  // 1) one ADC slot per period (blocks up to ~420 us, steps continue in the interrupt)
  if (nowUs - lastAdcUs >= ADC_PERIOD_US) {
    lastAdcUs = nowUs;
    adcStep();
  }
  if (calRunning && nowMs - calStartMs >= STICK_CAL_MS) finishStickCal();

  // remember at which end each axis stopped (for a limit that is open at the next power-up)
  for (uint8_t i = 0; i < AXIS_COUNT; i++) {
    int8_t b = gBlock[i];
    if ((b == 1 || b == -1) && b != persist.block[i]) { persist.block[i] = b; persistSave(); }
  }
  uint8_t wf = gLimitWireFault;
  if (wf & ~reportedWireFault) {
    Serial.println(F("LIMIT WIRE FAULT: limit input stays open far from the end (i = status, l = override)"));
  }
  reportedWireFault = wf;

  // 2) state machine + speed ramps
  if (nowUs - lastRampUs >= RAMP_PERIOD_US) {
    float dt = (nowUs - lastRampUs) * 1e-6f;
    lastRampUs = nowUs;

    if (estopActive() && state != ST_ESTOP) {
      stopAll(); setDrivers(false); state = ST_ESTOP;
      Serial.println(gEstop ? F("E-STOP") : F("E-STOP (input not driven: check the E-stop wires)"));
    }
    if (!allWired() && state != ST_FAULT && state != ST_ESTOP) {
      stopAll(); setDrivers(false); state = ST_FAULT; faultText = "JOYSTICK WIRE";
      Serial.println(F("FAULT: joystick input open or shorted (check the joystick wires)"));
    }
    if (calRunning && state == ST_RUN) { stopAll(); setDrivers(false); state = ST_WAIT_CENTER; }

    switch (state) {
      case ST_ESTOP:
      case ST_FAULT:
        if (state == ST_ESTOP && !estopActive()) { state = ST_WAIT_CENTER; centeredSinceMs = 0; }
        if (state == ST_FAULT && allWired()) { state = ST_WAIT_CENTER; centeredSinceMs = 0; }
        break;

      case ST_WAIT_CENTER:
        if (!calRunning && allWired() && allCentered()) {
          if (!centeredSinceMs) centeredSinceMs = nowMs ? nowMs : 1;
          if (nowMs - centeredSinceMs >= START_CENTERED_MS) {
            state = ST_RUN;
            setDrivers(true);
            lastMotionMs = nowMs;
            Serial.println(F("RUN"));
          }
        } else {
          centeredSinceMs = 0;
        }
        break;

      case ST_RUN: {
        bool moving = false;
        for (uint8_t i = 0; i < AXIS_COUNT; i++) {
          float s = stick[AXIS_CFG[i].adcChannel];
          if (AXIS_CFG[i].invertStick) s = -s;
          axes[i].setCommand(s);
          axes[i].ramp(dt);
          if (s != 0.f || axes[i].moving()) moving = true;
        }
        if (moving) {
          lastMotionMs = nowMs;
          if (!driversOn) setDrivers(true);
        } else if (DISABLE_WHEN_IDLE && driversOn && nowMs - lastMotionMs > IDLE_DISABLE_MS) {
          setDrivers(false);
        }
        break;
      }
    }
  }

  // 3) console
  handleSerial();
  if (STATUS_MS && nowMs - lastStatusMs >= STATUS_MS) {
    lastStatusMs = nowMs;
    bool any = false;
    for (auto &a : axes) any |= a.moving();
    if (any) {                       // short line only: printing more than the 64 byte TX buffer blocks the loop
      for (uint8_t i = 0; i < AXIS_COUNT; i++) {
        Serial.print(AXIS_CFG[i].name); Serial.print('=');
        Serial.print(axes[i].rpm(), 0); Serial.print(i + 1 < AXIS_COUNT ? ' ' : '\n');
      }
    }
  }
}
