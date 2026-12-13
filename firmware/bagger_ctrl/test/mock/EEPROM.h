#pragma once
#include <string.h>
#include <stdint.h>
struct EEPROMMock {
  uint8_t mem[1024];
  long writes = 0;
  template <typename T> T &get(int a, T &t) { memcpy(&t, mem + a, sizeof(T)); return t; }
  template <typename T> const T &put(int a, const T &t) {
    const uint8_t *p = (const uint8_t *)&t;
    for (size_t i = 0; i < sizeof(T); i++) if (mem[a + i] != p[i]) { mem[a + i] = p[i]; writes++; }
    return t;
  }
};
extern EEPROMMock EEPROM;
