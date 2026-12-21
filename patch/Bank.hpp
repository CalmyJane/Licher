#pragma once

#include <cstdint>

namespace licher {

enum class Preset : unsigned {
  Clean, Dub, Sub, Reese, Pluck, Bloom, Acid, Slice, Crush, Orbit, Count
};
constexpr unsigned presetCount = static_cast<unsigned>(Preset::Count);
static_assert(presetCount == 10);

// The display is active low. The decimal point belongs to OpenWare.
constexpr uint8_t segments(Preset p) {
  constexpr uint8_t digits[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66,
                                0x6d, 0x7d, 0x07, 0x7f, 0x6f};
  return digits[static_cast<unsigned>(p)];
}

class Switch {
  float pending = 0;
public:
  bool down = false;
  bool changed(bool input, float dt) {
    pending = input == down ? 0 : pending + dt;
    if (pending < 0.005f) return false;
    pending = 0;
    down = input;
    return true;
  }
};

class Bank {
  Switch first, second;
  bool chord = false;
  float repeat = 0;
  void advance() {
    selected = static_cast<Preset>((static_cast<unsigned>(selected) + 1) % presetCount);
  }
public:
  Preset selected = Preset::Dub;
  bool dropped = false;
  bool shifted() const { return first.down; }

  // Sample Shift at the instant of the second press. Releasing in either
  // order must never turn a selection into an accidental Drop.
  void update(bool shift, bool two, float dt) {
    first.changed(shift, dt);
    if (second.changed(two, dt) && second.down) {
      chord = first.down;
      if (chord) {
        advance();
        repeat = 0.62f;
      } else {
        dropped = !dropped;
      }
    }
    if (!first.down || !second.down) chord = false;
    if (chord && (repeat -= dt) <= 0) {
      advance();
      repeat += 0.42f;
    }
  }
};

} // namespace licher
