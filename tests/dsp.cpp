#include "Effects.hpp"
#include "Display.hpp"
#include "Encoder.hpp"
#include "Motion.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace licher;
constexpr int block = 32;
constexpr float sr = 48000;

struct Rig {
  Performance panel;
  Inputs in{1, 1, 0, 0, false, false, false, false};

  Sound tick(int count = 1) {
    Sound s{};
    for (int i = 0; i < count; ++i) {
      s = panel.update(in, block / sr);
      assert(s.filter >= 0 && s.filter <= 0.5f);
      assert(s.envelope >= 0 && s.envelope <= 0.8f);
    }
    return s;
  }
  void tap(bool shift) {
    in.shift = shift;
    tick(12);
    in.drop = true;
    tick(50);
    in.drop = false;
    tick(12);
    in.shift = false;
    tick(12);
  }
  void choose(Preset mode) {
    for (unsigned i = 0; i < presetCount && panel.mode() != mode; ++i) tap(true);
    assert(panel.mode() == mode);
  }
  void edit(float secondsKnob, float detail) {
    const auto normal = in;
    in.shift = true;
    tick(12);
    for (float end : {0.f, 1.f}) {
      in.c = in.d = end;
      tick();
    }
    in.c = secondsKnob;
    in.d = detail;
    tick();
    in.shift = false;
    tick(12);
    in = normal;
    tick(80);
  }
};

void envelopeAndDrop() {
  Rig low, high;
  low.in.a = 0;
  assert(low.tick(200).filter < high.tick(200).filter);
  low.in.gate = high.in.gate = true;
  low.tick();
  high.tick();
  low.in.gate = high.in.gate = false;
  assert(low.tick(6).envelope > 0.75f);
  assert(high.tick(6).envelope > 0.75f);
  assert(low.tick(240).envelope < 0.001f);
  assert(high.tick(240).envelope > 0.3f);
  high.in.gate = true;
  assert(high.tick(3000).envelope > 0.65f);
  assert(!high.panel.isShifted());
  high.in.drop = true;
  assert(!high.tick(3).dropped); // contact bounce
  high.in.drop = false;
  high.tick(10);
  high.tap(false);
  auto dry = high.tick(300);
  assert(dry.dropped && dry.room == 0 && dry.echo == 0 && high.panel.secondLed());
  assert(dry.filter < 0.1f && std::abs(dry.envelope - 0.288f) < 0.002f);
  high.tap(false);
  assert(!high.tick().dropped && high.tick().echo > 0.6f);
  high.in.gate = false;
  assert(high.tick(5000).envelope == 0);
}

void releaseRange() {
  for (unsigned n = 0; n < presetCount; ++n) {
    Rig r;
    r.in.a = 0;
    r.choose(static_cast<Preset>(n));
    for (float c : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {
      r.edit(c, 0.5f);
      const float seconds = 0.035f + 1.52f * c * c * c;
      r.in.gate = true;
      const auto held = r.tick(450);
      assert(std::abs(held.release - seconds) < 0.0001f);
      assert(std::abs(held.envelope - 0.288f) < 0.001f);
      r.in.gate = false;
      auto tail = r.tick(int(seconds * sr / block + 0.5f));
      const float ratio = tail.envelope / held.envelope;
      assert(ratio > 0.006f && ratio < 0.009f);
    }
    r.edit(0.5f, 0.5f);
    r.in.a = 1;
    auto build = r.tick(400);
    assert(build.release > 0.54f && build.intensity > 0.99f);
    r.tap(false);
    auto base = r.tick();
    assert(base.dropped && base.intensity == 0 && base.amount == 0);
    assert(std::abs(base.release - 0.225f) < 0.0001f);
    r.edit(1, 0.5f);
    assert(std::abs(r.tick().release - 1.555f) < 0.0001f);
    r.tap(false);
    assert(r.tick(200).release > 1.87f);
  }
}

void shiftAndHands() {
  Rig r;
  r.in.a = 0;
  r.in.b = 0.65f;
  auto initial = r.tick(300);
  r.in.shift = true;
  r.tick(12);
  r.in.c = r.in.d = 0.2f;
  r.in.b = 0.75f;
  auto before = r.tick();
  assert(before.echo > initial.echo && before.detail == initial.detail);
  assert(before.release == initial.release);
  r.in.d = 0.9f;
  r.in.c = 0.7f;
  auto caught = r.tick(150);
  assert(caught.release > initial.release + 0.45f && caught.detail == 0.9f);
  assert(caught.envelope == 0 && caught.filter < 0.03f);
  r.in.shift = false;
  r.tick(12);
  r.in.c = r.in.d = 0.4f;
  assert(r.tick(100).filter < 0.03f); // no jump before returning to zero
  r.in.c = r.in.d = 0;
  r.tick();
  r.in.c = 0.1f;
  auto normal = r.tick(100);
  assert(normal.detail == caught.detail && normal.release == caught.release);
  assert(normal.filter > 0.12f);
  r.in.a = 1;
  r.in.b = 0.15f;
  auto changed = r.tick(300);
  assert(changed.pitch > 0.999f && changed.amount == 0.15f * 0.84f);
  r.in.encoderStep = 1;
  assert(r.tick().preset == Preset::Sub);
  r.in.encoderStep = -1;
  assert(r.tick().preset == Preset::Dub);
  r.in.encoderStep = 0;
  assert(r.tick(200).detail == caught.detail && r.tick().pitch > 0.99f);
}

void motionPair() {
  for (unsigned n = 0; n < presetCount; ++n) {
    Rig r;
    r.in.a = r.in.b = 0;
    r.choose(static_cast<Preset>(n));
    r.in.gate = true;
    const auto held = r.tick(1500);
    r.in.c = 0.25f;
    const auto mid = r.tick(150);
    assert(std::abs(mid.filter - held.filter - 0.25f) < 0.001f);
    assert(mid.envelope == held.envelope && mid.release == held.release);
    r.in.c = r.in.d = 0.5f;
    const auto full = r.tick(150);
    assert(full.filter > 0.499f);
    assert(std::abs(full.envelope / held.envelope - 0.15f) < 0.001f);
    r.in.c = r.in.d = 1;
    const auto max = r.tick(150);
    assert(max.filter == full.filter && max.envelope == full.envelope);
    r.tap(false);
    const auto dry = r.tick(200);
    assert(dry.dropped && dry.filter > 0.499f);
    assert(std::abs(dry.envelope - full.envelope) < 0.001f);
    // New changes while dropped must pass through, not freeze at entry.
    r.in.c = r.in.d = 0;
    const auto flat = r.tick(150);
    assert(flat.filter < 0.11f && std::abs(flat.envelope - held.envelope) < 0.001f);
    r.in.c = r.in.d = 0.25f;
    const auto half = r.tick(150);
    assert(std::abs(half.filter - flat.filter - 0.25f) < 0.001f);
    assert(std::abs(half.envelope / flat.envelope - 0.575f) < 0.001f);
    r.in.c = r.in.d = 0.5f;
    assert(r.tick(150).filter > 0.499f);
    r.tap(false);
    assert(r.tick(150).filter > 0.499f);
    r.in.gate = false;
    r.tick(1500);
    r.in.d = 0;
    assert(r.tick(150).envelope == 0);
  }
  // Full attenuators, both big offsets at zero. One 120 BPM bar
  // of Motion preset 2 into Dub. Start with the note already held.
  Rig bass;
  bass.in.a = bass.in.b = 0;
  bass.in.gate = true;
  const auto base = bass.tick(1500);
  Rig reference = bass;
  motion::Tape tapes[2]{};
  motion::Motion gen(tapes);
  motion::Controls p{1.f/3, 0, 0.5f, 0.5f, -2.5f, 0, false, false, false, 0};
  float peak = 0, minimum = 1;
  int hits = 0;
  bool high = false;
  for (int i = 0; i < 3000; ++i) {
    p.clock = 2*i % 375 < 30;
    auto cv = gen.update(p, block / sr);
    // Toggle Drop twice while Motion keeps running. At zero A/B the CV
    // values should be identical to an uninterrupted performance.
    bass.in.drop = (i >= 350 && i < 400) || (i >= 2400 && i < 2450);
    bass.in.a = cv.pitch;
    bass.in.b = cv.volume;
    bass.in.c = cv.leftVolts / 10;
    bass.in.d = cv.rightVolts / 10;
    const auto s = bass.tick();
    reference.in = bass.in;
    reference.in.drop = false;
    const auto normal = reference.tick();
    assert(s.filter == normal.filter && s.envelope == normal.envelope);
    if (i >= 400 && i < 2400) assert(s.dropped);
    if (i >= 2450) assert(!s.dropped);
    const float delta = s.filter - base.filter;
    if (delta > 0.2f && !high) ++hits;
    high = delta > 0.2f;
    peak = std::max(peak, delta);
    minimum = std::min(minimum, s.envelope / base.envelope);
    assert(s.release == base.release && s.detail == base.detail);
  }
  std::printf("Motion into Dub: %d accents, +%.3f V filter, %.1f%% minimum VCA CV\n",
              hits, 10 * peak, 100 * minimum);
  assert(hits == 4 && peak > 0.38f && minimum > 0.149f && minimum < 0.16f);
  assert(bass.tick().envelope > base.envelope * 0.99f);
  p.pitchVolts = 4.5f;
  p.volumeVolts = 10;
  for (int i = 0; i < 300; ++i) {
    const auto cv = gen.update(p, block / sr);
    bass.in.a = cv.pitch;
    bass.in.b = cv.volume;
    bass.tick();
  }
  assert(bass.tick().pitch > 0.99f && bass.tick().amount > 0.839f);
}

void modesAndClock() {
  Rig r;
  assert(std::abs(r.tick().delaySeconds - 45.0f / 124) < 0.0001f);
  r.in.clock = true;
  r.tick();
  r.in.clock = false;
  r.tick(749);
  r.in.clock = true;
  auto dub = r.tick();
  assert(std::abs(dub.delaySeconds - 0.375f) < 0.0001f && !dub.dropped);
  for (unsigned i = 2; i <= 11; ++i) {
    r.tap(true);
    auto s = r.tick();
    assert(static_cast<unsigned>(s.preset) == i % 10 && !s.dropped);
    if (s.preset == Preset::Pluck) assert(s.delaySeconds < dub.delaySeconds);
    if (s.preset == Preset::Bloom) assert(s.room > dub.room);
  }
  r.in.shift = r.in.drop = true;
  assert(r.tick(200).preset == Preset::Sub);
  assert(r.tick(800).preset == Preset::Reese);
  r.in.shift = false;
  assert(r.tick(2000).preset == Preset::Reese && !r.tick().dropped);
}

void encoder() {
  // Simulate PA0/PA1 starting at each possible power-up position.
  constexpr unsigned phases[] = {0, 1, 3, 2};
  for (int start = 0; start < 4; ++start) {
    Encoder wheel;
    assert(wheel.read(0) == 0);
    uint32_t port[5]{};
    Rig r;
    r.in.gate = true;
    r.tap(false);
    auto sample = [&](int pos) {
      port[4] = phases[(start + pos + 4) % 4] | 0x8000;
      r.in.encoderStep = wheel.read(reinterpret_cast<uintptr_t>(port));
      const auto s = r.tick();
      assert(s.dropped && s.envelope > 0);
      return static_cast<int>(s.preset);
    };
    for (int pos : {0, 0, 1, 0, 1, 2, 1, 0, 2, 3, 0, 1, 3, 0})
      assert(sample(pos) == 1); // bounce, reversal, skipped phases
    int current = 1;
    for (int dir : {1, -1}) {
      for (int n = 0; n < 10; ++n) {
        for (int pos : {1, 1, 2, 1, 2, 3, 3}) assert(sample(pos * dir) == current);
        current = (current + dir + 10) % 10;
        assert(sample(0) == current);
        assert(sample(0) == current);
      }
    }
    assert(sample(-1) == 1 && sample(-2) == 1 && sample(-3) == 1 && sample(0) == 0);
    for (int n = 0; n < 7000; ++n) assert(sample(0) == 0); // host preview timeout
    r.tap(true);
    assert(sample(0) == 1);
  }
}

void display() {
  // Simulate the host's running and preview states and check every write.
  constexpr unsigned stride = 0x400 / sizeof(uint32_t);
  uint32_t ports[7 * stride]{};
  constexpr unsigned port[] = {2, 2, 2, 0, 6, 1, 5};
  constexpr unsigned pin[] = {6, 8, 9, 8, 9, 8, 9};
  for (unsigned n = 0; n < 2 * presetCount; ++n) {
    auto p = static_cast<Preset>(n % presetCount);
    const unsigned dot = n < presetCount ? 0u : 4u;
    ports[stride + 5] = dot;
    Digit::encode(p).show(reinterpret_cast<uintptr_t>(ports));
    assert(ports[stride + 5] == dot);
    ports[stride + 5] = 0;
    for (unsigned i = 0; i < 7; ++i) {
      auto& reg = ports[port[i] * stride + 6];
      unsigned shift = (segments(p) & (1u << i)) ? 16 : 0;
      assert(reg & (1u << (pin[i] + shift)));
      reg ^= 1u << (pin[i] + shift);
    }
    for (auto v : ports) assert(!v);
  }
  Digit::encode(Preset::Dub).show(0);
}

void clean() {
  Rig r;
  Effects fx(sr);
  r.in.gate = true;
  for (int i = 0; i < 9; ++i) r.tap(true);
  auto s = r.tick();
  assert(s.preset == Preset::Clean && s.envelope > 0);
  const float filter = s.filter;
  r.in.a = 0;
  assert(r.tick(300).filter < filter);
  float l[block], right[block];
  for (int n = 0; n < 100; ++n) {
    for (int i = 0; i < block; ++i) {
      l[i] = (i - 16) / 16.0f;
      right[i] = 0.937f;
    }
    fx.render(l, right, block, s);
    if (n > 50) for (int i = 0; i < block; ++i)
      assert(l[i] == (i - 16) / 16.0f && l[i] == right[i]);
  }
}

void audio() {
  Rig r;
  r.edit(0.35f, 0); // center the Dub taps for the impulse timing test
  Effects fx(sr);
  std::vector<float> l(48000), right(48000, 1.0f);
  auto sound = r.tick(150);
  sound.delaySeconds = 0.25f;
  sound.room = 0;
  fx.render(l.data(), right.data(), 48000, sound);
  for (int i = 0; i < 48000; ++i) assert(!l[i] && !right[i]); // R isolated
  l[0] = 0.1f;
  fx.render(l.data(), right.data(), 48000, sound);
  assert(l[0] == right[0] && l[0] > 0.05f);
  assert(std::abs(l[11999]) < 0.00001f);
  assert(l[12000] > 2 * right[12000] && l[12000] > 0.01f);
  assert(right[24000] > 2 * l[24000] && right[24000] > 0.001f);

  r.tap(false);
  std::fill(l.begin(), l.end(), 0.0f);
  fx.render(l.data(), right.data(), 6000, r.tick());
  r.tap(false);
  std::fill(l.begin(), l.end(), 0.0f); // do not feed the fade back as new input
  fx.render(l.data(), right.data(), 48000, sound);
  for (int i = 0; i < 48000; ++i)
    assert(std::abs(l[i]) + std::abs(right[i]) < 0.00001f); // no old echoes

  sound = r.tick();
  sound.echo = 0;
  l[0] = 0.2f;
  fx.render(l.data(), right.data(), 48000, sound);
  float width = 0;
  for (int i = 2400; i < 24000; ++i) width += std::abs(l[i] - right[i]);
  assert(width > 0.01f); // stereo reverb alone
}

// Feed the same two-second monophonic phrase through the actual signal
// chain at each setting. Include a steady fundamental and changing harmonics.
std::vector<float> phrase(Preset p, Inputs input) {
  Rig r;
  r.in = input;
  r.choose(p);
  Effects fx(sr);
  std::vector<float> result;
  float phase = 0;
  for (int n = 0; n < 3000; ++n) {
    r.in.gate = n % 375 < 205;
    r.in.clock = n % 750 == 0;
    auto sound = r.tick();
    float l[block], right[block];
    for (int i = 0; i < block; ++i) {
      phase += (n / 375 % 3 == 2 ? 110.0f : 82.4f) / sr;
      if (phase >= 1) phase -= 1;
      const float x = 6.2831853f * phase;
      l[i] = sound.envelope * (0.25f * std::sin(x) + 0.11f * std::sin(3 * x)
                              + 0.05f * std::sin(11 * x));
      right[i] = 0.75f;
    }
    fx.render(l, right, block, sound);
    for (int i = 0; i < block; ++i) {
      assert(std::abs(l[i]) <= 0.47f && std::abs(right[i]) <= 0.47f);
      result.push_back(l[i]);
      result.push_back(right[i]);
    }
  }
  return result;
}

float rms(const std::vector<float>& a, const std::vector<float>& b = {}) {
  double sum = 0;
  for (size_t i = 0; i < a.size(); ++i) {
    double x = a[i] - (b.empty() ? 0 : b[i]);
    sum += x * x;
  }
  return float(std::sqrt(sum / a.size()));
}

void presetSweep() {
  std::vector<std::vector<float>> previous;
  for (unsigned i = 0; i < presetCount; ++i) {
    const auto p = static_cast<Preset>(i);
    Inputs in{0.6f, 0.8f, 0.1f, 0.2f, false, false, false, false};
    auto base = phrase(p, in);
    const float energy = rms(base);
    std::printf("Preset %u  RMS %.4f  peak %.4f\n", i, energy,
      *std::max_element(base.begin(), base.end()));
    assert(energy > 0.015f && energy < 0.22f);
    for (const auto& other : previous) assert(rms(base, other) > 0.005f);
    previous.push_back(base);
    // The test models the VCA only. The filter CV path is tested in motionPair.
    for (auto member : {&Inputs::a, &Inputs::b, &Inputs::c, &Inputs::d}) {
      auto changed = in;
      changed.*member = 0;
      float diff = rms(base, phrase(p, changed));
      if (member == &Inputs::c || (p == Preset::Clean && member == &Inputs::b)) assert(diff == 0);
      else assert(diff > 0.0001f);
    }
  }
}

// Measure only the original note after folding stereo down to mono.
// Louder distortion, reverb, or a sub-octave cannot mask a missing root.
float rootGain(Preset mode, int hz, float build) {
  Rig r;
  r.in.a = r.in.b = build;
  r.edit(0.35f, 0.72f);
  r.in.gate = true;
  r.choose(mode);
  Effects fx(sr);
  double real = 0, imag = 0;
  constexpr float amplitude = 0.125f;
  for (int n = 0; n < 4500; ++n) {
    float l[block], right[block]{};
    auto angle = [=](int j) { return 6.283185307179586 * hz * (n * block + j) / sr; };
    for (int i = 0; i < block; ++i) l[i] = amplitude * float(std::sin(angle(i)));
    fx.render(l, right, block, r.tick());
    if (n < 3000) continue;
    for (int i = 0; i < block; ++i) {
      const float sum = l[i] + right[i];
      real += sum * std::cos(angle(i));
      imag += sum * std::sin(angle(i));
      assert(std::abs(l[i]) <= 0.47f && std::abs(right[i]) <= 0.47f);
    }
  }
  return float(std::sqrt(real * real + imag * imag) / (sr * amplitude));
}

void bassSweep() {
  for (unsigned n = 0; n < presetCount; ++n) {
    const auto p = static_cast<Preset>(n);
    float low = 10, high = 10;
    for (int hz : {45, 80, 110}) {
      low = std::min(low, rootGain(p, hz, 0.12f));
      high = std::min(high, rootGain(p, hz, 1.0f));
    }
    std::printf("Preset %u  minimum root gain  low %.3f  high %.3f\n", n, low, high);
    if (p == Preset::Clean) {
      assert(std::abs(low - 1) < 0.001f && std::abs(high - 1) < 0.001f);
    } else {
      assert(low > 1.15f && high > 1.0f);
    }
  }
}

void octaveDivider() {
  Rig r;
  r.choose(Preset::Sub);
  Line scratch(48001);
  Voices v(sr, scratch);
  Sound s = r.tick(250);
  int crossings = 0;
  float last = 0;
  for (int i = 0; i < 96000; ++i) {
    const float sample = 0.24f * std::sin(6.2831853f * (i % 480) / 480.0f);
    const float bass = v.process(sample, s).l - (1 - 0.19f * s.amount) * sample;
    if (i >= 48000 && bass > 0 && last <= 0) ++crossings;
    last = bass;
  }
  assert(crossings == 50); // 100 Hz in, 50 Hz sub
}

void sliceAttack() {
  Rig r;
  r.choose(Preset::Slice);
  r.in.gate = true;
  Sound s = r.tick();
  assert(s.sliceStart && !r.tick().sliceStart);
  r.in.clock = true;
  assert(r.tick().sliceStart);
  r.in.gate = false;
  r.tick(100);
  r.in.gate = true;
  assert(!r.tick().sliceStart); // external clock owns capture
  Line scratch(48001);
  Voices v(sr, scratch);
  s.beat = 0.5f;
  s.detail = 0.6f; // eight slices per beat
  s.pitch = 0.5f; // unity playback speed
  s.amount = 1;
  s.intensity = 0;
  v.begin(s);
  for (int i = 0; i <= 6000; ++i) {
    const auto out = v.process(i == 600 ? 0.18f : 0.0f, s);
    if (i == 3600) assert(out.r > 0.18f && out.l < out.r);
  }
}

void cvWhileSelecting() {
  Rig r;
  r.tick(180);
  r.in.shift = true;
  r.tick(15);
  r.in.d = r.in.c = r.in.b = 1;
  r.tick(30);
  r.in.drop = true;
  auto sound = r.tick(300);
  assert(sound.preset == Preset::Sub && sound.filter > 0.499f && sound.detail == 0.5f);
  assert(std::abs(sound.pitch - 1) < 0.001f);
  r.in.shift = r.in.drop = false;
  r.in.c = r.in.d = r.in.b = 0.7f;
  sound = r.tick(200);
  assert(std::abs(sound.amount - 0.588f) < 0.001f && sound.detail == 0.5f);
  assert(std::abs(sound.release - 0.75017f) < 0.001f);
}

void switching() {
  Rig r;
  Effects fx(sr);
  float l[block], right[block];
  for (unsigned n = 0; n < presetCount + 1; ++n) {
    auto p = static_cast<Preset>((n + 1) % presetCount);
    r.choose(p);
    for (int j = 0; j < 2200; ++j) {
      for (int i = 0; i < block; ++i) {
        l[i] = j < 1200 ? 0.24f * std::sin(0.13f * (block * j + i)) : 0;
        right[i] = 0.6f;
      }
      if (j == 1200 || j == 1500) r.tap(false);
      fx.render(l, right, block, r.tick());
      for (int i = 0; i < block; ++i) {
        assert(std::isfinite(l[i]) && std::isfinite(right[i]));
        if (j >= 1500) assert(std::abs(l[i]) + std::abs(right[i]) < 0.00001f);
      }
    }
  }
}

void stress(float rate) {
  Performance p;
  Effects fx(rate);
  Inputs in{1, 1, 1, 1, false, false, false, false};
  float left[block], right[block];
  for (int n = 0; n < 18000; ++n) {
    in.gate = n % 323 < 150;
    in.shift = true;
    in.drop = n % 1000 < 100;
    auto sound = p.update(in, block / rate);
    sound.delaySeconds = n % 1300 < 750 ? 1 : 0.125f;
    for (int i = 0; i < block; ++i) left[i] = n % 3 == 0 ? 1.0f : -1.0f;
    fx.render(left, right, block, sound);
    for (int i = 0; i < block; ++i) {
      assert(std::abs(left[i]) <= 1.0f);
      assert(std::abs(right[i]) <= 1.0f);
    }
  }
}

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  envelopeAndDrop();
  releaseRange();
  shiftAndHands();
  motionPair();
  modesAndClock();
  encoder();
  display();
  clean();
  audio();
  presetSweep();
  bassSweep();
  octaveDivider();
  sliceAttack();
  cvWhileSelecting();
  switching();
  stress(44100);
  stress(48000);
  stress(96000);
  std::puts("Passed encoder, display, controls, CV, clock, stereo impulse, tail reset and stress tests.");
}
