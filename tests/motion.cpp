#include "Motion.hpp"
#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace motion;
constexpr float dt = 32.f / 48000.f;
struct Rig {
  Motion panel;
  Controls in{1.f/3, 0, 0.5f, 0.5f, -2.5f, 0, false, false, false, 0};

  Outputs tick(int blocks = 1) {
    Outputs s{};
    for (int i = 0; i < blocks; ++i) {
      s = panel.update(in, dt);
      assert(s.pitch >= 0 && s.pitch <= 1 && s.volume >= 0 && s.volume <= 1);
      assert(s.grooveVolts >= 0 && s.grooveVolts <= 5 && s.lfoVolts >= 0 && s.lfoVolts <= 5);
      assert(s.digit < 10);
    }
    return s;
  }

  Outputs edge() {
    in.clock = true;
    auto s = tick(15); // 10 ms East Beast pulse
    in.clock = false;
    tick(175);
    return s;
  }

  Outputs tap(bool& key) {
    key = true;
    tick(50);
    key = false;
    return tick(12);
  }
};

static void scores() {
  std::set<std::string> calls;
  for (unsigned bank = 0; bank < 10; ++bank) {
    for (unsigned length : {4, 8, 16, 32, 64}) {
      std::set<std::vector<int>> loops;
      for (unsigned b = 0; b < 8; ++b) {
        if (length == 16) calls.insert(phrases[bank][b].call);
        std::vector<int> loop;
        bool reply = false, moves = false;
        for (unsigned step = 0; step < length; ++step) {
          float original = accent(bank, b, length, step);
          loop.push_back(int(original * 1000));
          if (step >= length/2 && loop[step] != loop[step - length/2]) reply = true;
          assert(std::abs(groove(bank, length, step, 1.f/3, b/7.f) - original) < 1e-5f);
          if (b < 7) {
            float mid = groove(bank, length, step, 1.f/3, (b + 0.5f) / 7);
            assert(std::abs(mid - (original + accent(bank, b+1, length, step))/2) < 1e-5f);
          }
          for (int a = 0; a <= 30; ++a) {
            float g = groove(bank, length, step, a/30.f, b/7.f);
            assert(g >= 0 && g <= 1);
            if (std::abs(g-original) > 0.1f) moves = true;
          }
        }
        assert(moves && (length < 32 || reply));
        loops.insert(loop);
      }
      assert(loops.size() == 8);
    }
  }
  assert(calls.size() == 80);
}

static void controls() {
  Rig r;
  assert(r.tick(2000).grooveVolts == 0);
  assert(r.edge().grooveVolts > 3);
  assert(r.edge().grooveVolts < 0.01f);
  assert(r.tap(r.in.buttonA).ledA);
  assert(r.edge().grooveVolts > 3);
  r.in.clock = true;
  assert(r.tick(800).grooveVolts < 0.001f);
  r.in.clock = false;
  r.tick(700);
  for (unsigned n : {32, 64, 4, 8, 16}) {
    auto show = r.tap(r.in.buttonB);
    assert(r.panel.length == n && show.digit == (n > 9 ? n/10 : n));
    assert(r.tick(800).digit == n % 10);
    assert(r.tick(800).digit == 0);
    r.tap(r.in.buttonA);
    for (unsigned j = 0; j <= n; ++j) {
      auto s = r.edge();
      assert(s.ledB && s.ledA == (j == 0 || j == n));
    }
  }
  r.in.turn = -1;
  assert(r.tick().digit == 9);
  r.in.turn = 1;
  assert(r.tick().digit == 0);
}

static void hands() {
  Rig r;
  r.in.pitchVolts = 1;
  r.in.volumeVolts = 5;
  auto s = r.tick(400);
  assert(std::abs(s.pitch - 0.5f) < 1e-5f && std::abs(s.volume - 0.5f) < 1e-5f);
  r.in.pitchVolts = 4.5f;
  r.in.volumeVolts = 0;
  s = r.tick(400);
  assert(s.pitch > 0.999f && s.volume < 0.001f);
  r.edge();
  r.in.buttonA = true;
  assert(r.tick(2990).pitch > 0.999f);
  bool led = false;
  int flashes = 0;
  for (int i = 0; i < 3600; ++i) {
    s = r.tick();
    if (s.ledA && !led) ++flashes;
    led = s.ledA;
  }
  assert(flashes == 3 && s.pitch < 0.001f && s.volume < 0.001f);
  r.in.buttonA = false;
  r.tick(30);
  assert(!r.edge().ledA); // no accidental restart
  r.in.buttonA = r.in.buttonB = true;
  flashes = 0;
  for (int i = 0; i < 5000; ++i) {
    s = r.tick();
    if (s.ledA && !led) ++flashes;
    led = s.ledA;
  }
  assert(flashes == 1 && s.volume > 0.999f && s.pitch > 0.999f);
  r.in.buttonA = r.in.buttonB = false;
  r.in.turn = 1;
  r.tick();
  r.in.turn = 0;
  s = r.tick(200);
  assert(r.panel.length == 16 && s.volume > 0.999f);
  r.in.pitchVolts = -5;
  r.in.volumeVolts = 11;
  s = r.tick(300);
  assert(s.pitch < 0.001f && s.volume < 0.001f);
}

static void oscillators() {
  assert(rate(0) == 1.f/32 && rate(0.5f) == 0.5f && rate(1) == 8);
  std::set<std::vector<int>> traces;
  for (unsigned p = 0; p < 10; ++p) {
    std::vector<int> trace;
    for (unsigned i = 0; i < 1000; ++i) {
      const float x = i / 1000.f;
      float v = waveform(p, x, x * 0.38f, 0.63f);
      assert(v >= 0 && v <= 1);
      trace.push_back(int(v * 1000));
    }
    traces.insert(trace);
  }
  assert(traces.size() == 10);
  Rig r;
  for (int i = 0; i < 120000; ++i) {
    r.in.turn = i % 1200 == 0;
    r.in.clock = (i % 99) < 15;
    r.in.a = (i % 165) / 164.f;
    r.in.b = (i % 407) / 406.f;
    r.in.c = i % 25000 < 12000 ? 1.f : 0.f;
    r.in.d = (i % 300) / 299.f;
    r.tick();
  }
}

int main() {
  scores();
  controls();
  hands();
  oscillators();
  std::puts("Passed 80 grooves, 5 lengths, morphs, clock, buttons, hand CV and 10 LFOs.");
}
