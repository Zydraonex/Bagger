#pragma once
// Stepper axes in velocity mode.
//
//  interrupt side (stepperTick, Timer1 @ STEP_TICK_HZ):
//    - reads the 4 limit inputs and the E-stop every LIMIT_READ_TICKS
//    - per axis 16 bit phase accumulator -> STEP pulses on D2..D5 (one port write)
//    - a step into a blocked direction is never made: the axis stops inside the interrupt
//  loop side (Axis): stick command -> ramped speed -> phase increment for the interrupt
//
// Limit switches: both switches of an axis share ONE input (NC in series). Which end was
// reached follows from the direction the axis was moving when the input opened:
//   gBlock[i] = +1 (at the "+" end), -1 (at the "-" end), BLOCK_BOTH (unknown / wire fault), 0
// An open input at power-up uses the end stored in EEPROM (saved by the main loop at each trip).
// If the axis moves releaseTurns away from the blocked end and the input is still open, the
// wire is broken: the axis is blocked both ways (gLimitWireFault).
#include <Arduino.h>
#include "config.h"

constexpr int8_t BLOCK_BOTH = 2;

struct StepState {
  volatile uint16_t inc;   // phase increment per tick, 0 = stopped
  uint16_t acc;            // phase accumulator (interrupt only)
  volatile int8_t dir;     // +1 / -1
  volatile int32_t pos;    // position in microsteps
};

// defined in main.cpp
extern StepState gStep[AXIS_COUNT];
extern volatile uint8_t gLimitOpen;       // debounced, bit i = input of axis i open
extern volatile int8_t gBlock[AXIS_COUNT];
extern volatile uint8_t gLimitWireFault;  // bit i = axis i: input open although far away from the end
extern int8_t gBootBlock[AXIS_COUNT];     // from EEPROM: end at which the axis stopped last time
extern volatile bool gEstop;              // E-stop pin LOW (pressed)
extern volatile bool gLimitsValid;        // first limit read done

static_assert(STEP_TICK_HZ <= 40000, "step tick too fast for the ATmega328P");

// ----- low level I/O ------------------------------------------------------------
#if defined(__AVR__)
static_assert(PIN_STEP[0] == 2 && PIN_STEP[1] == 3 && PIN_STEP[2] == 4 && PIN_STEP[3] == 5,
              "STEP pins must be D2..D5 (PORTD bits 2..5)");
static_assert(PIN_LIMIT[0] == 10 && PIN_LIMIT[1] == 11 && PIN_LIMIT[2] == 12 && PIN_LIMIT[3] == A5,
              "limit inputs must be D10, D11, D12, A5 (PB2..PB4, PC5)");
static_assert(PIN_ESTOP == A4, "E-stop must be A4 (PC4)");
static inline void stepPinsWrite(uint8_t axisMask) {
  PORTD = (PORTD & ~(0x0F << STEP_PORT_SHIFT)) | (axisMask << STEP_PORT_SHIFT);
}
static inline uint8_t readLimitPins() {        // bit i = 1 = open
  return ((PINB >> 2) & 0x07) | ((PINC >> 2) & 0x08);
}
static inline bool readEstopPin() { return PINC & _BV(4); }   // HIGH = released
#else   // host test build
static inline void stepPinsWrite(uint8_t axisMask) {
  for (uint8_t i = 0; i < AXIS_COUNT; i++) digitalWrite(PIN_STEP[i], (axisMask >> i) & 1);
}
static inline uint8_t readLimitPins() {
  uint8_t m = 0;
  for (uint8_t i = 0; i < AXIS_COUNT; i++) if (digitalRead(PIN_LIMIT[i]) == HIGH) m |= 1 << i;
  return m;
}
static inline bool readEstopPin() { return digitalRead(PIN_ESTOP) == HIGH; }
#endif

// ----- limit bookkeeping (interrupt) -------------------------------------------------
struct LimitTrack {
  uint8_t cnt;            // debounce counter
  int8_t lastDir;         // direction of the last step (0 = not moved since boot)
  int8_t prevBlock;       // block before the last release (for a re-open right after release)
  uint16_t grace;         // steps after a release during which a re-open counts as the old end
  uint16_t away;          // steps moved away from the blocked end while still open
  uint16_t releaseSteps;  // from AXIS_CFG.releaseTurns
};
extern LimitTrack gLim[AXIS_COUNT];

static inline void limitUpdate(uint8_t raw) {
  uint8_t open = gLimitOpen;
  bool first = !gLimitsValid;
  for (uint8_t i = 0; i < AXIS_COUNT; i++) {
    LimitTrack &t = gLim[i];
    bool r = raw & (1 << i);
    bool o = open & (1 << i);
    if (first) {                                     // power-up: take the state as it is
      if (r) {
        open |= 1 << i;
        int8_t b = gBootBlock[i];
        gBlock[i] = (b == 1 || b == -1) ? b : BLOCK_BOTH;
      }
      continue;
    }
    if (r == o) { t.cnt = 0; continue; }
    if (++t.cnt < (r ? LIMIT_TRIP_READS : LIMIT_CLEAR_READS)) continue;
    t.cnt = 0;
    if (r) {                                         // closed -> open: an end was reached
      open |= 1 << i;
      int8_t b;
      if (t.grace) b = t.prevBlock;                  // bounce right after leaving an end
      else if (gStep[i].inc) b = gStep[i].dir;       // moving: that's the end we ran into
      else if (t.lastDir) b = t.lastDir;
      else b = (gBootBlock[i] == 1 || gBootBlock[i] == -1) ? gBootBlock[i] : BLOCK_BOTH;
      gBlock[i] = b;
      t.away = 0;
      if (b == gStep[i].dir || b == BLOCK_BOTH) gStep[i].inc = 0;
    } else {                                         // open -> closed: released
      open &= ~(1 << i);
      t.prevBlock = gBlock[i];
      t.grace = t.prevBlock == BLOCK_BOTH ? 0 : t.releaseSteps;
      gBlock[i] = 0;
      gLimitWireFault &= ~(1 << i);
    }
  }
  gLimitOpen = open;
  gLimitsValid = true;
}

// ----- the interrupt ----------------------------------------------------------------
static inline void stepperTick() {
  static uint8_t div = 0;
  if (++div >= LIMIT_READ_TICKS) {
    div = 0;
    limitUpdate(readLimitPins());
#if ESTOP_ENABLED
    bool e = !readEstopPin();
    if (e && !gEstop) digitalWrite(PIN_EN_N, HIGH);  // drivers off right here, main loop follows
    gEstop = e;
#endif
  }

  uint8_t mask = 0;
  if (!gEstop && gLimitsValid) {
    for (uint8_t i = 0; i < AXIS_COUNT; i++) {
      StepState &s = gStep[i];
      uint16_t inc = s.inc;
      if (!inc) continue;
      uint16_t old = s.acc;
      s.acc = old + inc;
      if (s.acc >= old) continue;                     // no overflow -> no step this tick
      int8_t d = s.dir;
      int8_t b = gBlock[i];
      if (b == d || b == BLOCK_BOTH) { s.inc = 0; continue; }   // blocked: stop at once
      LimitTrack &t = gLim[i];
      if (b) {                                        // moving away from a reached end
        if (++t.away > t.releaseSteps) {              // ...but the input never closed
          gBlock[i] = BLOCK_BOTH;
          gLimitWireFault |= 1 << i;
          s.inc = 0;
          continue;
        }
      }
      if (t.grace) t.grace--;
      t.lastDir = d;
      s.pos += d;
      mask |= 1 << i;
    }
  }
  // pulse = one tick high; inc < 0x8000 guarantees the next tick is low again
  stepPinsWrite(mask);
}

// ----- loop side ------------------------------------------------------------------------
class Axis {
 public:
  float maxRpm = 0, accelRpmS = 0;

  void begin(uint8_t idx) {
    idx_ = idx;
    const AxisConfig &c = AXIS_CFG[idx];
    maxRpm = c.maxRpm;
    accelRpmS = c.accelRpmS;
    spr_ = float(FULL_STEPS_PER_REV) * c.microsteps;
    speed_ = target_ = 0;
    pinMode(PIN_STEP[idx], OUTPUT);
    digitalWrite(PIN_STEP[idx], LOW);
    pinMode(PIN_DIR[idx], OUTPUT);
    pinMode(PIN_LIMIT[idx], INPUT_PULLUP);
    gStep[idx].inc = 0;
    gStep[idx].acc = 0;
    gStep[idx].pos = 0;
    float rs = c.releaseTurns * spr_;
    gLim[idx] = LimitTrack{0, 0, 0, 0, 0, uint16_t(rs > 65000.f ? 65000.f : rs)};
    dir_ = 0;
    writeDir(1);
  }

  bool blockedPlus() const { int8_t b = gBlock[idx_]; return b == 1 || b == BLOCK_BOTH; }
  bool blockedMinus() const { int8_t b = gBlock[idx_]; return b == -1 || b == BLOCK_BOTH; }

  // s = -1..+1 (stick)
  void setCommand(float s) { target_ = s * maxRpm * spr_ / 60.f; }

  // called every RAMP_PERIOD_US
  void ramp(float dt) {
    // a reached end blocks only its own direction (the interrupt has already stopped the steps)
    if (target_ > 0 && blockedPlus()) target_ = 0;
    if (target_ < 0 && blockedMinus()) target_ = 0;
    if ((speed_ > 0 && blockedPlus()) || (speed_ < 0 && blockedMinus())) speed_ = 0;

    float a = accelRpmS * spr_ / 60.f * dt;
    if (speed_ < target_) speed_ = min(speed_ + a, target_);
    else if (speed_ > target_) speed_ = max(speed_ - a, target_);

    float sp = fabsf(speed_);
    if (sp < 1.f) {                      // < 1 step/s counts as stopped
      setInc(0);
      return;
    }
    int8_t d = speed_ > 0 ? 1 : -1;
    if (d != dir_) {
      setInc(0);
      writeDir(d);                       // the next step is >= 1 tick away -> DIR setup ok
    }
    float inc = sp * (65536.f / STEP_TICK_HZ);
    setInc(inc > 32767.f ? 32767 : uint16_t(inc));
  }

  void hardStop() {
    speed_ = target_ = 0;
    setInc(0);
  }

  bool moving() const { return speed_ != 0 || target_ != 0; }
  long position() const {
    noInterrupts();
    long p = gStep[idx_].pos;
    interrupts();
    return p;
  }
  float rpm() const { return speed_ * 60.f / spr_; }
  float positionMm() const { return position() / spr_ / AXIS_CFG[idx_].gearRatio * LEAD_MM; }
  void zero() {
    noInterrupts();
    gStep[idx_].pos = 0;
    interrupts();
  }

 private:
  void setInc(uint16_t v) {
    noInterrupts();                      // 16 bit write is not atomic on AVR
    gStep[idx_].inc = v;
    interrupts();
  }
  void writeDir(int8_t d) {
    dir_ = d;
    bool level = (d > 0) != AXIS_CFG[idx_].invertDir;
    digitalWrite(PIN_DIR[idx_], level ? HIGH : LOW);
    gStep[idx_].dir = d;
  }

  uint8_t idx_ = 0;
  float spr_ = 200;
  float speed_ = 0, target_ = 0;   // steps/s, signed
  int8_t dir_ = 0;
};
