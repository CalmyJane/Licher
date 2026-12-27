# Legacy OWL2 experiment

**For the ten Licher sounds, follow the [patch installation instructions](../README.md#load-licher).** This directory is separate from the audio patch.

**Do not install the OWL2 system image on a Cortex-M7 Lich.** The performance patch works on stock firmware. The separate firmware experiment only changes the version label on the original STM32F427 build.

`python tools/build.py firmware` packages `build/firmware/Licher-Lich-OWL2.syx` for the MIDI bootloader. The build does not communicate with hardware. The MIDI utility has no firmware-flash command.

**Verify the digital board before flashing.** The [Lich](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich/Inc/hardware.h) and [Lich3](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich3/Core/Inc/hardware.h) builds both identify as OWL-LICH. Check the board marking or confirm the revision with Befaco. This image is only for the original OWL2 board. Preserve patches, resources and calibration settings and obtain the matching [stock recovery image](https://github.com/RebelTechnology/OpenWare/releases/tag/v22.5.0) before any firmware upgrade. See [OpenWareLab's Lich resources](https://www.openwarelab.org/Lich/) for the official upgrade tool.

The separate builds use [OpenWare v22.5.0](https://github.com/RebelTechnology/OpenWare/tree/v22.5.0) for the application and [OwlProgram](https://github.com/RebelTechnology/OwlProgram/tree/a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a) for the patch. Edit the tracked files here. Upstream checkouts, generated binaries and local environments are excluded from Git.
