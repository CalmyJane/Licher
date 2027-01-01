// Small OpenWare V13 entry point for the 48 kHz Lich. Uses the same
// startup, program header and DSP as the regular OwlProgram build.
#include "ProgramVector.h"
#include "OpenWareMidiControl.h"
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

// One-second ranges in percent of the nominal 10 V panel scale. A single
// MIDI snapshot would usually miss the short peak of a clocked accent.
struct Range {
  float lo = 1, hi = 0;
  void add(float x) { lo = std::min(lo, x); hi = std::max(hi, x); }
  static void percent(char* p, float x) {
    const unsigned n = unsigned(100 * x + 0.5f);
    p[0] = '0' + n / 100;
    p[1] = '0' + n / 10 % 10;
    p[2] = '0' + n % 10;
  }
  void report(char* p) {
    percent(p, lo);
    percent(p + 4, hi);
    *this = {};
  }
};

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
  pv->registerPatchParameter(PARAMETER_C, "Groove");
  pv->registerPatchParameter(PARAMETER_D, "Duck");
  pv->registerPatchParameter(PARAMETER_F, "Filter>");
  pv->registerPatchParameter(PARAMETER_G, "Envelope>");
  const int frames = pv->audio_blocksize;
  float l[128], r[128];
  static char status[] = "Licher BASS M7 preset 1 C000-000 D000-000 F000-000 V000-000";
  static_assert(sizeof(status) <= 62); // OpenWare MIDI program message
  status[13] = core == 0xc27 ? '7' : '4';
  Range c, d, filter, vca;
  int report = 48000;
  for (;;) {
    pv->programReady();
    for (int i = 0; i < frames; ++i) l[i] = sample(pv->audio_input[2*i]);
    auto parameter = [pv](int i) { return licher::unit(pv->parameters[i] / 4096.f); };
    const licher::Inputs in{parameter(0), parameter(1), parameter(2), parameter(3),
      pin(1, 9), pin(2, 12), pin(0, 15), pin(3, 2),
      encoder.read(gpio)};
    const auto s = panel.update(in, frames / 48000.f);
    pv->setPatchParameter(PARAMETER_F, int16_t(s.filter * 4096));
    pv->setPatchParameter(PARAMETER_G, int16_t(s.envelope * 4096));
    pv->setButton(BUTTON_A, in.gate || panel.isShifted(), 0);
    pv->setButton(BUTTON_B, panel.secondLed(), 0);
    licher::Digit::encode(s.preset).show(gpio);
    c.add(in.c);
    d.add(in.d);
    filter.add(s.filter);
    vca.add(s.envelope);
    if ((report -= frames) <= 0) {
      status[22] = '0' + static_cast<unsigned>(s.preset);
      c.report(status + 25);
      d.report(status + 34);
      filter.report(status + 43);
      vca.report(status + 52);
      pv->message = status;
      report += 48000;
    }
    fx.render(l, r, frames, s);
    for (int i = 0; i < frames; ++i) {
      pv->audio_output[2*i] = output(l[i]);
      pv->audio_output[2*i+1] = output(r[i]);
    }
  }
}
