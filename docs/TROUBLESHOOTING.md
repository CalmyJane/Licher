# Troubleshooting

[Start here](../README.md#load-licher) · [Wiring and controls](PLAYING.md)

Turn the monitor level down before changing cables or reloading a patch. Running `tools/lich.py` without arguments only asks for status. Run the following in PowerShell from the folder containing `requirements.txt` after installing the MIDI dependency.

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
| Unexpected device or bootloader | Stop. Boot normally into stock Lich firmware. The bass slot tools support v22.5.0 and v23.0.0 at 48 kHz, 24 bits and up to 128 frames per block. |
| Slot 1 is occupied or storage is uncertain | The installer will only update Licher or use confirmed empty storage. Preserve factory or custom patches. Use `--load-ram` for a temporary audition. |
| Invalid SysEx checksum | The module rejected the transfer. Check USB, try a direct port and retry a fresh RAM load with monitoring low. |
| Invalid checksum after RUN | The module accepted the transfer but rejected the copy to program memory. Stop repeated retries and investigate persistent failures before writing anything to flash. |
| Worked until restart | Check the command used. `--load-ram` is temporary. For a permanent bank use `--install` and [test startup without USB](../README.md#before-a-show). |
| Flashing E after a reset | Check the exact error with `tools/lich.py`. For `Error 0x70 Preventing reset program from starting`, see [Restart protection](#restart-protection). |
| Flash matches but another patch starts | Slot 1 is the factory default. To choose it explicitly on v22.5.0, first run `--install` to activate the verified bank. With slot 1 active, leave the encoder still, wait five seconds for any slot preview to expire, then hold PATCH for about four seconds to store the current settings. This saves the device settings too. Repeat the cold-start test. |

The two checksum checks occur in the [OpenWare upload code](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/FirmwareLoader.hpp) and [program copy](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/PatchDefinition.hpp). The loader can start a fresh upload after a latched checksum error. It checks both stages again.

The [Lich firmware](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich3/Core/Src/Lich.cpp) owns the startup selection. Licher's front-panel digit selects a sound within the bank. Always check actual audio after power-up. A matching flash readback alone cannot test the rest of the rig.

## Restart protection

After a software reset with power still connected, [OpenWare v22.5.0](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/ProgramManager.cpp#L577-L597) can skip the startup patch once to break a possible restart loop. We observed `Error 0x70 Preventing reset program from starting` with an intact bank on slot 1. The next boot loaded the bank without another upload.

Turn monitoring down, power off the rack, unplug USB-B and wait 30 seconds. Start on rack power alone and test sound and preset selection. Reconnect USB-B while the rack stays on and run `tools/lich.py --verify`. If the error returns, record the exact message and investigate before relying on the module live. A flashing E can also indicate other errors.

## Roll back a Licher update

Before replacing a different Licher bank, `--install` saves its verified binary to `build/backups/<sha256>.bin`. Keep that file with your live set. You can also extract a previous [release](https://github.com/CalmyJane/Licher/releases) into a separate directory. Copy the desired binary to `build/patch/Licher.bin` in the current loader directory, run `--install` there and repeat the cold-start check. Building again replaces the local binary.

## Playing

| Symptom | Next check |
| --- | --- |
| Silence | Turn PATCH to 0. Check the synth on IN L, both output cables, the mixer and the external VCA. IN R is ignored. Turn D fully down. |
| Groove is weak or missing | Patch Motion OUT L to C and CV OUT 1 of the bass bank to FILTER MOD. Keep the big C knob fully left, lower A and the synth cutoff, then open the small C attenuator and the synth's filter modulation depth. Select Motion preset 2. Check LED 2 for clock while the volume hand is live. Earlier banks used C for release or disabled C and D during Drop. |
| VCA stays low | Turn the big D knob fully down. Bring the small D attenuator up slowly. Half scale already gives maximum reduction. Check that CV OUT 2 goes to VCA MOD. |
| Release seems inactive | Use short gates on Gate In 1. Turn A down and close the small C attenuator. Hold Button 1 and sweep C through its previous setting. A held gate cannot enter release. |
| B sounds dry | Check whether LED 2 is lit. Tap Button 2 to exit Drop and select a preset other than 0. |
| C or D seems stuck after Shift | Sweep through the position used before Shift to pick the control up again. Incoming CV affects both pages, so close both attenuators before editing. |
| Knob by a CV jack has no effect | The small control attenuates the incoming signal. With no cable, use the large knob. |
| Digit or dot changes unexpectedly | Turn PATCH slowly without pressing. The host briefly changes the dot during its own slot preview. Hold 1 and tap 2 as a fallback. |
| Slice is out of sync | Send one pulse per quarter note to Gate In 2. A raw MIDI clock stream has a different rate. |

### Check the modulation path

Connect the first Lich by USB-B and run `tools/lich.py --meters` with the MIDI Python environment while playing. The current compact bank reports one second of minimum and maximum values as percentages of the nominal 10 V range. C and D include the large knob positions and the attenuated inputs. F and V are the requested filter and VCA voltages before conversion to analog. For example, `C000-045` means a swing of roughly 0 to 4.5 V at the control. This cannot measure the physical output jacks. If C moves while F stays at 50%, lower A and the C offset to leave room for accents.

## Hardware observation

On one M7 test unit, repeated upload errors also affected the earlier working Dub image. A temporary patch wrote and read 8,192 words in each of two host-provided memory regions. Two runs found 29 and 17 mismatches in external RAM and none in the on-chip region. The compact bank uses the on-chip region for delay buffers. The [stock loader](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/FirmwareLoader.hpp) still uses external RAM during transfer. Loading succeeded just after rack power and USB had both been disconnected. The cause of the errors is unresolved. Keep saved slots unchanged while investigating recurring errors. This observation does not establish a general fault with Lich modules.

For unresolved problems, [open an issue](https://github.com/CalmyJane/Licher/issues/new) with your board revision if known, firmware, operating system, release or commit, commands, exact error text and patch routing. Remove personal paths and identifiers from logs.
