#pragma once
#include <cmath>
#include "Bank.hpp"
#include "Grooves.hpp"

namespace motion {

struct Controls {
  float a, b, c, d;
  float pitchVolts, volumeVolts;
  bool clock, buttonA, buttonB;
  int turn;
};

struct Outputs {
  float pitch, volume; // F and G, fractions of full scale
  float grooveVolts, lfoVolts;
  bool ledA, ledB;
  unsigned digit;
};

class Button {
  licher::Switch contact;
  float held = 0, flash = 0;
  bool consumed = false;

public:
  bool inverted = false;
  bool tap(bool raw, float dt) {
    flash = std::max(0.f, flash - dt);
    if (contact.changed(raw, dt)) {
      if (!contact.down) return !consumed;
      held = 0;
      consumed = false;
    }
    if (contact.down && !consumed && (held += dt) >= 2.f) {
      consumed = true;
      inverted = !inverted;
      flash = 1.f;
    }
    return false;
  }
  bool led(bool normal) const {
    if (flash <= 0) return normal;
    const float t = 1.f - flash;
    if (!inverted) return t >= 0.06f && t < 0.52f;
    return t >= 0.06f && t < 0.78f && int((t - 0.06f) / 0.12f) % 2 == 0;
  }
};

inline float triangle(float phase) {
  return 1.f - std::abs(2.f * phase - 1.f);
}
inline float smooth(float x) { return x * x * (3.f - 2.f * x); }
inline float wrap(float x) { return x - int(x); } // non-negative phases

// C sweeps 1/32 Hz to 8 Hz in octaves. Interpolate within each octave.
inline float rate(float c) {
  const float oct = 8.f * clip(c);
  const unsigned n = unsigned(oct);
  return float(1u << n) * (1.f + (oct - n)) / 32.f;
}

inline float waveform(unsigned preset, float p, float slow, float d) {
  const float t = triangle(p);
  const float curve = smooth(t);
  const float drift = smooth(triangle(slow));
  switch (preset) {
    case 0: return mix(curve, smooth(smooth(curve)), d); // soft sine to square
    case 1: { // skew triangle
      const float peak = 0.12f + 0.76f * d;
      return p < peak ? p / peak : (1.f - p) / (1.f - peak);
    }
    case 2: return mix(p, p * p * p, d); // rise
    case 3: return mix(1.f - p, (1.f - p) * (1.f - p) * (1.f - p), d);
    case 4: return p < (0.08f + 0.84f * d) ? 1.f : 0.f;
    case 5: return smooth(triangle(wrap(p + 0.85f * d * drift))); // phase drift
    case 6: return std::max(curve, d * smooth(triangle(wrap(2.f * p))));
    case 7: return mix(curve, smooth(triangle(wrap(3.f * p))), d * drift);
    case 8: { // stepped triangle
      const int steps = 2 + int(14.f * d);
      return float(int(t * steps + 0.5f)) / steps;
    }
    default: return curve * (1.f - d * smooth(triangle(wrap(5.f * p + slow))));
  }
}

class Motion {
  Button aKey, bKey;
  bool wasHigh = false, armed = false, started = false, first = true;
  unsigned next = 0;
  float period = 0.125f, age = 4, peak = 0, lengthDisplay = 0;
  float phase = 0, slow = 0, a = 0, b = 0, c = 0, d = 0;
  float pitch = 0, volume = 0, pulse = 0, wave = 0;
  bool downbeat = false;

  unsigned display() const {
    if (lengthDisplay <= 0) return preset;
    if (length < 10) return length;
    return lengthDisplay > 0.5f ? length / 10 : length % 10;
  }

public:
  unsigned preset = 0, length = 16;
  Outputs update(const Controls& in, float dt) {
    const float slewing = first ? 1.f : dt / (0.012f + dt);
    first = false;
    a = mix(a, clip(in.a), slewing);
    b = mix(b, clip(in.b), slewing);
    c = mix(c, clip(in.c), slewing);
    d = mix(d, clip(in.d), slewing);
    lengthDisplay = std::max(0.f, lengthDisplay - dt);
    if (in.turn) {
      preset = (preset + (in.turn > 0 ? 1 : 9)) % 10;
      lengthDisplay = 0;
    }
    if (aKey.tap(in.buttonA, dt)) armed = true;
    if (bKey.tap(in.buttonB, dt)) {
      length = length == 64 ? 4 : length * 2;
      next %= length;
      lengthDisplay = 1.f;
    }

    // One external rising edge = one step. No internal clock or catch-up
    // during rests. A short tap queues step one for the very next edge.
    age = std::min(4.f, age + dt);
    if (in.clock && !wasHigh) {
      if (started && age >= 0.012f && age < 2.f)
        period = mix(period, age, 0.55f);
      if (armed) next = 0;
      armed = false;
      started = true;
      downbeat = next == 0;
      peak = groove(preset, length, next, a, b);
      next = (next + 1) % length;
      age = 0;
    }
    wasHigh = in.clock;
    constexpr float widths[] = {0.91f, 1.f, 0.66f, 0.8f, 0.95f, 1.15f, 0.48f, 0.72f, 1.2f, 0.58f};
    const float decay = clip(1.f - age / (period * widths[preset]));
    pulse = mix(pulse, peak * decay * decay, dt / (0.0015f + dt));

    const float delta = dt * rate(c);
    phase = wrap(phase + delta);
    slow = wrap(slow + 0.381966f * delta);
    wave = mix(wave, clip(waveform(preset, phase, slow, d)), dt / (0.003f + dt));

    const float p = clip((in.pitchVolts + 2.5f) / 7.f);
    const float v = clip(in.volumeVolts / 10.f);
    const float glide = dt / (0.009f + dt);
    pitch = mix(pitch, aKey.inverted ? 1.f - p : p, glide);
    volume = mix(volume, bKey.inverted ? 1.f - v : v, glide);
    return {pitch, volume, 5.f * pulse, 5.f * wave,
            aKey.led(armed || (downbeat && age < 0.065f)),
            bKey.led(age < 0.028f), display()};
  }
};

} // namespace motion
