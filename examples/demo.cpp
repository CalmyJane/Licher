// Render a 60-second stereo WAV without MIDI, hardware or external samples.
// Use the same phrase on digits 0 through 9. Each six-second section
// builds with A and B, then taps Drop on the downbeat at four seconds.
#include "Effects.hpp"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>

namespace {
constexpr int rate = 48000;
constexpr int frames = 32;
constexpr int blocksPerSecond = rate / frames;
constexpr int seconds = 6;

void littleEndian(std::ostream& out, uint32_t value, int bytes) {
  while (bytes--) {
    out.put(static_cast<char>(value & 255));
    value >>= 8;
  }
}

void writeHeader(std::ostream& out) {
  constexpr unsigned size = rate * seconds * licher::presetCount * 4;
  out.write("RIFF", 4);
  littleEndian(out, size + 36, 4);
  out.write("WAVEfmt ", 8);
  littleEndian(out, 16, 4);
  littleEndian(out, 1, 2); // linear PCM
  littleEndian(out, 2, 2);
  littleEndian(out, rate, 4);
  littleEndian(out, rate * 4, 4);
  littleEndian(out, 4, 2);
  littleEndian(out, 16, 2);
  out.write("data", 4);
  littleEndian(out, size, 4);
}

// A simple saw/pulse bass, two low-pass stages and a VCA. Both control
// signals come from Licher. This is a synthetic source, not a recording.
struct Bass {
  float phase = 0, low1 = 0, low2 = 0, hz = 55, env = 0, cutoff = 0;
  float sample(const licher::Sound& s) {
    phase += hz / rate;
    if (phase >= 1) phase -= 1;
    const float osc = (phase - 0.5f) * 1.3f + 0.35f * std::sin(6.2831853f * phase - 3.14159265f)
                      + (phase > 0.55f ? 0.19f : -0.19f);
    cutoff += 0.04f * (0.013f + 1.23f * s.filter * s.filter - cutoff);
    env += 0.12f * (s.envelope - env);
    low1 += cutoff * (osc - low1);
    low2 += cutoff * (low1 - low2);
    return 0.53f * env * low2;
  }
};

void render(std::ostream& out, unsigned digit) {
  using namespace licher;
  constexpr int notes[] = {0, -1, 0, 12, -1, 7, 0, -1, 0, 0, -1, 3, 7, -1, 10, -1};
  constexpr float detail[] = {0.66f, 0.73f, 0.62f, 0.70f, 0.42f, 0.79f, 0.91f, 0.64f, 0.76f, 0.76f};
  constexpr float dt = 1.0f / blocksPerSecond;
  Performance panel;
  Effects fx(rate);
  Bass bass;
  Inputs in{0.12f, 0.12f, 0, 0, false, false, false, false};
  while (static_cast<unsigned>(panel.mode()) != digit) {
    in.encoderStep = 1;
    panel.update(in, dt);
  }
  in.encoderStep = 0;
  // Set release and detail via Shift, then pick both offsets up at zero.
  in.shift = true;
  for (int i = 0; i < 12; ++i) panel.update(in, dt);
  in.c = in.d = 1;
  panel.update(in, dt);
  in.c = 0.37f;
  in.d = detail[digit];
  panel.update(in, dt);
  in.shift = false;
  for (int i = 0; i < 12; ++i) panel.update(in, dt);
  in.c = in.d = 0;
  for (int k = 0; k < seconds * blocksPerSecond; ++k) {
    const float t = float(k) / blocksPerSecond;
    in.a = in.b = 0.12f + 0.88f * unit((t - 0.75f) / 2.4f);
    in.drop = k >= 6000 && k < 6060;
    in.clock = k % 750 < 24; // 120 BPM
    const int pos = k * frames / 6000;
    const int note = notes[pos % 16];
    in.gate = note >= 0 && k * frames % 6000 < (pos % 8 == 0 ? 5200 : 3450);
    if (note >= 0) bass.hz = 55 * std::pow(2.f, note / 12.f);
    const auto sound = panel.update(in, dt);
    float left[frames], right[frames]{};
    for (auto& sample : left) sample = bass.sample(sound);
    fx.render(left, right, frames, sound);
    for (int i = 0; i < frames; ++i) {
      const float fade = unit((seconds - t - float(i) / rate) * 25);
      for (float x : {left[i], right[i]}) {
        assert(std::isfinite(x) && std::abs(x) < 0.5f);
        littleEndian(out, uint16_t(int16_t(x * fade * 45000)), 2);
      }
    }
  }
}
} // namespace

int main() {
  std::ofstream out("build/Licher-demo.wav", std::ios::binary);
  if (!out) {
    std::cerr << "Create build/ and run from the project root.\n";
    return 1;
  }
  writeHeader(out);
  for (unsigned i = 0; i < licher::presetCount; ++i) render(out, i);
  out.close();
  return out ? 0 : 1;
}
