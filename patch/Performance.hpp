#pragma once

#include <algorithm>
#include <cmath>

namespace licher {

inline float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

struct Inputs {
  float a, b, c, d;
  bool gate, shift, drop, clock;
  float pitchVolts = 0;
};

struct Sound {
  float filter, envelope;  // Positive DAC fractions, ~10 V full scale.
  float character, motion, pitch;
  float delaySeconds, echo, feedback, room, decay;
  bool dropped;
};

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
public:
  enum Mode { Dub, Pluck, Bloom };
private:
  struct Recipe { float beats, length, echo, feedback, room, decay; };
  static constexpr Recipe recipes[] = {
    {0.75f, 0.95f, 0.76f, 0.80f, 0.32f, 0.85f},  // dotted eighth
    {0.50f, 0.32f, 0.49f, 0.53f, 0.18f, 0.70f},
    {1.00f, 1.65f, 0.41f, 0.63f, 0.78f, 0.93f}
  };
  Mode selected = Dub;
  Switch shift, second;
  Pickup character{0}, motion{0}, handVolume{0.8f}, handPitch{0.5f};
  bool first = true, dropped = false, external = false;
  bool chord = false, lastClock = false;
  float held = 0, pulses = 0, clockAge = 2, beat = 60.0f / 124;
  float lift = 0, phase = 0, filter = 0, pitch = 0.5f;
  Envelope envelope;

  void controls(const Inputs& in, float dt) {
    const bool pageChange = shift.changed(in.shift, dt);
    if (second.changed(in.drop, dt)) {
      if (second.down) {
        chord = shift.down;
        held = 0;
        if (!chord) dropped = !dropped;
      } else if (chord && held < 1.5f) {
        selected = static_cast<Mode>((selected + 1) % 3);
        pulses = (selected + 1) * 0.24f;
      }
    }
    bool sourceChange = false;
    if (chord && shift.down && second.down && held < 1.5f) {
      held += dt;
      if (held >= 1.5f) {
        external = !external;
        sourceChange = true;
        pulses = (external ? 4 : 1) * 0.24f;
      }
    }
    pulses = std::max(0.0f, pulses - dt);
    if (first) {
      character.value = in.c;
      motion.value = in.d;
      first = false;
    }
    if (sourceChange || pageChange) {
      character.select(in.c);
      handVolume.select(in.c);
      motion.select(in.d);
      handPitch.select(in.d);
    }
    // With a real Etherwave the C jack carries volume. Lock the character
    // setting captured on entry so the voltage doesn't also drive distortion.
    if (!external) {
      if (shift.down) handVolume.follow(in.c);
      else character.follow(in.c);
    }
    if (!shift.down) motion.follow(in.d);
    else if (!external) handPitch.follow(in.d);
  }

public:
  bool isShifted() const { return shift.down; }
  bool isExternal() const { return external; }
  Mode mode() const { return selected; }
  bool secondLed() const {
    return pulses > 0 ? std::fmod(pulses, 0.24f) > 0.12f : dropped;
  }

  Sound update(const Inputs& in, float dt) {
    controls(in, dt);
    clockAge = std::min(2.0f, clockAge + dt);
    if (in.clock && !lastClock) {
      if (clockAge >= 0.24f && clockAge <= 1.0f &&
          std::abs(clockAge - beat) > 0.002f) beat = clockAge;
      clockAge = 0;
    }
    lastClock = in.clock;
    const Recipe& r = recipes[selected];
    const float smooth = dt / (0.009f + dt);
    lift += smooth * ((dropped ? 0 : in.a) - lift);
    const float source = external ? unit((in.pitchVolts + 2.5f) / 7) : handPitch.value;
    pitch += smooth * (source - pitch);
    const float volume = external ? in.c : handVolume.value;
    const float space = dropped ? 0 : in.b * (0.2f + 0.8f * volume);
    const float env = envelope.update(in.gate, dt, lift, r.length);
    phase += dt * (0.08f + 1.42f * motion.value * motion.value);
    if (phase >= 1) phase -= 1;
    const float wave = 1 - 4 * std::abs(phase - 0.5f);
    const float movement = motion.value * wave;
    // Add pitch, envelope and movement to the baseline. Limit the sum to
    // half-scale and scale the amplitude envelope separately to 80 percent.
    const float target = 0.026f + lift * (0.225f + 0.14f * pitch + 0.046f * movement)
                         + env * (0.104f + 0.074f * lift);
    filter += (target - filter) * dt / (0.003f + dt);
    return {std::min(filter, 0.5f), env * 0.8f, character.value, movement, pitch,
            beat * r.beats, space * r.echo, space * r.feedback, space * r.room,
            0.46f + (r.decay - 0.46f) * space, dropped};
  }
};

} // namespace licher
