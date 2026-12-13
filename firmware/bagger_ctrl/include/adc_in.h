#pragma once
// Direct ADC access (shield v2.0: joystick wipers on A0..A3, E-stop on A4).
//
// adcConvert(mux) selects a channel and converts once (~104 us at the Arduino default
// prescaler 128). MUX_GND selects the chip's internal 0 V, which empties the ADC sample
// capacitor; converting a real pin afterwards then tells a driven pin (same value as always)
// from a floating one (dragged toward the previous charge). Used for the wire checks.
#include <Arduino.h>

constexpr uint8_t MUX_GND = 0x0F;   // ATmega328P: MUX3..0 = 1111 -> 0 V

#if defined(__AVR__)
static inline void adcBegin() {
  DIDR0 = 0x0F;                      // A0..A3 analog only (no digital input buffer leakage)
  ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);   // on, clk/128 = 125 kHz
}
static inline uint16_t adcConvert(uint8_t mux) {
  ADMUX = _BV(REFS0) | (mux & 0x0F);  // AVCC reference
  ADCSRA |= _BV(ADSC);
  while (ADCSRA & _BV(ADSC)) {}
  return ADC;
}
#else   // host test build: simulated pins + sample capacitor (test/mock/Arduino.h)
static inline void adcBegin() {}
static inline uint16_t adcConvert(uint8_t mux) { return mockAdcConvert(mux); }
#endif

struct StickSample {
  uint16_t value;     // 0..4095 (10 bit scaled up, so the thresholds in config.h are 12 bit)
  uint16_t a, b;      // raw 10 bit: after GND precharge / after E-stop (5 V) precharge
  bool wired;         // true = the input is driven and inside the plausible range
};

// One joystick channel: 4 conversions (~420 us). 'eHigh' = the E-stop pin read high in the
// second precharge (only then the b-reading is a valid open-input test).
static inline StickSample readStick(uint8_t ch, bool &eHigh) {
  StickSample s;
  adcConvert(MUX_GND);
  s.a = adcConvert(ch);
  uint16_t e = adcConvert(ESTOP_ADC_CH);
  s.b = adcConvert(ch);
  eHigh = e >= ESTOP_ADC_MIN;
  uint16_t v = (s.a + s.b + 1) / 2;
  s.value = (v << 2) | (v >> 8);
  uint16_t diff = s.a > s.b ? s.a - s.b : s.b - s.a;
  s.wired = (!eHigh || diff <= JOY_OPEN_DIFF) && v >= JOY_RAW_MIN && v <= JOY_RAW_MAX;
  return s;
}

// E-stop pin right after a GND conversion: >= ESTOP_ADC_MIN only if the NC contact really
// drives it to 5 V. Pressed (C -> NO -> GND) or floating (broken wire) reads low.
static inline uint16_t readEstopAdc() {
  adcConvert(MUX_GND);
  return adcConvert(ESTOP_ADC_CH);
}
