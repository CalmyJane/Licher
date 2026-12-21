#pragma once

#include <cstdint>

namespace licher {

// OpenWare v22.5.0 rewrites TIM2's count during slot previews. Sample
// PA0/PA1 together instead, leaving the timer and push switch to the host.
class Encoder {
  unsigned rest = 4, previous = 4;
  int travel = 0;
public:
  int update(unsigned ab) {
    // Map the timer's up sequence 00, 01, 11, 10 to phases 0..3.
    const unsigned phase = ab ^ (ab >> 1);
    if (previous == 4) rest = previous = phase;
    const unsigned delta = (phase - previous) & 3u;
    if (!delta) return 0;
    previous = phase;
    // Opposite edges cancel contact bounce. A two-phase jump has no
    // reliable direction. Discard the partial cycle and resync at rest.
    if (delta == 2) travel = 0;
    else travel += delta == 1 ? 1 : -1;
    if (phase != rest) return 0;
    const int step = travel == 4 ? 1 : travel == -4 ? -1 : 0;
    travel = 0;
    return step;
  }

  int read(uintptr_t gpio) {
    if (!gpio) return 0;
    return update(*reinterpret_cast<volatile const uint32_t*>(gpio + 0x10) & 3u);
  }
};

} // namespace licher
