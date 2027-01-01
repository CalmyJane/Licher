// Standalone Lich CV processor. OUT L/R carry DC, never monitor as audio.
#include "ProgramVector.h"
#include "OpenWareMidiControl.h"
#include "ServiceCall.h"
#include "Display.hpp"
#include "Encoder.hpp"
#include "Motion.hpp"

ProgramVector programVector __attribute__((section(".pv")));
extern "C" void _init() {}

// The Lich 22.5 settings resource includes the saved startup slot at byte 16.
// Check the structure version before reporting it. Never write settings.
static unsigned startup(ProgramVector* pv) {
  uint32_t header[5] = {};
  auto buffer = reinterpret_cast<uint8_t*>(header);
  uint32_t start = 0, bytes = sizeof(header);
  void* args[] = {(void*)"__SETTINGS__", &buffer, &start, &bytes};
  if (pv->serviceCall(OWL_SERVICE_LOAD_RESOURCE, args, 4) != OWL_SERVICE_OK)
    return 1; // factory default with no saved settings
  if (bytes != sizeof(header) || header[0] != (0xf0f0f0f0u ^ 40u)) return 0;
  return buffer[16];
}

static float sample(int32_t value) {
  return int32_t(uint32_t(value) << 8) * (1.f / 2147483648.f);
}

int main() {
  ProgramVector* pv = getProgramVector();
  if (pv->hardware_version != 0x1e || pv->checksum != PROGRAM_VECTOR_CHECKSUM_V13 ||
      pv->audio_samplingrate != 48000 || !pv->audio_blocksize || pv->audio_blocksize > 128 ||
      (pv->audio_format != AUDIO_FORMAT_24B32 && pv->audio_format != AUDIO_FORMAT_24B32_2X) ||
      !pv->serviceCall || !pv->setButton || !pv->setPatchParameter) {
    pv->error = CONFIGURATION_ERROR_STATUS;
    return 1;
  }
  const unsigned core = (*reinterpret_cast<volatile const uint32_t*>(0xe000ed00u) >> 4) & 0xfffu;
  const uintptr_t gpio = core == 0xc27 ? 0x58020000u : core == 0xc24 ? 0x40020000u : 0;
  if (!gpio) return 1;
  auto pin = [gpio](unsigned port, unsigned n) {
    return !(*reinterpret_cast<volatile const uint32_t*>(gpio + 0x400 * port + 0x10) & (1u << n));
  };

  pv->registerPatch("LicherMotion", 2, 2);
  pv->registerPatchParameter(PARAMETER_A, "L Control 1");
  pv->registerPatchParameter(PARAMETER_B, "L Control 2");
  pv->registerPatchParameter(PARAMETER_C, "R Control 1");
  pv->registerPatchParameter(PARAMETER_D, "R Control 2");
  pv->registerPatchParameter(PARAMETER_F, "Pitch>");
  pv->registerPatchParameter(PARAMETER_G, "Volume>");
  int32_t io = 0, is = 0, oo = 0, os = 0;
  void* args[] = {(void*)"IO", &io, (void*)"IS", &is, (void*)"OO", &oo, (void*)"OS", &os};
  pv->serviceCall(OWL_SERVICE_GET_PARAMETERS, args, 8);
  const float inOffset = is ? io / 65535.f : -0.0022f;
  const float inScale = is ? is / 65535.f : -10.75f;
  const float outOffset = os ? oo / 65535.f : 0.0014f;
  const float outScale = os ? 65535.f / os : 1.f / 10.2f;
  const int frames = pv->audio_blocksize;
  auto volts = [&](float sum) { return (sum / frames - inOffset) * inScale; };
  auto toSample = [&](float v) { return outOffset + outScale * v; };
  auto output = [](float s) {
    return int32_t(std::clamp(s * 8388608.f, -8388608.f, 8388607.f));
  };
  auto knob = [pv](int i) { return motion::clip(pv->parameters[i] / 4095.f); };

  // Keep the 32 KiB of volatile CV recordings off the audio task stack.
  static motion::Tape tapes[2];
  motion::Motion panel(tapes);
  licher::Encoder encoder;
  float left = toSample(0), right = toSample(0);
  static char status[] = "Motion M4 preset 0 boot 00";
  const unsigned boot = startup(pv);
  status[8] = core == 0xc27 ? '7' : '4';
  status[24] = '0' + boot / 10;
  status[25] = '0' + boot % 10;
  int report = 0;
  for (;;) {
    pv->programReady();
    float l = 0, r = 0;
    for (int i = 0; i < frames; ++i) {
      l += sample(pv->audio_input[2*i]);
      r += sample(pv->audio_input[2*i+1]);
    }
    const auto out = panel.update({knob(0), knob(1), knob(2), knob(3), volts(l), volts(r),
                                  pin(1, 9), pin(2, 12), pin(0, 15), encoder.read(gpio), pin(2, 10)},
                                  frames / 48000.f);
    pv->setPatchParameter(PARAMETER_F, int16_t(out.pitch * 4095.f + 0.5f));
    pv->setPatchParameter(PARAMETER_G, int16_t(out.volume * 4095.f + 0.5f));
    pv->setButton(BUTTON_A, out.ledA, 0);
    pv->setButton(BUTTON_B, out.ledB, 0);
    const auto digit = out.blank ? licher::Digit::fromSegments(0)
                                 : licher::Digit::encode(static_cast<licher::Preset>(out.digit));
    digit.show(gpio);
    if ((report -= frames) <= 0) {
      status[17] = '0' + panel.preset;
      pv->message = status;
      report = 12000;
    }
    const float endL = toSample(out.leftVolts), endR = toSample(out.rightVolts);
    const float dl = (endL - left) / frames, dr = (endR - right) / frames;
    for (int i = 0; i < frames; ++i) {
      pv->audio_output[2*i] = output(left + (i + 1) * dl);
      pv->audio_output[2*i+1] = output(right + (i + 1) * dr);
    }
    left = endL;
    right = endR;
  }
}
