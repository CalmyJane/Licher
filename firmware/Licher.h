#pragma once

#include "device.h"

// Only change the running application's version response. Preserve the USB
// product name and hardware ID used by OWL tools and the bootloader.
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION "v22.5.0-Licher.1"
static_assert(sizeof(HARDWARE_VERSION " " FIRMWARE_VERSION) <= 31,
              "Firmware version must fit the OpenWare MIDI reply");
