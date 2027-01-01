#pragma once
#include <cmath>
#include "Gesture.hpp"
#include "Grooves.hpp"

namespace motion {

struct Controls {
  float a, b, c, d;
  float pitchVolts, volumeVolts;
  bool clock, buttonA, buttonB;
  int turn;
  bool patchDown = false;
};

struct Outputs {
  float pitch, volume; // F and G, fractions of full scale
  float leftVolts, rightVolts;
  bool ledA, ledB;
  unsigned digit;
  bool blank;
};

inline float triangle(float phase) {
  return 1.f - std::abs(2.f * phase - 1.f);
}
inline float smooth(float x) { return x * x * (3.f - 2.f * x); }
inline float wrap(float x) { return x - int(x); } // non-negative phases

// Rate sweeps 1/32 Hz to 8 Hz in octaves. Interpolate within each octave.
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

enum class Source { DC, Pattern, Lfo, FreeRandom, ClockRandom };
struct Lane { Source source; unsigned family = 0; };
struct Mode { Lane left, right; };
inline constexpr Mode modes[] = {
  {{Source::DC},          {Source::DC}},
  {{Source::Pattern, 0},  {Source::Pattern, 1}},
  {{Source::Pattern, 0},  {Source::Lfo, 0}},
  {{Source::Lfo, 1},      {Source::Lfo, 0}},
  {{Source::Pattern, 2},  {Source::ClockRandom}},
  {{Source::FreeRandom},  {Source::Pattern, 3}},
  {{Source::Lfo, 2},      {Source::ClockRandom}},
  {{Source::FreeRandom},  {Source::Lfo, 3}},
  {{Source::FreeRandom},  {Source::ClockRandom}},
  {{Source::Lfo, 4},      {Source::Pattern, 4}}
};

class Generator {
  uint32_t seed;
  unsigned countdown = 0;
  float phase = 0, slow = 0, peak = 0, value = 0, random = 0.5f;

  void draw() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    random = float(seed >> 8) / 16777215.f;
  }

public:
  explicit Generator(uint32_t initial) : seed(initial) {}

  float update(Lane lane, float x, float y, const Transport& clock,
               unsigned length, unsigned index, bool changed, float dt) {
    const unsigned f = lane.family;
    float target = 0, lag = 0.003f;
    if (changed) { peak = 0; countdown = 0; }
    switch (lane.source) {
      case Source::DC:
        target = clip(x + 0.1f * (y - 0.5f));
        break;
      case Source::Pattern: {
        // Eight anchors per knob. At the end of the variation sweep,
        // crossfade into the corresponding phrase from the second book.
        constexpr float widths[] = {0.91f, 1.f, 0.66f, 0.8f, 0.95f, 1.15f, 0.48f, 0.72f, 1.2f, 0.58f};
        const float blend = smooth(clip(6.f * x - 5.f));
        if (clock.edge) {
          const float variation = x <= 2.f/3 ? x : std::min(1.f, 2.f*x - 2.f/3);
          peak = mix(groove(f, length, index, variation, y),
                     groove(f + 5, length, index, 1.f/3, y), blend);
        }
        const float width = mix(widths[f], widths[f + 5], blend);
        const float decay = clip(1.f - clock.age / (clock.period * width));
        target = peak * decay * decay;
        lag = 0.0015f;
        break;
      }
      case Source::Lfo: {
        const float delta = dt * rate(x);
        phase = wrap(phase + delta);
        slow = wrap(slow + 0.381966f * delta);
        target = mix(waveform(f, phase, slow, y), waveform(f + 5, phase, slow, y),
                     smooth(clip(3.f * y - 2.f)));
        break;
      }
      case Source::FreeRandom: {
        phase += dt * rate(x);
        if (phase >= 1.f || changed) { phase = wrap(phase); draw(); }
        target = random;
        lag = 0.0015f + y*y * 0.45f / rate(x);
        break;
      }
      case Source::ClockRandom: {
        constexpr unsigned steps[] = {1, 2, 3, 4, 6, 8, 12, 16};
        const unsigned interval = steps[unsigned(7.f * (1.f - x) + 0.5f)];
        if (clock.edge) {
          if (!index || !countdown) { draw(); countdown = interval; }
          --countdown;
        }
        target = random;
        lag = 0.0015f + y*y * 0.45f * clock.period * interval;
        break;
      }
    }
    value = mix(value, clip(target), dt / (lag + dt));
    return 5.f * clip(value);
  }
};

class Motion {
  Generator left{0x71a51923u}, right{0x93ca2b4du};
  Transport clock;
  licher::Switch patchButton;
  float patchHeld = 0;
  bool armed = false, first = true, downbeat = false, invertState = false;
  unsigned next = 0;
  float lengthDisplay = 0, invertDisplay = 0;
  float a = 0, b = 0, c = 0, d = 0;

  unsigned display() const {
    if (invertDisplay > 0) return invertState ? 1 : 0;
    if (lengthDisplay <= 0) return preset;
    if (length < 10) return length;
    return lengthDisplay > 0.5f ? length / 10 : length % 10;
  }

public:
  Gesture pitch, volume;
  unsigned preset = 2, length = 16;
  explicit Motion(Tape (&tapes)[2]) : pitch(tapes[0]), volume(tapes[1]) {}

  Outputs update(const Controls& in, float dt) {
    const float slewing = first ? 1.f : dt / (0.012f + dt);
    first = false;
    a = mix(a, clip(in.a), slewing);
    b = mix(b, clip(in.b), slewing);
    c = mix(c, clip(in.c), slewing);
    d = mix(d, clip(in.d), slewing);
    const auto now = clock.update(in.clock, dt);
    const float p = pitch.update(in.buttonA, clip((in.pitchVolts + 2.5f) / 7.f), now, dt);
    const float v = volume.update(in.buttonB, clip(in.volumeVolts / 10.f), now, dt);
    const auto old = modes[preset];
    lengthDisplay = std::max(0.f, lengthDisplay - dt);
    invertDisplay = std::max(0.f, invertDisplay - dt);
    if (in.turn) {
      preset = (preset + (in.turn > 0 ? 1 : 9)) % 10;
      lengthDisplay = invertDisplay = 0;
    }
    if (pitch.toggled || volume.toggled) {
      invertState = pitch.toggled ? pitch.inverted : volume.inverted;
      invertDisplay = 0.6f;
      lengthDisplay = 0;
    }
    if (pitch.tap) armed = true;
    // Read the physical switch independently of the host's slot counter.
    // Act once on release. Long holds belong to OpenWare's settings menu.
    const bool patchChanged = patchButton.changed(in.patchDown, dt);
    if (patchButton.down) {
      patchHeld = patchChanged ? 0.f : patchHeld + dt;
    } else if (patchChanged && patchHeld < 1.f) {
      length = length == 64 ? 4 : length * 2;
      next %= length;
      invertDisplay = 0;
      lengthDisplay = 1.f;
    }
    if (clock.edge) {
      if (armed) next = 0;
      armed = false;
      downbeat = next == 0;
    }
    const auto mode = modes[preset];
    const auto changed = [](Lane x, Lane y) { return x.source != y.source || x.family != y.family; };
    const float l = left.update(mode.left, a, b, clock, length, next,
                                changed(mode.left, old.left), dt);
    const bool pattern = mode.right.source == Source::Pattern;
    const float r = right.update(mode.right, pattern ? d : c, pattern ? c : d, clock, length,
                                 next, changed(mode.right, old.right), dt);
    if (clock.edge) next = (next + 1) % length;
    return {p, v, l, r,
            pitch.led(armed || (downbeat && clock.age < 0.065f), now),
            volume.led(clock.age < 0.028f, now), display(),
            invertDisplay > 0 && int(invertDisplay / 0.15f) % 2 == 0};
  }
};

} // namespace motion
