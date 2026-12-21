#pragma once

#include <algorithm>
#include <cmath>
#include "Bank.hpp"

namespace licher {

inline float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

struct Inputs {
  float a, b, c, d;
  bool gate, shift, drop, clock;
  float pitchVolts = 0;
  int encoderStep = 0;
};

struct Sound {
  float filter, envelope;  // Positive DAC fractions, ~10 V full scale.
  float character, motion, pitch;
  float delaySeconds, echo, feedback, room, decay;
  bool dropped;
  Preset preset;
  float amount, detail, beat;
  bool sliceStart;
};

// 0 V leaves the original Dub timbre intact with nothing patched. The
// asymmetric Etherwave Plus range reaches either end of the virtual hand.
inline float pitchOffset(float volts) {
  if (std::abs(volts) < 0.03f) return 0;
  return std::clamp(volts / (volts < 0 ? 5.0f : 9.0f), -0.5f, 0.5f);
}

// Each page remembers its value. Catch it from either direction, including
// a fast sweep across the target between two consecutive audio blocks.
class Pickup {
  bool tracking = false;
  float previous = 0;
public:
  float value;
  explicit Pickup(float initial) : value(initial) {}
  void select(float position) { previous = position; tracking = false; }
  void follow(float position) {
    if (std::abs(position - value) < 0.015f ||
        (previous - value) * (position - value) <= 0) tracking = true;
    previous = position;
    if (tracking) value = position;
  }
};

class Envelope {
  bool lastGate = false, attacking = false;
  float level = 0;
public:
  float update(bool gate, float dt, float energy, float length) {
    if (gate && !lastGate) attacking = true;
    lastGate = gate;
    // Complete a short attack even on a one-block trigger.
    if (attacking) {
      level = unit(level + dt / 0.004f);
      if (level >= 1) attacking = false;
    } else {
      const float sustain = gate ? 0.22f + 0.63f * energy : 0;
      const float seconds = 0.075f + length * energy * energy;
      const float rate = (gate ? 3.2f : 5.0f) * dt / seconds;
      level += (sustain - level) * rate / (1 + rate);
      if (level < 0.00005f) level = 0;
    }
    return level;
  }
};

class Performance {
  struct Recipe { float beats, length, echo, feedback, room, decay; };
  static constexpr Recipe recipes[] = {
    // Beats, release, delay mix, feedback, room mix, room decay
    {0.50f, 0.95f, 0,     0,     0,     0    }, // Clean
    {0.75f, 0.95f, 0.76f, 0.80f, 0.32f, 0.85f}, // Dub
    {0.50f, 0.65f, 0,     0,     0,     0    }, // Sub
    {0.50f, 0.82f, 0,     0,     0.12f, 0.64f}, // Reese
    {0.50f, 0.32f, 0.49f, 0.53f, 0.18f, 0.70f}, // Pluck
    {1.00f, 1.65f, 0.41f, 0.63f, 0.78f, 0.93f}, // Bloom
    {0.75f, 0.39f, 0.32f, 0.62f, 0.10f, 0.67f}, // Acid
    {0.50f, 0.52f, 0,     0,     0.12f, 0.69f}, // Slice
    {0.25f, 0.48f, 0.39f, 0.50f, 0.10f, 0.67f}, // Crush
    {0.75f, 1.24f, 0.69f, 0.88f, 0.58f, 0.91f}  // Orbit
  };
  static_assert(sizeof(recipes) / sizeof(Recipe) == presetCount);
  Bank bank;
  Pickup character{0}, motion{0}, handVolume{0.8f}, handPitch{0.5f};
  bool first = true, lastClock = false, lastGate = false, hands = false, selecting = false;
  float savedVolume = 0, savedPitch = 0;
  float clockAge = 2, beat = 60.0f / 124;
  float lift = 0, phase = 0, filter = 0, pitch = 0.5f;
  Envelope envelope;

  void controls(const Inputs& in, float dt) {
    // Only the two-button chord should cancel the virtual hand edit.
    bank.turn(in.encoderStep);
    const Preset previous = mode();
    bank.update(in.shift, in.drop, dt);
    if (first) {
      character.value = in.c;
      motion.value = in.d;
      first = false;
    }
    if (bank.shifted() && !hands && !selecting) {
      hands = true;
      savedVolume = handVolume.value;
      savedPitch = handPitch.value;
      handVolume.select(in.c);
      handPitch.select(in.d);
    }
    // A selector chord should keep C/D CV tracking, even if a voltage
    // moved through a virtual pickup point between the two button presses.
    if (mode() != previous) {
      selecting = true;
      hands = false;
      handVolume.value = savedVolume;
      handPitch.value = savedPitch;
    }
    if (!bank.shifted()) {
      if (hands) {
        character.select(in.c);
        motion.select(in.d);
      }
      selecting = hands = false;
    }
    if (!hands) {
      character.follow(in.c);
      motion.follow(in.d);
    } else if (!in.drop) {
      handVolume.follow(in.c);
      handPitch.follow(in.d);
    }
  }

public:
  bool isShifted() const { return bank.shifted(); }
  Preset mode() const { return bank.selected; }
  bool secondLed() const { return bank.dropped; }

  Sound update(const Inputs& in, float dt) {
    controls(in, dt);
    clockAge = std::min(2.0f, clockAge + dt);
    const bool clockEdge = in.clock && !lastClock;
    if (clockEdge) {
      if (clockAge >= 0.24f && clockAge <= 1.0f &&
          std::abs(clockAge - beat) > 0.002f) beat = clockAge;
      clockAge = 0;
    }
    lastClock = in.clock;
    // Without a clock, grab the start of each played note instead of
    // sampling arbitrary rests on a free-running beat grid.
    const bool sliceStart = clockEdge || (clockAge > 1.1f && in.gate && !lastGate);
    lastGate = in.gate;
    const Recipe& r = recipes[static_cast<unsigned>(mode())];
    const bool dropped = bank.dropped;
    const float smooth = dt / (0.009f + dt);
    lift += smooth * ((dropped ? 0 : in.a) - lift);
    const float source = unit(handPitch.value + pitchOffset(in.pitchVolts));
    pitch += smooth * (source - pitch);
    const float space = dropped ? 0 : in.b * (0.2f + 0.8f * handVolume.value);
    const float env = envelope.update(in.gate, dt, lift, r.length);
    phase += dt * (0.08f + 1.42f * motion.value * motion.value);
    if (phase >= 1) phase -= 1;
    const float wave = 1 - 4 * std::abs(phase - 0.5f);
    const float movement = motion.value * wave;
    // Add pitch, envelope and movement to the baseline. Limit the sum to
    // half-scale and scale the amplitude envelope separately to 80 percent.
    float target = 0.026f + lift * (0.225f + 0.14f * pitch + 0.046f * movement)
                   + env * (0.104f + 0.074f * lift);
    if (mode() == Preset::Clean) {
      // Keep playing through the external VCA. Only CV changes the sound.
      target = 0.18f * pitch + 0.16f * character.value + 0.15f * space * env
               + lift * (0.08f + 0.055f * movement);
    }
    filter += (target - filter) * dt / (0.003f + dt);
    return {std::min(filter, 0.5f), env * 0.8f, character.value, movement, pitch,
            beat * r.beats, space * r.echo, space * r.feedback, space * r.room,
            0.46f + (r.decay - 0.46f) * space, dropped, mode(), space, motion.value, beat, sliceStart};
  }
};

} // namespace licher
