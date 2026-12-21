#pragma once

#include "Performance.hpp"

namespace licher {

// Allocated when the patch starts. Resetting the valid length discards a
// tail in constant time without zeroing a second of SDRAM in the callback.
class Line {
  float* data;
  const int length;
  int cursor = 0, filled = 0;
public:
  explicit Line(int size) : data(new float[size]), length(size) {}
  Line(const Line&) = delete;
  Line& operator=(const Line&) = delete;
  ~Line() { delete[] data; }
  void clear() { filled = 0; }
  float read(int age) const {
    if (age > filled) return 0;
    int i = cursor - age;
    return data[i < 0 ? i + length : i];
  }
  float oldest() const { return read(length); }
  void push(float sample) {
    data[cursor] = sample;
    if (++cursor == length) cursor = 0;
    if (filled < length) ++filled;
  }
  float diffuse(float input) {
    const float delayed = oldest();
    const float out = delayed - 0.6f * input;
    push(input + 0.6f * out);
    return out;
  }
};

struct Stereo { float l, r; };

class Ambience {
  Line scatter1, scatter2, a, b, c, d;
  float damp[4]{};
public:
  explicit Ambience(float sr)
      : scatter1(int(sr * 0.00473f)), scatter2(int(sr * 0.00857f)),
        a(int(sr * 0.02971f)), b(int(sr * 0.03793f)),
        c(int(sr * 0.04213f)), d(int(sr * 0.05351f)) {}
  void clear() {
    scatter1.clear(); scatter2.clear();
    a.clear(); b.clear(); c.clear(); d.clear();
    for (float& x : damp) x = 0;
  }
  Stereo process(float in, float decay, float brightness) {
    const float feed = 0.36f * scatter2.diffuse(scatter1.diffuse(in));
    const float taps[] = {a.oldest(), b.oldest(), c.oldest(), d.oldest()};
    float sum = 0;
    for (int i = 0; i < 4; ++i) {
      damp[i] += brightness * (taps[i] - damp[i]);
      sum += damp[i];
    }
    // Orthogonal Householder mixing keeps the feedback network stable.
    a.push(feed + decay * (damp[0] - 0.5f * sum));
    b.push(-feed + decay * (damp[1] - 0.5f * sum));
    c.push(feed + decay * (damp[2] - 0.5f * sum));
    d.push(feed + decay * (damp[3] - 0.5f * sum));
    return {taps[0] - taps[2], taps[1] + taps[3]};
  }
};

class Effects {
  const float sr, dcRate, slew, fadeRate;
  Line ping, pong;
  Ambience room;
  int delay = 0, next = 0;
  float blend = 1, startup = 0, dc = 0, lowL = 0, lowR = 0;
  float drive = 0, echo = 0, verb = 0, feedback = 0, decay = 0;
  bool quiet = true;
  Sound current{};
  float mix = 0;

  void clearTails() {
    ping.clear(); pong.clear(); room.clear();
    lowL = lowR = 0;
    blend = 1;
    quiet = true;
  }

  static float limit(float x) {
    const float excess = std::abs(x) - 0.27f;
    if (excess <= 0) return x;
    const float level = 0.27f + excess / (1 + 5 * excess);
    return x < 0 ? -level : level;
  }

public:
  explicit Effects(float rate)
      : sr(rate), dcRate(94 / rate), slew(180 / rate), fadeRate(40 / rate),
        ping(int(rate) + 1), pong(int(rate) + 1), room(rate) {}

  void render(float* left, float* right, int frames, const Sound& requested) {
    // Crossfade through a common dry path. Run only one preset at a time
    // and discard the previous feedback state while its gain is zero.
    if (mix == 0 && current.preset != requested.preset) {
      clearTails();
      drive = echo = verb = feedback = decay = 0;
      current = requested;
    }
    const bool switching = current.preset != requested.preset;
    if (!switching) current = requested;
    const Sound& s = current;
    const float step = (switching ? -100.0f : 100.0f) / sr;
    const int target = std::clamp(int(sr * s.delaySeconds + 0.5f), 1, int(sr));
    if (!delay || quiet) delay = next = target;
    if (blend >= 1 && target != delay) {
      next = target;
      blend = 0;
    }
    const float tone = 0.14f + 0.40f * s.pitch + 0.06f * s.motion;
    for (int i = 0; i < frames; ++i) {
      // Input R may carry a DC pitch signal. Only L ever enters the audio path.
      mix = unit(mix + step);
      startup = std::min(1.0f, startup + fadeRate);
      dc += dcRate * (left[i] - dc);
      const float dryBridge = (1 - mix) * limit(left[i] * 0.55f);
      if (s.preset == Preset::Clean) {
        right[i] = left[i] = (dryBridge + mix * left[i]) * startup;
        continue;
      }
      const float mono = left[i] - dc;
      drive += slew * (s.character - drive);
      const float dry = mono * (1 + 2.0f * drive) / (1 + 3.2f * drive * std::abs(mono));
      echo += slew * (s.echo - echo);
      verb += slew * (s.room - verb);
      feedback += slew * (s.feedback - feedback);
      decay += slew * (s.decay - decay);
      float l = dry, r = dry;
      if (echo + verb > 0.0002f) {
        quiet = false;
        float x = ping.read(delay), y = pong.read(delay);
        if (blend < 1) {
          // Crossfade delay taps on tempo changes without pitch bends.
          x += blend * (ping.read(next) - x);
          y += blend * (pong.read(next) - y);
          blend += fadeRate;
          if (blend >= 1) delay = next;
        }
        lowL += tone * (x - lowL);
        lowR += tone * (y - lowR);
        ping.push(dry + feedback * lowR);
        pong.push((0.59f + 0.40f * feedback) * lowL);
        const Stereo tail = room.process(dry + 0.26f * echo * (x + y), decay, tone);
        const float width = 0.79f + 0.17f * s.motion;
        l += echo * (width * x + (1 - width) * y) + verb * tail.l;
        r += echo * (width * y + (1 - width) * x) + verb * tail.r;
      } else if (!quiet) {
        clearTails();
      }
      left[i] = (dryBridge + mix * limit(l * 0.55f)) * startup;
      right[i] = (dryBridge + mix * limit(r * 0.55f)) * startup;
    }
  }
};

} // namespace licher
