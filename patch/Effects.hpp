#pragma once

#include "Voices.hpp"

namespace licher {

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
  Voices voices;
  int delay = 0, next = 0;
  float blend = 1, startup = 0, dc = 0, lowL = 0, lowR = 0;
  float drive = 0, echo = 0, verb = 0, feedback = 0, decay = 0;
  float body = 0, wetLowL = 0, wetLowR = 0, wobble = 0;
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
      : sr(rate), dcRate(63 / rate), slew(180 / rate), fadeRate(40 / rate),
        ping(int(rate) + 1), pong(int(rate) + 1), room(rate), voices(rate, ping) {}

  void render(float* left, float* right, int frames, const Sound& requested) {
    // Crossfade through a common dry path. Run only one preset at a time
    // and discard the previous feedback state while its gain is zero.
    if (mix == 0 && current.preset != requested.preset) {
      clearTails();
      voices.clear();
      drive = echo = verb = feedback = decay = 0;
      body = wetLowL = wetLowR = wobble = 0;
      current = requested;
    }
    const bool switching = current.preset != requested.preset;
    if (!switching) current = requested;
    const Sound& s = current;
    voices.begin(s);
    const float step = (switching ? -100.0f : 100.0f) / sr;
    const int target = std::clamp(int(sr * s.delaySeconds + 0.5f), 1, int(sr));
    if (!delay || quiet) delay = next = target;
    if (blend >= 1 && target != delay) {
      next = target;
      blend = 0;
    }
    const float tone = 0.14f + 0.40f * s.pitch + 0.06f * s.motion;
    const float drift = s.preset == Preset::Dub
      ? sr * (0.0007f + 0.009f * s.intensity) * s.motion : 0;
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
      drive += slew * (s.drive - drive);
      const float dry = mono * (1 + 2.0f * drive) / (1 + 3.2f * drive * std::abs(mono));
      body += (830 / sr) * (dry - body);
      echo += slew * (s.echo - echo);
      verb += slew * (s.room - verb);
      feedback += slew * (s.feedback - feedback);
      decay += slew * (s.decay - decay);
      const auto voice = voices.process(dry, s);
      float l = voice.l, r = voice.r;
      if (s.preset == Preset::Slice && verb > 0.0002f) {
        quiet = false;
        const Stereo tail = room.process(0.5f * (l + r), decay, tone);
        l += verb * tail.l;
        r += verb * tail.r;
      } else if (s.preset != Preset::Slice && echo + verb > 0.0002f) {
        quiet = false;
        wobble += slew * (drift - wobble);
        float x = ping.tap(delay + wobble), y = pong.tap(delay - wobble);
        if (blend < 1) {
          // Crossfade delay taps on tempo changes without pitch bends.
          x += blend * (ping.tap(next + wobble) - x);
          y += blend * (pong.tap(next - wobble) - y);
          blend += fadeRate;
          if (blend >= 1) delay = next;
        }
        lowL += tone * (x - lowL);
        lowR += tone * (y - lowR);
        const float send = 0.5f * (l + r);
        ping.push(send + feedback * lowR);
        pong.push((0.59f + 0.40f * feedback) * lowL);
        const Stereo tail = room.process(send + 0.26f * echo * (x + y), decay, tone);
        const float width = 0.79f + 0.17f * s.motion;
        l += echo * (width * x + (1 - width) * y) + verb * tail.l;
        r += echo * (width * y + (1 - width) * x) + verb * tail.r;
      } else if (!quiet) {
        clearTails();
      }
      // Keep the root centered. Replace the bottom of the effect mix
      // with the driven input. Sub deliberately adds its own mono octave.
      if (s.preset != Preset::Sub) {
        wetLowL += (1250 / sr) * (l - dry - wetLowL);
        wetLowR += (1250 / sr) * (r - dry - wetLowR);
        l -= wetLowL;
        r -= wetLowR;
      }
      l += 0.30f * body;
      r += 0.30f * body;
      left[i] = (dryBridge + mix * limit(l * 0.55f)) * startup;
      right[i] = (dryBridge + mix * limit(r * 0.55f)) * startup;
    }
  }
};

} // namespace licher
