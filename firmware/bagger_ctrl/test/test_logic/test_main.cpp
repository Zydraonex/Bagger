// Host-side tests of the controller logic: pio test -e native
// The step interrupt is simulated: stepperTick() is called every 1/STEP_TICK_HZ of simulated time.
#include <Arduino.h>
#include <EEPROM.h>
#include <string.h>
#include <unity.h>

int pinState[32], pinOut[32];
long stepCount[32];
uint32_t simUs;
float anaV[8], anaC[8], shV;
bool anaFloat[8];
SerialMock Serial;
EEPROMMock EEPROM;

#include "../../src/main.cpp"

static const uint32_t TICK_US = 1000000UL / STEP_TICK_HZ;
static uint32_t nextTickUs;

static void tickUntil(uint32_t t) {
  while (int32_t(t - nextTickUs) >= 0) { stepperTick(); nextTickUs += TICK_US; }
}
static void run(uint32_t ms) {                 // main loop + interrupt
  uint32_t end = simUs + ms * 1000;
  while (simUs < end) { loop(); simUs += 10; tickUntil(simUs); }
}
static void runIsrOnly(uint32_t ms) {         // main loop blocked (e.g. long serial print)
  uint32_t end = simUs + ms * 1000;
  while (simUs < end) { simUs += 10; tickUntil(simUs); }
}
static long steps(uint8_t axis) { return stepCount[PIN_STEP[axis]]; }
static uint8_t ch(uint8_t axis) { return AXIS_CFG[axis].adcChannel; }
static void setStick(uint8_t axis, float v12) { anaV[ch(axis)] = v12 / 4.f; anaFloat[ch(axis)] = false; }
static void setLimitOpen(uint8_t axis, bool open) { pinState[PIN_LIMIT[axis]] = open ? HIGH : LOW; }
static void estopReleased() { pinState[PIN_ESTOP] = HIGH; anaV[ESTOP_ADC_CH] = 1023; anaFloat[ESTOP_ADC_CH] = false; }
static void estopPressed() { pinState[PIN_ESTOP] = LOW; anaV[ESTOP_ADC_CH] = 0; anaFloat[ESTOP_ADC_CH] = false; }

// power-up with the current pin/EEPROM state
static void boot() {
  for (int i = 0; i < 32; i++) { pinOut[i] = 0; stepCount[i] = 0; }
  simUs = 0;
  nextTickUs = TICK_US;
  gLimitOpen = 0; gLimitWireFault = 0; gEstop = true; gLimitsValid = false;
  estopBad = 0; estopWireFault = false; adcSlot = 0; calRunning = false; reportedWireFault = 0;
  state = ST_WAIT_CENTER; centeredSinceMs = 0; lastAdcUs = 0; lastRampUs = 0;
  setup();
  run(1000);                                   // sticks centred -> RUN
}

void setUp() {
  for (int i = 0; i < 32; i++) pinState[i] = LOW;    // all limits closed
  for (int c = 0; c < 8; c++) { anaV[c] = 512; anaFloat[c] = false; anaC[c] = 150; }
  shV = 0;
  estopReleased();
  memset(EEPROM.mem, 0xFF, sizeof(EEPROM.mem));     // erased EEPROM
  boot();
}
void tearDown() {}

void test_starts_only_when_centred() {
  TEST_ASSERT_EQUAL(ST_RUN, state);
  TEST_ASSERT_EQUAL(LOW, pinOut[PIN_EN_N]);    // drivers on
}

void test_waits_for_centred_sticks_at_power_up() {
  setStick(AX_BOOM, 3500);
  boot();
  TEST_ASSERT_EQUAL(ST_WAIT_CENTER, state);
  TEST_ASSERT_EQUAL(HIGH, pinOut[PIN_EN_N]);
  TEST_ASSERT_EQUAL(0, steps(AX_BOOM));
}

void test_full_stick_reaches_max_speed() {
  setStick(AX_BOOM, 4000);
  long s0 = steps(AX_BOOM);
  run(2000);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, AXIS_CFG[AX_BOOM].maxRpm, axes[AX_BOOM].rpm());
  long n = steps(AX_BOOM) - s0;               // 300 rpm @ 1/4 step = 4000/s, minus 0.5 s ramp
  TEST_ASSERT_INT_WITHIN(300, 7000, n);
  TEST_ASSERT_EQUAL(n, axes[AX_BOOM].position());   // every pulse counted
}

void test_fastest_axis_keeps_up() {
  setStick(AX_STICK, 4000);                   // 400 rpm @ 1/4 step = 5333 steps/s
  run(1000);
  long s0 = steps(AX_STICK);
  run(1000);
  TEST_ASSERT_INT_WITHIN(60, 5333, steps(AX_STICK) - s0);
}

void test_deadband_no_motion() {
  setStick(AX_STICK, 2048 + 80);              // < 6 % deflection
  run(500);
  TEST_ASSERT_EQUAL(0, steps(AX_STICK));
}

void test_limit_blocks_only_the_reached_end() {
  setStick(AX_BOOM, 4000);                    // moving "+"
  run(500);
  setLimitOpen(AX_BOOM, true);
  run(5);
  long s0 = steps(AX_BOOM);
  run(200);
  TEST_ASSERT_EQUAL(s0, steps(AX_BOOM));      // stopped
  TEST_ASSERT_EQUAL(1, gBlock[AX_BOOM]);
  setStick(AX_BOOM, 100);                     // drive away
  run(300);
  TEST_ASSERT_TRUE(steps(AX_BOOM) > s0);
  TEST_ASSERT_TRUE(axes[AX_BOOM].rpm() < 0);
  setLimitOpen(AX_BOOM, false);               // switch released
  run(100);
  TEST_ASSERT_EQUAL(0, gBlock[AX_BOOM]);
}

void test_minus_end_blocks_minus() {
  setStick(AX_BUCKET, 100);                   // moving "-"
  run(500);
  setLimitOpen(AX_BUCKET, true);
  run(5);
  TEST_ASSERT_EQUAL(-1, gBlock[AX_BUCKET]);
  long s0 = steps(AX_BUCKET);
  run(200);
  TEST_ASSERT_EQUAL(s0, steps(AX_BUCKET));
  setStick(AX_BUCKET, 4000);                  // "+" is allowed
  run(300);
  TEST_ASSERT_TRUE(steps(AX_BUCKET) > s0);
}

void test_limit_stops_in_interrupt_while_loop_blocked() {
  setStick(AX_STICK, 4000);
  run(1000);                                  // full speed
  long s0 = steps(AX_STICK);
  setLimitOpen(AX_STICK, true);
  runIsrOnly(50);                             // loop does nothing for 50 ms
  // read every 1 ms, 2 reads to trip -> at most ~16 more steps at 5333 steps/s
  TEST_ASSERT_TRUE(steps(AX_STICK) - s0 <= 16);
}

void test_reached_end_is_stored_and_used_at_power_up() {
  setStick(AX_BOOM, 4000);
  run(500);
  setLimitOpen(AX_BOOM, true);
  run(10);
  setStick(AX_BOOM, 2048);
  run(100);
  boot();                                     // power cycle, still on the switch
  TEST_ASSERT_EQUAL(1, gBlock[AX_BOOM]);
  setStick(AX_BOOM, 4000);                    // "+" stays blocked
  run(300);
  TEST_ASSERT_EQUAL(0, steps(AX_BOOM));
  setStick(AX_BOOM, 100);                     // "-" moves
  run(300);
  TEST_ASSERT_TRUE(steps(AX_BOOM) > 0);
}

void test_open_limit_at_power_up_without_memory_blocks_both() {
  setLimitOpen(AX_SLEW, true);
  boot();
  TEST_ASSERT_EQUAL(BLOCK_BOTH, gBlock[AX_SLEW]);
  setStick(AX_SLEW, 4000);
  run(300);
  setStick(AX_SLEW, 100);
  run(300);
  TEST_ASSERT_EQUAL(0, steps(AX_SLEW));
  TEST_ASSERT_EQUAL(ST_RUN, state);           // the other axes still work
  setStick(AX_STICK, 4000);
  run(300);
  TEST_ASSERT_TRUE(steps(AX_STICK) > 0);
}

void test_broken_limit_wire_blocks_axis() {
  setStick(AX_STICK, 4000);
  run(500);
  setLimitOpen(AX_STICK, true);               // wire breaks (looks like the "+" end)
  run(5);
  long p0 = axes[AX_STICK].position();
  setStick(AX_STICK, 100);                    // drive away: input never closes
  run(3000);
  TEST_ASSERT_EQUAL(BLOCK_BOTH, gBlock[AX_STICK]);
  TEST_ASSERT_TRUE(gLimitWireFault & (1 << AX_STICK));
  long away = p0 - axes[AX_STICK].position();
  long release = long(AXIS_CFG[AX_STICK].releaseTurns * FULL_STEPS_PER_REV * AXIS_CFG[AX_STICK].microsteps);
  TEST_ASSERT_INT_WITHIN(2, release, away);   // stopped after releaseTurns, not running on
  long s0 = steps(AX_STICK);
  run(300);
  TEST_ASSERT_EQUAL(s0, steps(AX_STICK));
}

void test_estop_and_restart_needs_centred_sticks() {
  setStick(AX_SLEW, 4000);
  run(300);
  estopPressed();
  runIsrOnly(2);
  TEST_ASSERT_EQUAL(HIGH, pinOut[PIN_EN_N]);  // drivers off by the interrupt alone
  run(10);
  TEST_ASSERT_EQUAL(ST_ESTOP, state);
  long s0 = steps(AX_SLEW);
  estopReleased();                            // released, stick still deflected
  run(1000);
  TEST_ASSERT_EQUAL(ST_WAIT_CENTER, state);
  TEST_ASSERT_EQUAL(s0, steps(AX_SLEW));
  setStick(AX_SLEW, 2048);
  run(1000);
  TEST_ASSERT_EQUAL(ST_RUN, state);
}

void test_floating_estop_input_is_a_stop() {
  setStick(AX_BOOM, 4000);
  run(300);
  // wire to the C contact broken: the digital input happens to read HIGH, but nothing drives it
  pinState[PIN_ESTOP] = HIGH;
  anaFloat[ESTOP_ADC_CH] = true;
  run(100);
  TEST_ASSERT_TRUE(estopWireFault);
  TEST_ASSERT_EQUAL(ST_ESTOP, state);
  TEST_ASSERT_EQUAL(HIGH, pinOut[PIN_EN_N]);
  long s0 = steps(AX_BOOM);
  run(200);
  TEST_ASSERT_EQUAL(s0, steps(AX_BOOM));
}

void test_open_joystick_wiper_is_a_fault() {
  setStick(AX_BOOM, 3000);
  run(300);
  anaFloat[ch(AX_BOOM)] = true;               // wiper wire broken
  run(100);
  TEST_ASSERT_EQUAL(ST_FAULT, state);
  TEST_ASSERT_EQUAL(HIGH, pinOut[PIN_EN_N]);
  long s0 = steps(AX_BOOM);
  run(500);
  TEST_ASSERT_EQUAL(s0, steps(AX_BOOM));
  setStick(AX_BOOM, 2048);                    // repaired
  run(1000);
  TEST_ASSERT_EQUAL(ST_RUN, state);
}

void test_broken_pot_end_wire_is_a_fault() {
  anaV[ch(AX_SLEW)] = 1023;                   // GND wire of the pot broken -> wiper at 5 V
  run(100);
  TEST_ASSERT_EQUAL(ST_FAULT, state);
  TEST_ASSERT_EQUAL(0, steps(AX_SLEW));
}

void test_stick_span_scales_speed() {
  persist.spanPos[ch(AX_STICK)] = 400;         // e.g. a stick that only swings +-0.5 V
  setStick(AX_STICK, 2048 + 420);
  run(1500);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, AXIS_CFG[AX_STICK].maxRpm, axes[AX_STICK].rpm());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_only_when_centred);
  RUN_TEST(test_waits_for_centred_sticks_at_power_up);
  RUN_TEST(test_full_stick_reaches_max_speed);
  RUN_TEST(test_fastest_axis_keeps_up);
  RUN_TEST(test_deadband_no_motion);
  RUN_TEST(test_limit_blocks_only_the_reached_end);
  RUN_TEST(test_minus_end_blocks_minus);
  RUN_TEST(test_limit_stops_in_interrupt_while_loop_blocked);
  RUN_TEST(test_reached_end_is_stored_and_used_at_power_up);
  RUN_TEST(test_open_limit_at_power_up_without_memory_blocks_both);
  RUN_TEST(test_broken_limit_wire_blocks_axis);
  RUN_TEST(test_estop_and_restart_needs_centred_sticks);
  RUN_TEST(test_floating_estop_input_is_a_stop);
  RUN_TEST(test_open_joystick_wiper_is_a_fault);
  RUN_TEST(test_broken_pot_end_wire_is_a_fault);
  RUN_TEST(test_stick_span_scales_speed);
  return UNITY_END();
}
