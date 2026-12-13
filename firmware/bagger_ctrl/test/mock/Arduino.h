#pragma once
// Minimal Arduino API mock for host-side logic tests (pio test -e native).
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <algorithm>
using std::max;
using std::min;

enum { D0, D1, D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12, D13, A0, A1, A2, A3, A4, A5 };
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define F(x) (x)

extern int pinState[32];      // simulated input levels (digitalRead)
extern int pinOut[32];        // last written output levels
extern long stepCount[32];    // rising edges per pin
extern uint32_t simUs;        // simulated time

// ADC model: analog pins A0..A5 (channel 0..5) are either driven (anaV, 0..1023) or floating:
// a floating node with capacitance anaC (pF) shares its charge with the 14 pF sample capacitor.
extern float anaV[8];
extern bool anaFloat[8];
extern float anaC[8];
extern float shV;             // sample capacitor voltage in counts
inline uint16_t mockAdcConvert(uint8_t mux) {
  simUs += 104;
  if (mux == 0x0F) shV = 0;
  else if (mux == 0x0E) shV = 225;
  else if (mux < 8) {
    if (anaFloat[mux]) { float v = (anaV[mux] * anaC[mux] + shV * 14.f) / (anaC[mux] + 14.f); anaV[mux] = shV = v; }
    else shV = anaV[mux];
  }
  return uint16_t(shV + 0.5f);
}

inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) {
  if (v && !pinOut[p]) stepCount[p]++;
  pinOut[p] = v;
}
inline void noInterrupts() {}
inline void interrupts() {}
inline int digitalRead(int p) { return pinState[p]; }
inline uint32_t micros() { return simUs; }
inline uint32_t millis() { return simUs / 1000; }
inline void delay(uint32_t ms) { simUs += ms * 1000; }
inline void delayMicroseconds(uint32_t us) { simUs += us; }

struct SerialMock {
  bool quiet = true;
  void begin(long) {}
  int available() { return 0; }
  int read() { return -1; }
  void print(const char *s) { if (!quiet) printf("%s", s); }
  void print(char c) { if (!quiet) putchar(c); }
  void print(int v) { if (!quiet) printf("%d", v); }
  void print(long v) { if (!quiet) printf("%ld", v); }
  void print(unsigned v) { if (!quiet) printf("%u", v); }
  void print(float v, int d) { if (!quiet) printf("%.*f", d, v); }
  void println(const char *s = "") { if (!quiet) printf("%s\n", s); }
};
extern SerialMock Serial;
