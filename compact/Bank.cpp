// Small OpenWare V13 entry point for the 48 kHz Lich. Uses the same
// startup, program header and DSP as the regular OwlProgram build.
#include "ProgramVector.h"
#include "OpenWareMidiControl.h"
#include "ServiceCall.h"
#include "Display.hpp"
#include "Encoder.hpp"
#include "Effects.hpp"
#include <cstddef>

ProgramVector programVector __attribute__((section(".pv")));
extern "C" void _init() {}

// Only the delay lines allocate arrays. Use a single host-provided region
// during construction. The host reclaims the whole region on patch change.
static uint8_t* arena;
static size_t available;
void* operator new[](size_t bytes) {
  if (bytes > available) {
    getProgramVector()->error = OUT_OF_MEMORY_ERROR_STATUS;
    for (;;) getProgramVector()->programReady();
  }
  void* data = arena;
  arena += bytes;
  available -= bytes;
  return data;
}
void operator delete[](void*) noexcept {}
void operator delete[](void*, size_t) noexcept {}

static float sample(int32_t value) {
  return int32_t(uint32_t(value) << 8) * (1.0f / 2147483648.0f);
}
static int32_t output(float value) {
  return int32_t(std::clamp(value * 8388608.0f, -8388608.0f, 8388607.0f));
}

int main() {
  ProgramVector* pv = getProgramVector();
  if (pv->hardware_version != 0x1e || pv->checksum != PROGRAM_VECTOR_CHECKSUM_V13 ||
      pv->audio_samplingrate != 48000 || !pv->audio_blocksize || pv->audio_blocksize > 128 ||
      (pv->audio_format != AUDIO_FORMAT_24B32 && pv->audio_format != AUDIO_FORMAT_24B32_2X) ||
      !pv->heapLocations || !pv->setButton || !pv->setPatchParameter) {
    pv->error = CONFIGURATION_ERROR_STATUS;
    return 1;
  }
  const unsigned core = (*reinterpret_cast<volatile const uint32_t*>(0xe000ed00u) >> 4) & 0xfffu;
  const uintptr_t gpio = core == 0xc27 ? 0x58020000u : core == 0xc24 ? 0x40020000u : 0;
  if (!gpio) return 1;
  auto pin = [gpio](unsigned port, unsigned n) {
    return !(*reinterpret_cast<volatile const uint32_t*>(gpio + 0x400 * port + 0x10) & (1u << n));
  };
  for (auto seg = pv->heapLocations; seg->location; ++seg) {
    if (seg->size >= 432 * 1024) {
      arena = seg->location;
      available = seg->size;
      break;
    }
  }
  if (!arena) {
    pv->error = OUT_OF_MEMORY_ERROR_STATUS;
    return 1;
  }
  const auto capacity = available;
  licher::Effects fx(48000);
  licher::Performance panel;
  licher::Encoder encoder;
  pv->heap_bytes_used = capacity - available;
  pv->registerPatch("Licher", 2, 2);
  pv->registerPatchParameter(PARAMETER_A, "Energy");
  pv->registerPatchParameter(PARAMETER_B, "Amount");
  pv->registerPatchParameter(PARAMETER_C, "Character");
  pv->registerPatchParameter(PARAMETER_D, "Movement");
  pv->registerPatchParameter(PARAMETER_F, "Filter>");
  pv->registerPatchParameter(PARAMETER_G, "Envelope>");
  int32_t io = 0, is = 0;
  void* args[] = {(void*)"IO", &io, (void*)"IS", &is};
  pv->serviceCall(OWL_SERVICE_GET_PARAMETERS, args, 4);
  const float offset = is ? io / 65535.f : -0.0022f;
  const float slope = is ? is / 65535.f : -10.75f;
  const int frames = pv->audio_blocksize;
  float l[128], r[128];
  static char status[] = "Licher PATCH 1";
  auto previous = licher::Preset::Count;
  for (;;) {
    pv->programReady();
    float sum = 0;
    for (int i = 0; i < frames; ++i) {
      l[i] = sample(pv->audio_input[2*i]);
      sum += sample(pv->audio_input[2*i+1]);
    }
    auto parameter = [pv](int i) { return licher::unit(pv->parameters[i] / 4096.f); };
    const licher::Inputs in{parameter(0), parameter(1), parameter(2), parameter(3),
      pin(1, 9), pin(2, 12), pin(0, 15), pin(3, 2), (sum / frames - offset) * slope,
      encoder.read(gpio)};
    const auto s = panel.update(in, frames / 48000.f);
    pv->setPatchParameter(PARAMETER_F, int16_t(s.filter * 4096));
    pv->setPatchParameter(PARAMETER_G, int16_t(s.envelope * 4096));
    pv->setButton(BUTTON_A, in.gate || panel.isShifted(), 0);
    pv->setButton(BUTTON_B, panel.secondLed(), 0);
    licher::Digit::encode(s.preset).show(gpio);
    if (s.preset != previous) {
      previous = s.preset;
      status[sizeof(status)-2] = '0' + static_cast<unsigned>(s.preset);
      pv->message = status;
    }
    fx.render(l, r, frames, s);
    for (int i = 0; i < frames; ++i) {
      pv->audio_output[2*i] = output(l[i]);
      pv->audio_output[2*i+1] = output(r[i]);
    }
  }
}
