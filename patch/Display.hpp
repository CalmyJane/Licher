#pragma once

#include "Bank.hpp"

namespace licher {

// Pin assignments from OpenWare v22.5.0 Lich and Lich3 main.h. Only use
// atomic set/reset writes for the seven segments. Other pins on these
// ports include the gate output and chip selects and must stay untouched.
struct Digit {
  uint32_t a, b, c, f, g;
  static constexpr uint32_t bit(uint8_t pattern, int segment, int pin) {
    return 1u << (pin + ((pattern & (1u << segment)) ? 16 : 0));
  }
  static constexpr Digit encode(Preset p) {
    const uint8_t bits = segments(p);
    return {bit(bits, 3, 8), bit(bits, 5, 8),
            bit(bits, 0, 6) | bit(bits, 1, 8) | bit(bits, 2, 9),
            bit(bits, 6, 9), bit(bits, 4, 9)};
  }
  void show(uintptr_t gpio) const {
    // The host removes the dot (PB2 high) while the encoder previews a
    // stored patch. Leave the entire display to it during selection.
    if (!gpio || (*reinterpret_cast<volatile const uint32_t*>(gpio + 0x414) & 4u)) return;
    auto write = [gpio](unsigned port, uint32_t mask) {
      *reinterpret_cast<volatile uint32_t*>(gpio + port * 0x400 + 0x18) = mask;
    };
    write(0, a);
    write(1, b);
    write(2, c);
    write(5, f);
    write(6, g);
  }
};

} // namespace licher
