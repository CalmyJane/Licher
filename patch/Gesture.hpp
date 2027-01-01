#pragma once

#include "Bank.hpp"
#include "Grooves.hpp"

namespace motion {

// One unit per rising edge, with sub-step timing for the two gesture tracks.
// Unsigned differences also work when the transport wraps at 65536 steps.
struct Transport {
  static constexpr uint32_t step = 1u << 16;
  uint32_t origin = 0;
  float phase = 0, period = 0.125f, age = 4;
  bool high = false, edge = false, locked = false;

  uint32_t update(bool clock, float dt) {
    edge = clock && !high;
    high = clock;
    age = std::min(4.f, age + dt);
    if (edge) {
      if (locked) origin += step;
      else origin += uint32_t(phase * step);
      if (age >= 0.012f && age < 2.f) period = age;
      phase = age = 0;
      locked = true;
    } else {
      // Wait briefly for a swung or delayed edge. The gesture transport
      // coasts through a clock stop, without generating any pattern hits.
      if (age > 1.5f * period) locked = false;
      phase += dt / period;
      if (locked) phase = std::min(phase, 1.f);
      else if (phase >= 1.f) { phase -= 1.f; origin += step; }
    }
    return origin + uint32_t(phase * step);
  }
};

// Record into the other page from the first debounced press. A short tap
// or double click can then be discarded without damaging a playing loop.
struct Tape {
  static constexpr unsigned resolution = 64, capacity = 64 * resolution;
  uint16_t data[2][capacity];
};

class Gesture {
  static constexpr unsigned step = Transport::step, stride = step / Tape::resolution;
  static constexpr float hold = 0.22f, clickWindow = 0.24f;
  Tape& tape;
  licher::Switch contact;
  uint32_t start[2] = {};
  unsigned page = 0, written[2] = {}, target = 0;
  float held = 0, pending = 0, flash = 0, level = 0;
  bool second = false, committed = false;

  void capture(unsigned dest, uint32_t now, float live) {
    const unsigned count = std::min<unsigned>(Tape::capacity, (now - start[dest]) / stride + 1);
    while (written[dest] < count)
      tape.data[dest][written[dest]++] = uint16_t(live * 65535.f + 0.5f);
  }

  float read(uint32_t now) const {
    const unsigned mask = length * Tape::resolution - 1;
    const unsigned ticks = now - start[page];
    const unsigned i = (ticks / stride) & mask;
    const auto* samples = tape.data[page];
    return mix(samples[i], samples[(i + 1) & mask], float(ticks % stride) / stride) / 65535.f;
  }

public:
  explicit Gesture(Tape& memory) : tape(memory) {}
  bool inverted = false, recording = false, tap = false, toggled = false;
  unsigned length = 0;

  static unsigned quantize(uint32_t elapsed) {
    unsigned n = 1;
    while (n < 64 && elapsed > n * step + step / 3) n *= 2;
    return n;
  }

  float update(bool button, float live, uint32_t now, float dt) {
    tap = toggled = false;
    flash = std::max(0.f, flash - dt);
    if (pending > 0 && (pending -= dt) <= 0) {
      if (length || recording) {
        length = target = 0;
        recording = false;
      } else tap = true;
    }
    if (contact.changed(button, dt)) {
      if (contact.down) {
        second = pending > 0;
        pending = held = 0;
        committed = false;
        start[page ^ 1] = now;
        written[page ^ 1] = 0;
      } else if (committed) {
        if (recording) target = quantize(now - start[page]);
      } else if (second) {
        inverted = !inverted;
        toggled = true;
        flash = 0.6f;
      } else pending = clickWindow;
    }
    if (contact.down && !committed && (held += dt) >= hold) {
      page ^= 1;
      committed = recording = true;
      target = 64;
      length = 0;
    }
    if (contact.down && !committed) capture(page ^ 1, now, live);
    if (recording) {
      capture(page, now, live);
      if (now - start[page] >= target * step) {
        length = target;
        recording = false;
      }
    }
    const float value = length ? read(now) : live;
    level = mix(level, inverted ? 1.f - value : value, dt / (0.009f + dt));
    return level;
  }

  bool led(bool normal, uint32_t now) const {
    if (flash > 0) return int(flash / 0.15f) % 2 != 0;
    if (recording) return true;
    if (length) return ((now - start[page]) % (length * step)) < step / 2;
    return normal;
  }
};

} // namespace motion
