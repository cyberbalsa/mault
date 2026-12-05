// One logical 16-channel Mault driver backed by the Mega sensor shield.
#pragma once
#include <stdint.h>

namespace megaShield {
// Five triples (bottom, paddle, pusher), followed by the continuous feeder.
// D33-D35 may have spare continuous servos attached; never drive them as gates.
constexpr uint8_t pins[] = {22,23,24, 25,26,27, 28,29,30, 31,48,49, 50,51,52, 32};
constexpr uint8_t count = sizeof(pins) / sizeof(pins[0]);

// Keep physically installed modules and the feeder on the same pins when
// a client selects the legacy offset. Unassigned raw channels stay distinct.
inline uint8_t slot(uint8_t channel, uint8_t offset) {
  uint8_t relative = (channel + count - offset) % count;
  uint8_t feeder = ((count - 1 - offset) / 3) * 3;
  if (relative == feeder) return count - 1;
  return relative < feeder ? relative : relative - 1;
}

inline uint16_t pulseUs(uint16_t ticks) {
  return (uint32_t(ticks) * 20000 + 2048) / 4096;  // 50 Hz, nearest us
}
}
