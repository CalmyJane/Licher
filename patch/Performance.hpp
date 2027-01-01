#pragma once

#include <algorithm>
#include <cmath>
#include "Bank.hpp"

namespace licher {

inline float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

struct Inputs {
  float a, b, c, d;
  bool gate, shift, drop, clock;
  int encoderStep = 0;
};

struct Sound {
  float filter, envelope;  // Positive DAC fractions, ~10 V full scale.
  float drive, motion, pitch;
  float delaySeconds, echo, feedback, room, decay;
  bool dropped;
  Preset preset;
  float amount, detail, beat;
  bool sliceStart;
  float release, intensity;
};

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
  float update(bool gate, float dt, float energy, float release) {
    if (gate && !lastGate) attacking = true;
    lastGate = gate;
    // Complete a short attack even on a one-block trigger.
    if (attacking) {
      level = unit(level + dt / 0.004f);
      if (level >= 1) attacking = false;
    } else {
      const float sustain = gate ? 0.36f + 0.49f * energy : 0;
      // Only a released gate follows the base release and energy extension.
      const float rate = gate ? dt / (0.03f + 0.18f * energy) : 5.0f * dt / release;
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
  Pickup groove{0}, duck{0}, releaseKnob{0.35f}, detail{0.5f};
  bool first = true, lastClock = false, lastGate = false, editing = false, selecting = false;
  float savedRelease = 0, savedDetail = 0;
  float clockAge = 2, beat = 60.0f / 124;
  float lift = 0, phase = 0, filter = 0, pitch = 0.5f, reduction = 0;
  Envelope envelope;

  void controls(const Inputs& in, float dt) {
    // The encoder changes sounds independently of the Shift page.
    bank.turn(in.encoderStep);
    const Preset previous = mode();
    bank.update(in.shift, in.drop, dt);
    if (first) {
      groove.value = in.c;
      duck.value = in.d;
      first = false;
    }
    if (bank.shifted() && !editing && !selecting) {
      editing = true;
      savedRelease = releaseKnob.value;
      savedDetail = detail.value;
      releaseKnob.select(in.c);
      detail.select(in.d);
    }
    // Restore both Shift settings if incoming CV crossed a pickup point
    // between pressing the two buttons of a preset selection chord.
    if (mode() != previous) {
      selecting = true;
      editing = false;
      releaseKnob.value = savedRelease;
      detail.value = savedDetail;
    }
    if (!bank.shifted()) {
      if (editing) {
        groove.select(in.c);
        duck.select(in.d);
      }
      selecting = editing = false;
    }
    if (!editing) {
      groove.follow(in.c);
      duck.follow(in.d);
    } else if (!in.drop) {
      releaseKnob.follow(in.c);
      detail.follow(in.d);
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
    // A and B already include the attenuated hand voltages in hardware.
    const float source = dropped ? 0.5f : in.a;
    pitch += smooth * (source - pitch);
    const float time = releaseKnob.value;
    const float base = 0.035f + 1.52f * time * time * time;
    const float release = base + (dropped ? 0 : r.length * lift * lift);
    const float env = envelope.update(in.gate, dt, lift, release);
    // Keep the original bank's nominal wet level (virtual volume at 80%).
    // More wet sub-octave here would push the fundamental into the limiter.
    const float space = dropped ? 0 : 0.84f * in.b;
    // Preserve independent A and B control below the last part of the build.
    const float push = unit((lift * space - 0.26f) * 1.73f);
    const float intensity = push * push;
    const float drive = 0.64f + 0.20f * lift + 0.48f * intensity;
    const float d = detail.value;
    phase += dt * (0.08f + (1.42f + 2.8f * intensity) * d * d);
    if (phase >= 1) phase -= 1;
    const float wave = 1 - 4 * std::abs(phase - 0.5f);
    const float movement = (mode() == Preset::Clean || mode() == Preset::Dub)
                             ? d * wave : 0;
    // Add pitch, envelope and movement to the baseline. Limit the sum to
    // half-scale and scale the amplitude envelope separately to 80 percent.
    float target = 0.026f + lift * (0.225f + 0.14f * pitch + 0.046f * movement)
                   + env * (0.104f + 0.074f * lift);
    if (mode() == Preset::Clean) {
      // Keep playing through the external VCA. Only CV changes the sound.
      target = 0.18f * pitch + 0.18f * space * env
               + lift * (0.10f + 0.085f * movement);
    }
    // The panel spans 10 V. Motion uses 0..5 V, so half travel is full
    // modulation. C adds to the cutoff even on sustained notes. Positive
    // D ducks the VCA without opening it at rest or muting a held note.
    const float slew = dt / (0.003f + dt);
    // Drop clears the build, but the external groove and ducking keep
    // following C and D without resetting their smoothing.
    const float accent = unit(2 * groove.value);
    const float depth = unit(2 * duck.value);
    filter += (std::min(0.5f, target + 0.5f * accent) - filter) * slew;
    reduction += (0.85f * depth - reduction) * slew;
    const float feedback = std::min(0.94f, (space + 0.34f * intensity) * r.feedback);
    const float room = std::min(1.0f, space + 0.16f * intensity);
    return {std::min(filter, 0.5f), env * 0.8f * (1 - reduction), drive, movement, pitch,
            beat * r.beats, space * r.echo, feedback, room * r.room,
            0.46f + (r.decay - 0.46f) * room, dropped, mode(), space, d, beat,
            sliceStart, release, intensity};
  }
};

} // namespace licher
