#include "../../main/mega_shield.h"
#include <cassert>
#include <set>

int main() {
  using namespace megaShield;
  for (int offset = 0; offset <= 12; ++offset) {
    std::set<int> assigned = {0, 1};  // USB serial RX and TX.
    for (int pin : irPins) assert(assigned.insert(pin).second);
    assert(assigned.insert(hopperPin).second);
    assert(assigned.insert(ledPin).second);
    for (int ch = 0; ch < count; ++ch) {
      int index = slot(ch, offset);
      assert(index < count);
      assert(assigned.insert(pins[index]).second);
    }
    for (int pin : assigned) assert(pin >= 0 && pin <= 69);
    for (int pin = -1; pin <= 70; ++pin) {
      bool available = pin >= 2 && pin <= 69 && !assigned.count(pin);
      assert(isAuxiliary(pin) == available);
    }
    int first = ((15 - offset) / 3) * 3;
    assert(pins[slot(offset + first, offset)] == 32);
    assert(pins[slot(31, offset)] == 33);
    for (int i = 0; i < first; ++i) assert(slot(offset + i, offset) == i);
    for (int i = 0; i < 15; ++i) assert(slot(16 + i, offset) == first + i);
  }
  for (int i = 0; i < 9; ++i) assert(pins[i] == 22 + i);
  assert(pulseUs(120) == 586 && pulseUs(307) == 1499 && pulseUs(490) == 2393);
  for (int n = 121; n <= 490; ++n) assert(pulseUs(n) > pulseUs(n - 1));
}
