#pragma once

#include "DelayLine.hpp"
#include "Performance.hpp"

namespace licher {

// One shared history buffer. Only the selected algorithm runs. Changes
// are crossfaded by Effects, and clear() invalidates all previous samples.
class Voices {
  const float sr;
  Line history;
  Line& capture;
  float amount = 0, detail = 0;

  struct State {
    float phase = 0, low = 0, other = 0;
    float peak = 0, polarity = -1;
    bool positive = false;
    float hold = 0, sliceAge = 0, position = 0, span = 0;
    unsigned repeat = 0;
  } v;

  static float wrap(float x) { return x >= 1 ? x - 1 : x; }
  static float triangle(float p) { return 1 - 4 * std::abs(p - 0.5f); }
  static float clip(float x) { return x / (1 + std::abs(x)); }
  static float sine(float phase) {
    // Smooth parabolic approximation with zeros at 0, 0.5 and 1.
    const float x = 2 * phase - 1;
    const float y = 4 * x * (1 - std::abs(x));
    return y * (0.775f + 0.225f * std::abs(y));
  }

  Stereo sub(float x, float pitch) {
    // Hysteresis keeps weak harmonics from repeatedly clocking the
    // octave divider. The follower prevents a held DC level between notes.
    v.low += (1050 / sr) * (x - v.low);
    v.peak = std::max(std::abs(v.low), v.peak * (1 - 32 / sr));
    const float edge = 0.25f * v.peak + 0.0006f;
    if (v.low > edge && !v.positive) {
      v.polarity = -v.polarity;
      v.positive = true;
    } else if (v.low < -edge) {
      v.positive = false;
    }
    const float cutoff = (320 + 2200 * detail * detail + 2300 * pitch * pitch) / sr;
    v.other += cutoff * (v.polarity * v.peak - v.other);
    const float bass = clip(v.other * (1.3f + 1.6f * pitch));
    return {bass, bass};
  }

  Stereo reese(float x, float pitch) {
    // Detune only the upper band so collapsing to mono keeps a solid root.
    v.low += (780 / sr) * (x - v.low);
    const float high = x - v.low;
    history.push(high);
    v.phase = wrap(v.phase + (0.11f + 2.4f * detail * detail) / sr);
    const float width = sr * (0.0005f + 0.0048f * pitch);
    const float center = 0.011f * sr;
    const float left = history.tap(center + width * sine(v.phase));
    const float right = history.tap(center + width * sine(wrap(v.phase + 0.41f)));
    return {left, right};
  }

  Stereo pluck(float x, float pitch, float damping) {
    // Fractional comb. The total feedback including interpolation and
    // damping is below unity for the full travel of every control.
    const float hz = (82 + 1100 * pitch * pitch) * (0.70f + 0.60f * detail);
    const float tap = history.tap(sr / hz);
    v.low += (0.16f + 0.78f * damping) * (tap - v.low);
    history.push(clip(0.75f * x + (0.69f + 0.265f * amount) * v.low));
    return {1.15f * v.low, 1.15f * v.low};
  }

  Stereo bloom(float x, float pitch) {
    // Two overlapping read heads move faster than the write head. Zero
    // gain at each wrap prevents the grain boundary becoming a click.
    history.push(x);
    const float window = 0.056f * sr;
    v.phase = wrap(v.phase + (0.12f + 1.76f * pitch) / window);
    const float p = v.phase, q = wrap(p + 0.5f);
    const float weight = 0.5f + 0.5f * triangle(p);
    const float a = history.tap(2 + window * (1 - p));
    const float b = history.tap(2 + window * (1 - q));
    const float shimmer = (a * weight + b * (1 - weight)) * (0.18f + detail);
    return {shimmer, shimmer};
  }

  Stereo acid(float x, float pitch, float env, float resonance) {
    // Topology-preserving state variable filter, with bounded resonance.
    const float sweep = unit(0.05f + 0.71f * pitch + detail * env);
    const float g = (220 + 13900 * sweep * sweep) / sr;
    const float k = 1.6f - 1.49f * resonance;
    const float band = (v.low + g * (x - v.other)) / (1 + g * (g + k));
    const float low = v.other + g * band;
    v.low = 2 * band - v.low;
    v.other = 2 * low - v.other;
    const float wah = clip(1.7f * band + 0.6f * low);
    return {wah, wah};
  }

  Stereo slice(float x, const Sound& s) {
    // Play and capture the first slice ON the beat. A short staccato note
    // often has only silence immediately before the beat.
    capture.push(x);
    if (v.span == 0 || v.sliceAge >= sr * s.beat) {
      const int division = 2 << std::min(3, int(4 * s.character));
      v.span = sr * s.beat / division;
      v.position = v.sliceAge = 0;
      v.repeat = 0;
    }
    const float speed = s.pitch < 0.5f ? 0.5f + s.pitch : 2 * s.pitch;
    const float opened = v.span * (0.18f + 0.82f * detail);
    const float remaining = std::min(sr * s.beat - v.sliceAge, opened - v.position);
    const float ramp = unit(std::min(v.position, remaining) / (0.002f * sr));
    const float tap = v.repeat ? capture.tap(1 + v.sliceAge - v.position) : x;
    const float sample = 1.32f * tap * ramp;
    ++v.sliceAge;
    v.position += v.repeat ? speed : 1;
    if (v.position >= v.span) {
      v.position -= v.span;
      ++v.repeat;
    }
    return v.repeat & 1 ? Stereo{0.56f * sample, sample} : Stereo{sample, 0.56f * sample};
  }

  Stereo crush(float x, float pitch, float fold) {
    v.phase += (480 + 19500 * pitch * pitch) / sr;
    if (v.phase >= 1) {
      v.phase -= 1;
      const float phase = 0.25f + x * (0.35f + 3.8f * fold * fold);
      const float folded = triangle(phase - std::floor(phase));
      const int bits = 11 - int(8 * detail + 0.5f);
      const float levels = float(1 << (bits - 1));
      v.hold = std::round(folded * levels) / levels;
    }
    // DC rejection is important for asymmetric held samples.
    v.low += (120 / sr) * (v.hold - v.low);
    const float grit = 0.36f * (v.hold - v.low);
    return {grit, grit};
  }

  Stereo orbit(float x, float pitch, float shape) {
    v.phase = wrap(v.phase + (8 + 1670 * pitch * pitch * pitch) / sr);
    const float l = sine(v.phase);
    const float r = sine(wrap(v.phase + 0.47f * detail));
    const float edge = 12 * shape * shape;
    return {x * l * (1 + edge) / (1 + edge * std::abs(l)),
            x * r * (1 + edge) / (1 + edge * std::abs(r))};
  }

public:
  // Slice has no ping-pong delay. Reuse its one-second buffer for capture
  // so the entire 48 kHz bank fits in the M7's on-chip RAM.
  Voices(float rate, Line& scratch)
      : sr(rate), history(int(0.06f * rate) + 4), capture(scratch) {}

  void clear() {
    v = State{};
    amount = detail = 0;
    history.clear();
    capture.clear();
  }

  void begin(const Sound& s) {
    if (s.sliceStart) v.span = 0;
  }

  Stereo process(float dry, const Sound& s, float character) {
    if (s.preset == Preset::Dub) return {dry, dry};
    amount += (180 / sr) * (s.amount - amount);
    detail += (140 / sr) * (s.detail - detail);
    if (s.amount == 0 && amount < 0.0001f) {
      if (amount > 0) clear();
      return {dry, dry};
    }
    Stereo wet{};
    float retain = 0.6f;
    switch (s.preset) {
      case Preset::Sub:   wet = sub(dry, s.pitch); retain = 0.81f; break;
      case Preset::Reese: wet = reese(dry, s.pitch); retain = 0.92f; break;
      case Preset::Pluck: wet = pluck(dry, s.pitch, character); retain = 0.9f; break;
      case Preset::Bloom: wet = bloom(dry, s.pitch); retain = 0.85f; break;
      case Preset::Acid:  wet = acid(dry, s.pitch, s.envelope, character); retain = 0.33f; break;
      case Preset::Slice: wet = slice(dry, s); retain = 0; break;
      case Preset::Crush: wet = crush(dry, s.pitch, character); retain = 0.16f; break;
      case Preset::Orbit: wet = orbit(dry, s.pitch, character); retain = 0; break;
      default: return {dry, dry};
    }
    const float direct = dry * (1 - (1 - retain) * amount);
    return {direct + amount * wet.l, direct + amount * wet.r};
  }
};

} // namespace licher
