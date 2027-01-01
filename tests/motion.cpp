#include "Motion.hpp"
#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace motion;
constexpr float dt = 32.f / 48000.f;
struct Rig {
  Tape tapes[2]{};
  Motion panel{tapes};
  Controls in{1.f/3, 0, 0.5f, 0.5f, -2.5f, 0, false, false, false, 0};

  Outputs tick(int blocks = 1) {
    Outputs s{};
    for (int i = 0; i < blocks; ++i) {
      s = panel.update(in, dt);
      assert(s.pitch >= 0 && s.pitch <= 1 && s.volume >= 0 && s.volume <= 1);
      assert(s.leftVolts >= 0 && s.leftVolts <= 5 && s.rightVolts >= 0 && s.rightVolts <= 5);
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

  Outputs click(bool& key) {
    key = true;
    tick(50);
    key = false;
    return tick(12);
  }
  Outputs tap(bool& key) {
    click(key);
    return tick(367);
  }
  Outputs twice(bool& key) {
    click(key);
    tick(80);
    return click(key);
  }
  void turn(int dir) {
    in.turn = dir;
    tick();
    in.turn = 0;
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
  assert(r.tick(2000).leftVolts == 0);
  assert(r.edge().leftVolts > 3);
  assert(r.edge().leftVolts < 0.01f);
  assert(r.tap(r.in.buttonA).ledA);
  assert(r.edge().leftVolts > 3);
  r.in.clock = true;
  assert(r.tick(800).leftVolts < 0.001f);
  r.in.clock = false;
  r.tick(700);
  r.tap(r.in.buttonB);
  assert(r.panel.length == 16 && r.tick().digit == 2);
  for (unsigned n : {32, 64, 4, 8, 16}) {
    auto show = r.click(r.in.patchDown);
    assert(r.panel.length == n && show.digit == (n > 9 ? n/10 : n));
    assert(r.tick(800).digit == n % 10);
    assert(r.tick(800).digit == 2);
    r.tap(r.in.buttonA);
    for (unsigned j = 0; j <= n; ++j) {
      auto s = r.edge();
      assert(s.ledB && s.ledA == (j == 0 || j == n));
    }
  }
  for (int i = 0; i < 3; ++i) r.turn(-1);
  assert(r.tick().digit == 9);
  r.turn(1);
  assert(r.tick().digit == 0);
}

static void patchWheel() {
  Rig r;
  r.in.patchDown = true;
  r.tick(3); // contact bounce
  r.in.patchDown = false;
  r.tick(20);
  assert(r.panel.length == 16);
  r.in.patchDown = true;
  r.tick(6300); // a firmware settings hold must not cycle length
  r.in.patchDown = false;
  r.tick(50);
  assert(r.panel.length == 16);
  for (int dir : {1, -1}) {
    for (unsigned i = 0; i < 10; ++i) {
      const unsigned expected = (r.panel.preset + (dir == 1 ? 1 : 9)) % 10;
      r.turn(dir);
      assert(r.tick().digit == expected && r.panel.preset == expected);
      const unsigned next = r.panel.length == 64 ? 4 : r.panel.length * 2;
      r.in.patchDown = true;
      r.tick(100);
      assert(r.tick().digit == expected);
      r.in.patchDown = false;
      r.tick(3);
      r.in.patchDown = true;
      r.tick(15);
      r.in.patchDown = false;
      auto out = r.tick(20);
      assert(out.digit == (next < 10 ? next : next / 10) && !out.blank);
      assert(r.panel.preset == expected && r.panel.length == next);
    }
  }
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
  s = r.twice(r.in.buttonA);
  assert(s.digit == 1 && s.ledA && !s.blank);
  assert(r.tick(250).blank);
  assert(!r.tick(240).blank);
  s = r.tick(510);
  assert(s.pitch < 0.001f && s.volume < 0.001f && s.digit == 2);
  assert(!r.edge().ledA); // no accidental restart
  r.twice(r.in.buttonB);
  r.turn(1);
  s = r.tick(1000);
  assert(r.panel.length == 16 && s.volume > 0.999f && s.pitch < 0.001f);
  assert(r.twice(r.in.buttonA).digit == 0);
  r.in.pitchVolts = -5;
  r.in.volumeVolts = 11;
  s = r.tick(300);
  assert(s.pitch < 0.001f && s.volume < 0.001f);
}

static void loops() {
  constexpr unsigned step = Transport::step;
  for (unsigned n : {1, 2, 4, 8, 16, 32, 64}) {
    assert(Gesture::quantize(n*step - 1) == n);
    assert(Gesture::quantize(n*step + step/3) == n);
    assert(Gesture::quantize(n*step + step/3 + 1) == std::min(n*2, 64u));
  }
  // 4 steps on A, 8 on B. Both start at the same instant. End A slightly
  // late and B early. The last steps on B must include new hand movement.
  Rig r;
  r.in.buttonA = r.in.buttonB = true;
  auto frame = [&](int n) {
    r.in.clock = n % 180 < 12;
    return r.tick();
  };
  for (int n = 0; n < 180*8+24; ++n) {
    r.in.buttonA = n < 180*4+32;
    r.in.buttonB = n < 180*5;
    r.in.pitchVolts = n < 180 ? 4.5f : -2.5f;
    r.in.volumeVolts = n >= 180*6 && n < 180*7 ? 10.f : 0.f;
    auto s = frame(n);
    if (n == 450) assert(s.ledA && s.ledB && r.panel.pitch.recording);
    if (n == 1000) assert(r.panel.pitch.length == 4 && r.panel.volume.recording);
  }
  assert(r.panel.volume.length == 8 && r.panel.length == 16);
  r.in.volumeVolts = 0;
  for (int n = 180*8+24; n < 180*24; ++n) {
    r.in.turn = n % 180 == 1;
    const auto s = frame(n);
    if (n % 180 == 115) {
      assert(std::abs(s.pitch - (n/180 % 4 == 0 ? 1.f : 0.f)) < 0.01f);
      assert(std::abs(s.volume - (n/180 % 8 == 6 ? 1.f : 0.f)) < 0.01f);
    }
  }
  assert(r.panel.pitch.length == 4 && r.panel.volume.length == 8);
  r.click(r.in.patchDown);
  assert(r.panel.length == 32 && r.panel.pitch.length == 4 && r.panel.volume.length == 8);
  assert(r.twice(r.in.buttonA).digit == 1);
  assert(r.panel.pitch.inverted && r.panel.pitch.length == 4);
  r.tap(r.in.buttonB);
  assert(r.panel.volume.length == 0 && r.panel.pitch.length == 4 && r.panel.length == 32);
  r.tap(r.in.buttonA);
  assert(!r.panel.pitch.length && r.tick(200).pitch > 0.999f);

  // Free-running transport at power-up, finite memory, no record spill
  // into the other hand. A long hold automatically loops at 64 steps.
  Rig free;
  free.panel.preset = 0;
  free.in.buttonA = true;
  free.in.pitchVolts = 4.5f;
  free.tick(1000);
  free.in.buttonA = false;
  free.tick(530);
  assert(free.panel.pitch.length == 8 && !free.panel.pitch.recording);
  free.in.pitchVolts = -2.5f;
  assert(free.tick(300).pitch > 0.99f);
  free.in.buttonA = true;
  free.tick(12500);
  assert(free.panel.pitch.length == 64 && !free.panel.pitch.recording);
  free.in.buttonA = false;
  assert(free.tick(600).pitch < 0.001f);
  assert(free.panel.pitch.length == 64 && !free.panel.volume.length);
}

static void routing() {
  Rig dc;
  dc.panel.preset = 0;
  dc.in.a = 0.3f;
  dc.in.b = 0.5f;
  dc.in.c = 0.8f;
  dc.in.d = 1;
  auto s = dc.tick(600);
  assert(std::abs(s.leftVolts - 1.5f) < 1e-4f && std::abs(s.rightVolts - 4.25f) < 1e-4f);
  dc.in.b = 0;
  dc.in.d = 0;
  s = dc.tick(600);
  assert(std::abs(s.leftVolts - 1.25f) < 1e-4f && std::abs(s.rightVolts - 3.75f) < 1e-4f);
  Rig pair;
  pair.panel.preset = 1;
  pair.in.c = 0;
  pair.in.d = 1.f/3;
  pair.tick(500);
  assert(pair.edge().leftVolts > 3);
  assert(pair.edge().leftVolts < 0.01f);
  assert(pair.edge().rightVolts > 2);
  Rig random;
  random.panel.preset = 8;
  random.in.a = 1;
  random.in.b = random.in.d = 0;
  random.in.c = 1;
  const auto base = random.tick(400);
  const auto later = random.tick(600);
  assert(std::abs(base.rightVolts - later.rightVolts) < 0.001f);
  assert(std::abs(base.leftVolts - later.leftVolts) > 0.01f);
  random.edge();
  assert(std::abs(random.tick(400).rightVolts - later.rightVolts) > 0.01f);
  std::set<std::vector<int>> traces;
  for (unsigned n = 0; n < 10; ++n) {
    Rig rig;
    rig.panel.preset = n;
    std::vector<int> trace;
    for (int i = 0; i < 32; ++i) {
      auto out = rig.edge();
      trace.push_back(int(out.leftVolts * 1000));
      trace.push_back(int(out.rightVolts * 1000));
    }
    traces.insert(trace);
  }
  assert(traces.size() == 10);
}

static void patternBanks() {
  // Test actual knob routing at both ends of each bank crossfade.
  std::set<unsigned> heard;
  for (unsigned n : {1, 2, 4, 5, 9}) {
    for (bool right : {false, true}) {
      const auto lane = right ? modes[n].right : modes[n].left;
      if (lane.source != Source::Pattern) continue;
      for (unsigned offset : {0, 5}) {
        const unsigned bank = lane.family + offset;
        for (unsigned pattern = 0; pattern < 8; ++pattern) {
          Rig r;
          r.panel.preset = n;
          r.in.a = r.in.d = offset ? 1.f : 1.f / 3;
          r.in.b = r.in.c = pattern / 7.f;
          for (unsigned i = 0; i < 16; ++i) {
            const auto out = r.edge();
            const float volts = right ? out.rightVolts : out.leftVolts;
            // The outgoing pulse has a short attack and is already
            // decaying when sampled 10 ms after the rising edge.
            const float expected = 5 * accent(bank, pattern, 16, i);
            assert(volts >= 0.65f * expected && volts <= expected + 0.1f);
          }
          heard.insert(8 * bank + pattern);
        }
      }
    }
  }
  assert(heard.size() == 80);
}

static void transportTiming() {
  Transport clock;
  clock.origin = 0xffff0000u;
  const uint32_t first = clock.update(true, dt);
  uint32_t count = 0;
  for (int blocks : {180, 160, 190, 160, 200, 190}) {
    for (int j = 1; j < blocks; ++j) clock.update(false, dt);
    auto now = clock.update(true, dt);
    ++count;
    assert(now - first == count * Transport::step);
  }
  for (int j = 0; j < 800; ++j) clock.update(false, dt);
  assert(!clock.locked && !clock.edge && clock.origin - first >= 9 * Transport::step);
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
  patchWheel();
  hands();
  loops();
  routing();
  patternBanks();
  transportTiming();
  oscillators();
  std::puts("Passed 80 grooves, 5 lengths, morphs, clock, taps, two gesture loops, 10 modes, random and 10 LFO shapes.");
}
