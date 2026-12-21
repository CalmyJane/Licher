#pragma once

#include "Patch.h"
#include "ProgramVector.h"
#include "VoltsPerOctave.h"
#include "message.h"
#include "Effects.hpp"
#include "Display.hpp"
#include "Encoder.hpp"

class LicherPatch : public Patch {
  // OpenWare Lich.cpp reports SW1 OR Gate 1 as BUTTON_A and SW2 OR
  // Gate 2 as BUTTON_B. Read the separate active-low input pins on Lich
  // only. The firmware retains ownership of pin setup, interrupts and LEDs.
  static constexpr uintptr_t f4 = 0x40020000u, h7 = 0x58020000u;
  static uintptr_t gpioBase() {
#ifdef ARM_CORTEX
    if (getProgramVector()->hardware_version == 0x1e) { // LICH_HARDWARE
      const auto cpuid = *reinterpret_cast<volatile const uint32_t*>(0xe000ed00u);
      switch ((cpuid >> 4) & 0xfffu) {
        case 0xc24: return f4;  // STM32F427
        case 0xc27: return h7;  // STM32H743
      }
    }
#endif
    return 0;
  }
  const uintptr_t gpio = gpioBase();
  bool active(unsigned port, unsigned pin) const {
    const auto idr = reinterpret_cast<volatile const uint32_t*>(gpio + 0x400 * port + 0x10);
    return (*idr & (1u << pin)) == 0;
  }

  licher::Performance performance;
  licher::Encoder encoder;
  licher::Effects effects{getSampleRate()};
  VoltsPerOctave pitchInput{true};
  licher::Preset reported = licher::Preset::Count;

public:
  LicherPatch() {
    // Some Lich v22.5.0 units report IO=IS=0. Without a scalar all notes
    // convert to 0 V. Use OpenWare Lich[3]/.../hardware.h nominal values
    // locally and leave any nonzero device calibration untouched.
    if (pitchInput.multiplier == 0) {
      pitchInput.offset = -0.0022f;
      pitchInput.multiplier = -10.75f;
    }
    registerParameter(PARAMETER_A, "Energy");
    registerParameter(PARAMETER_B, "Amount");
    registerParameter(PARAMETER_C, "Character");
    registerParameter(PARAMETER_D, "Movement");
    registerParameter(PARAMETER_F, "Filter>");
    registerParameter(PARAMETER_G, "Envelope>");
  }

  void processAudio(AudioBuffer& audio) override {
    const int frames = audio.getSize();
    if (frames <= 0 || audio.getChannels() < 2) {
      audio.clear();
      return;
    }
    float* left = audio.getSamples(LEFT_CHANNEL).getData();
    float* right = audio.getSamples(RIGHT_CHANNEL).getData();
    licher::Inputs in{
      licher::unit(getParameterValue(PARAMETER_A)), licher::unit(getParameterValue(PARAMETER_B)),
      licher::unit(getParameterValue(PARAMETER_C)), licher::unit(getParameterValue(PARAMETER_D)),
      gpio ? active(1, 9) : isButtonPressed(BUTTON_A),  // PB9
      gpio && active(2, 12),                           // PC12
      gpio ? active(0, 15) : isButtonPressed(BUTTON_B), // PA15
      gpio && active(3, 2)                             // PD2
    };
    float sum = 0;
    for (int i = 0; i < frames; ++i) sum += right[i];
    in.pitchVolts = pitchInput.sampleToVolts(sum / frames);
    in.encoderStep = encoder.read(gpio);
    const auto sound = performance.update(in, frames / getSampleRate());
    setParameterValue(PARAMETER_F, sound.filter);
    setParameterValue(PARAMETER_G, sound.envelope);
    if (gpio) {
      setButton(BUTTON_A, in.gate || performance.isShifted() ? ON : OFF);
      setButton(BUTTON_B, performance.secondLed() ? ON : OFF);
      licher::Digit::encode(sound.preset).show(gpio);
    }
    if (reported != sound.preset) {
      reported = sound.preset;
      debugMessage(gpio == h7 ? "Licher PATCH M7" : gpio == f4 ? "Licher PATCH M4" :
                   "Licher shared buttons", static_cast<int>(reported));
    }
    effects.render(left, right, frames, sound);
  }
};
