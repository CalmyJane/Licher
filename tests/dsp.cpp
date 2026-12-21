#include "Effects.hpp"
#include "Display.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace licher;
constexpr int block = 32;
constexpr float sr = 48000;

struct Rig {
  Performance panel;
  Inputs in{1, 1, 0.25f, 0.25f, false, false, false, false};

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
  assert(dry.filter < 0.1f && dry.envelope < 0.2f);
  high.tap(false);
  assert(!high.tick().dropped && high.tick().echo > 0.6f);
  high.in.gate = false;
  assert(high.tick(5000).envelope == 0);
}

void hands() {
  Rig r;
  auto initial = r.tick(100);
  r.in.shift = true;
  r.tick(12);
  r.in.c = 0.6f;
  assert(r.tick().echo == initial.echo); // below stored 0.80
  r.in.c = r.in.d = 0.9f;
  auto caught = r.tick(150);
  assert(caught.character == initial.character && caught.echo > initial.echo);
  assert(caught.pitch > 0.89f && caught.envelope == 0);
  r.in.shift = false;
  r.tick(12);
  r.in.c = r.in.d = 0.5f;
  assert(r.tick().character == initial.character);
  r.in.c = r.in.d = 0.1f;
  auto normal = r.tick();
  assert(normal.character == 0.1f && normal.echo == caught.echo);
  assert(std::abs(pitchOffset(0.01f)) < 0.001f);
  Rig wired;
  wired.in.pitchVolts = -2.5f;
  wired.in.c = 0;
  auto dark = wired.tick(300);
  wired.in.pitchVolts = 4.5f;
  wired.in.c = 1;
  auto bright = wired.tick(300);
  assert(dark.pitch < 0.001f && bright.pitch > 0.999f && bright.filter > dark.filter);
  assert(dark.character == 0 && bright.character == 1);
  // Pitch is summed with the virtual hand and bounded even at extremes.
  r.in.pitchVolts = -2.5f;
  assert(std::abs(r.tick(300).pitch - 0.4f) < 0.001f);
  r.in.pitchVolts = 10;
  assert(r.tick(300).pitch <= 1);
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

void display() {
  // Simulate port registers with the dot enabled and check every write.
  constexpr unsigned stride = 0x400 / sizeof(uint32_t);
  uint32_t ports[7 * stride]{};
  constexpr unsigned port[] = {2, 2, 2, 0, 6, 1, 5};
  constexpr unsigned pin[] = {6, 8, 9, 8, 9, 8, 9};
  for (unsigned n = 0; n < presetCount; ++n) {
    auto p = static_cast<Preset>(n);
    Digit::encode(p).show(reinterpret_cast<uintptr_t>(ports));
    for (unsigned i = 0; i < 7; ++i) {
      auto& reg = ports[port[i] * stride + 6];
      unsigned shift = (segments(p) & (1u << i)) ? 16 : 0;
      assert(reg & (1u << (pin[i] + shift)));
      reg ^= 1u << (pin[i] + shift);
    }
    for (auto v : ports) assert(!v);
  }
  ports[stride + 5] = 4; // stock preview has the dot off
  Digit::encode(Preset::Dub).show(reinterpret_cast<uintptr_t>(ports));
  ports[stride + 5] = 0;
  for (auto v : ports) assert(!v);
}

void clean() {
  Rig r;
  Effects fx(sr);
  r.in.gate = true;
  for (int i = 0; i < 9; ++i) r.tap(true);
  auto s = r.tick();
  assert(s.preset == Preset::Clean && s.envelope > 0);
  const float filter = s.filter;
  r.in.pitchVolts = -2.5f;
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
  envelopeAndDrop();
  hands();
  modesAndClock();
  display();
  clean();
  audio();
  stress(44100);
  stress(48000);
  stress(96000);
  std::puts("Passed controls, CV, clock, stereo impulse, tail reset and stress tests.");
}
