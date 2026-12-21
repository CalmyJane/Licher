# Troubleshooting

[Start here](../README.md#load-licher) · [Wiring and controls](PLAYING.md)

Turn the monitor level down before changing cables or reloading a patch. Running `tools/lich.py` without `--load-ram` only asks for status. Run the following in PowerShell from the folder containing `requirements.txt` after installing the MIDI dependency.

```powershell
.\.venv\Scripts\python.exe tools/lich.py
```

## Loading

| Symptom | Next check |
| --- | --- |
| Missing `rtmidi` | Install `requirements.txt` using the same Python executable that runs the loader. |
| Missing `build/patch/Licher.bin` | A Git checkout and GitHub's automatic source archives require a [compact build](BUILD.md#build-from-source). |
| Expected one OWL-LICH MIDI port | Power the rack, connect USB-B with a data cable and leave exactly one Lich attached. Check that the OS sees both MIDI directions. |
| Port busy, stuck opening, or no reply | Close other MIDI applications, reconnect USB-B and retry the status check. Use the module's channel on both commands, for example `--channel 2`. |
| Unexpected device or bootloader | Stop. Check the device and boot normally into Lich firmware before trying a RAM patch. |
| Invalid SysEx checksum | The module rejected the transfer. Check USB, try a direct port and retry a fresh RAM load with monitoring low. |
| Invalid checksum after RUN | The module accepted the transfer but rejected the copy to program memory. Stop repeated retries and investigate persistent failures before writing anything to flash. |
| Worked until restart | The loader replaces the current RAM patch. Run the load command again after a power cycle or patch change. |

The two checksum checks occur in the [OpenWare upload code](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/FirmwareLoader.hpp) and [program copy](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/PatchDefinition.hpp). The loader can start a fresh upload after a latched checksum error. It checks both stages again.

## Playing

| Symptom | Next check |
| --- | --- |
| Silence | Turn PATCH to 0. Check the synth on IN L, both output cables, the mixer and the external VCA. IN R is reserved for pitch. |
| C seems inactive | Use short gates on Gate In 1. Check LED 1 and route CV Out 2 to VCA MOD. With A low, try C fully left and then at noon. A held gate cannot enter release. |
| B sounds dry | Check whether LED 2 is lit. Tap Button 2 to exit Drop and select a preset other than 0. |
| B or D seems stuck after Shift | Sweep through the position used before Shift to pick the control up again. |
| Knob by a CV jack has no effect | The small control attenuates the incoming signal. With no cable, use the large knob. |
| Digit or dot changes unexpectedly | Turn PATCH slowly without pressing. The host briefly changes the dot during its own slot preview. Hold 1 and tap 2 as a fallback. |
| Slice is out of sync | Send one pulse per quarter note to Gate In 2. A raw MIDI clock stream has a different rate. |

## Hardware observation

On one M7 test unit, repeated upload errors also affected the earlier working Dub image. A temporary patch wrote and read 8,192 words in each of two host-provided memory regions. Two runs found 29 and 17 mismatches in external RAM and none in the on-chip region. The compact bank uses the on-chip region for delay buffers. The [stock loader](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/FirmwareLoader.hpp) still uses external RAM during transfer. Loading succeeded just after rack power and USB had both been disconnected. The cause of the errors is unresolved. Keep saved slots unchanged while investigating recurring errors. This observation does not establish a general fault with Lich modules.

For unresolved problems, [open an issue](https://github.com/CalmyJane/Licher/issues/new) with your board revision if known, firmware, operating system, release or commit, commands, exact error text and patch routing. Remove personal paths and identifiers from logs.
