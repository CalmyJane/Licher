#pragma once

#include "Patch.h"

// First connection test. A controls both channels, from silence to unity.
class LicherPatch : public Patch {
  float gain = 0.0f;

public:
  LicherPatch() { registerParameter(PARAMETER_A, "Level"); }

  void processAudio(AudioBuffer& audio) override {
    const int frames = audio.getSize();
    if (frames == 0) return;
    const float target = getParameterValue(PARAMETER_A);
    const float step = (target - gain) / frames;
    for (int ch = 0; ch < audio.getChannels(); ++ch) {
      FloatArray samples = audio.getSamples(ch);
      for (int i = 0; i < frames; ++i)
        samples[i] *= gain + (i + 1) * step;
    }
    gain = target;
  }
};
