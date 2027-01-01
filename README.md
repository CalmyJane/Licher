# Licher

**Ten bass sounds, one envelope and stereo effects for the [Befaco Lich](https://www.befaco.org/lich/).** Plug in a mono synth, set the length of your bass notes with **Shift + C**, then turn **A** and **B** up together. Tap **Button 2** on the downbeat to clear the effects and return to your base release. Everything runs on the module.

[Listen to all ten presets](https://github.com/CalmyJane/Licher/releases/latest/download/Licher-demo.wav) · [Deutsch](docs/DE.md) · [Playing guide](docs/PLAYING.md) · [Build and modify](docs/BUILD.md) · [Troubleshooting](docs/TROUBLESHOOTING.md)

The one-minute stereo WAV uses the actual Licher DSP with a synthetic bass line. Each digit gets six seconds, starting at **0**. Listen for the build and the Drop four seconds into each section. The [demo source](examples/demo.cpp) runs without hardware.

**Using a second Lich?** [Licher Motion](docs/MOTION.md) maps two theremin antennas to CV with independent gesture loops. Its ten presets pair grooves, LFOs, random modulation and steady voltages. Preset 2 starts with groove on the left and LFO on the right. This optional patch uses both audio outputs for control voltages. Disconnect them from the audio chain before loading it.

## Load Licher

**Tested on** a Cortex-M7 Lich at 48 kHz and 32 frames per block. The bass installer supports stock OpenWare v22.5.0 and [v23.0.0](https://github.com/RebelTechnology/OpenWare/releases/tag/v23.0.0). See the [build and device checks](docs/BUILD.md#device-test) for tested versions. The bass bank is untested on the older Cortex-M4. All ten sounds fit in one OWL patch. **For a standalone rig, install to flash and test a cold start.** A RAM test disappears when power is removed.

1. For the Groove and Duck controls below, clone the repo and [build the compact bank](docs/BUILD.md#build-from-source). Open PowerShell in the folder containing `requirements.txt`. The [release ZIP](https://github.com/CalmyJane/Licher/releases/latest/download/Licher.zip) includes the bank and guide from that release. Earlier releases use C for release and D for detail.
2. Use 64-bit Python 3.12. Install the MIDI dependency once.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

3. Turn monitoring down. Power the rack normally, connect the square **USB-B** port with a data cable and close any application using the Lich MIDI ports. Check the connection.

```powershell
.\.venv\Scripts\python.exe tools/lich.py
```

4. Look for `Firmware: Lich v22.5.0` or `Firmware: Lich v23.0.0`. Keep rack power and USB connected. The next command **interrupts audio and writes flash slot 1**. It accepts a confirmed empty 8 MiB store or an existing Licher bank in slot 1. It refuses to overwrite a different patch. The system firmware, bootloader and calibration settings stay unchanged.

```powershell
.\.venv\Scripts\python.exe tools/lich.py --install
```

5. Wait for `Verified flash slot 1` and `Active slot 1`. The loader reads every byte back and compares it with your build. A different previous Licher bank is backed up under `build/backups/` before replacement. An identical bank skips the flash write.

### Before a show

Mute the monitor, power down the rack and unplug USB-B. Wait 30 seconds. Power up the rack **without USB**. The display should show **1** (Dub). Turn PATCH without pressing it, play notes and check the audio and CV returns. [Slot 1 is the factory startup slot](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=5). The installer keeps any custom startup settings. If another patch starts, see [startup troubleshooting](docs/TROUBLESHOOTING.md#loading).

For an additional read-only check, reconnect USB without a second restart and run

```powershell
.\.venv\Scripts\python.exe tools/lich.py --verify
```

**Temporary audition only** — `tools/lich.py --load-ram` interrupts audio and replaces the unsaved RAM patch. It leaves saved slots untouched. Seeing `Active patch: Licher` alone does not establish that it will boot.

## First sound

| Source | Destination |
| --- | --- |
| Mono synth audio | Lich IN L |
| Note gate | Lich GATE IN 1 |
| Lich OUT L and OUT R | Mixer left and right |
| Lich CV OUT 1 | Synth filter modulation input |
| Lich CV OUT 2 | VCA control input, **VCA MOD** on the East Beast |

Start with **A** and **B** at 9 o'clock, **C** and **D** fully down. The bass bank ignores IN R. Play short notes, raise the monitoring level slowly and turn **PATCH** one click right from 1 to 2 for the sub-octave.

- **PATCH** selects 0–9 in either direction. Turn without pressing. A press belongs to OpenWare and can switch away from Licher.
- **A** opens the filter, changes timbre, raises sustain and extends the release. **B** brings in the effect.
- **C** adds to the filter CV and **D** ducks the VCA envelope. Try [Motion](docs/MOTION.md) OUT L into C and OUT R into D. Use the small attenuators for depth. Both reach full modulation at 5 V.
- **Button 2** toggles Drop. The effects clear and release returns to its base length. Groove on C and Duck on D keep following the knobs and incoming CV. The second LED stays lit during Drop. Tap again to bring the build back.
- Hold **Button 1** for [release on C and detail on D](docs/PLAYING.md#playing-without-a-theremin).

## Presets

| Demo | Digit | Sound | Shift + D |
| --- | --- | --- | --- |
| 0:00 | 0 Clean | Unity audio with envelope and filter CV still active | Filter movement |
| 0:06 | 1 Dub | Dotted stereo echoes and reverb | Delay drift |
| 0:12 | 2 Sub | Mono octave below the bass | Sub brightness |
| 0:18 | 3 Reese | Moving detuned layers | Beating rate |
| 0:24 | 4 Pluck | Tuned resonator with short echoes | Fine tuning |
| 0:30 | 5 Bloom | Pitch-shifted shimmer and long reverb | Shimmer level |
| 0:36 | 6 Acid | Envelope-driven wah | Resonance |
| 0:42 | 7 Slice | Alternating rhythmic repeats | 2, 4, 8 or 16 slices per beat |
| 0:48 | 8 Crush | Wavefolding and digital grit | Bit depth |
| 0:54 | 9 Orbit | Stereo ring modulation and echoes | Stereo phase |

For the full CV map, clock sync, East Beast wiring and optional Moog Etherwave Plus, see [Playing Licher](docs/PLAYING.md). For new sounds, start with [changing Dub's delay time](docs/BUILD.md#make-your-first-change).

## Project

Licher is an independent project by Calmy Jane built with [OwlProgram](https://github.com/RebelTechnology/OwlProgram/tree/a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a). The [legacy firmware experiment](firmware/README.md) is a separate project for an older board. Please [report issues](https://github.com/CalmyJane/Licher/issues/new) with your board, firmware, connections and steps to reproduce.

## License

The original Licher code and documentation are available under the [MIT License](LICENSE). The compiled patch includes OwlProgram startup code and is distributed under GPLv3. The release ZIP includes its matching sources and [third-party notices](docs/LICENSING.md).
