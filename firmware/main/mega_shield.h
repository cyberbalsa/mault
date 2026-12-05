// Physical signal headers on a passive Mega 2560 sensor shield.
#pragma once
#include <stdint.h>

namespace megaShield {
// Positional servo triples in module order: bottom, paddle, pusher.
// The last two slots are the feeder and a manually controlled spare.
constexpr uint8_t pins[] = {
  22, 23, 24,   25, 26, 27,   28, 29, 30,   31, 48, 49,   50, 51, 52,
   2,  3,  4,    5,  6,  7,    8,  9, 10,   11, 12, 15,   16, 17, 18,
  32, 33
};
constexpr uint8_t count = sizeof(pins) / sizeof(pins[0]);
constexpr uint8_t irPins[] = {36, 37, 38, 39, 40, 41, 42, 43, 44, 45};
constexpr uint8_t hopperPin = 46;
constexpr uint8_t ledPin = 14;
static_assert(count == 32, "The Mault protocol exposes two banks of 16 channels");

inline uint8_t slot(uint8_t channel, uint8_t offset) {
  const uint8_t firstModuleOutputs = ((15 - offset) / 3) * 3;
  if (channel == 31) return 31;  // Spare output on the second bank.
  if (channel >= 16) return firstModuleOutputs + (channel - 16);

  const uint8_t relative = (channel + 16 - offset) % 16;
  if (relative < firstModuleOutputs) return relative;
  if (relative == firstModuleOutputs) return 30;  // Feeder.
  // Reserved first-bank channels follow all addressable module triples.
  return firstModuleOutputs + 15 + (relative - firstModuleOutputs - 1);
}

// A0 through A15 also have digital pin numbers D54 through D69.
constexpr int lastPin = 69;
inline bool isAuxiliary(int pin) {
  if (pin < 2 || pin > lastPin || pin == hopperPin || pin == ledPin) return false;
  for (uint8_t used : pins) if (pin == used) return false;
  for (uint8_t used : irPins) if (pin == used) return false;
  return true;
}

inline uint16_t pulseUs(uint16_t ticks) {
  return (uint32_t(ticks) * 20000 + 2048) / 4096;  // 50 Hz, nearest us
}
}
