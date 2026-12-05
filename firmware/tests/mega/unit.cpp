#include "../../main/mega_shield.h"
#include <cassert>
#include <set>

int main() {
  using namespace megaShield;
  for (int offset = 0; offset <= 12; ++offset) {
    std::set<int> physicalPins;
    for (int ch = 0; ch < 16; ++ch) {
      auto index = slot(ch, offset);
      assert(index < count);
      physicalPins.insert(pins[index]);
    }
    assert(physicalPins.size() == 16);
    int modules = (15 - offset) / 3;
    assert(pins[slot(offset + 3 * modules, offset)] == 32);
    for (int i = 0; i < modules * 3; ++i) assert(slot(offset + i, offset) == i);
    for (int i = 33; i <= 47; ++i) assert(!physicalPins.count(i));
  }
  for (int i = 0; i < 9; ++i) assert(pins[i] == 22 + i);
  assert(pulseUs(120) == 586 && pulseUs(307) == 1499 && pulseUs(490) == 2393);
  for (int n = 121; n <= 490; ++n) assert(pulseUs(n) > pulseUs(n - 1));
}
