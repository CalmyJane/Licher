# Building and changing Licher

[Player guide](PLAYING.md) · [Troubleshooting](TROUBLESHOOTING.md) · [Source](https://github.com/CalmyJane/Licher)

## Build from source

If you downloaded **Licher.zip** from [Releases](https://github.com/CalmyJane/Licher/releases/latest), you can [load the included binary](../README.md#load-licher) immediately. To rebuild that binary, open the extracted folder containing `requirements.txt` and start with `python tools/build.py compact` below. The compact target uses the included sources in `vendor/OwlProgram` and needs no SDK checkout. You still need an Arm toolchain, which the script downloads on Windows.

The tested setup uses Windows, Git for Windows and 64-bit Python 3.12. Choose a short checkout path without spaces. Run these commands in PowerShell. A module is unnecessary for building and testing.

```powershell
git clone https://github.com/CalmyJane/Licher.git
Set-Location Licher
python tools/build.py compact
python -m unittest discover -s tests -v
```

A successful build writes `build/patch/Licher.bin`. It never opens MIDI. To play it, use the [USB-B instructions](../README.md#load-licher) in this same directory.

The first Windows build downloads [xPack Arm GCC and Make](https://github.com/xpack-dev-tools) and verifies their SHA-256 checksums. [build.py](../tools/build.py) pins SDK revisions and checks the submodule revisions. Keep the tool cache in `.local/`. An unchanged checkout with the dependencies in place can rebuild offline. Outside Windows, provide Git, Make, Arm embedded GCC with newlib-nano and arm-none-eabi-objcopy on PATH. The non-Windows build is unverified.

| Command | Purpose |
| --- | --- |
| `python tools/build.py compact` | Tested 48 kHz bank for flash or RAM using the V13 program vector directly |
| `python tools/build.py motion` | Independent [CV processor](MOTION.md) for a second Lich, saved to `build/patch/LicherMotion.bin` |
| `python tools/build.py patch` | Alternate full SDK entry point. This is also the default when no target is specified |
| `python -m unittest discover -s tests -v` | Validates the current binary, SysEx framing and simulated MIDI transfers. The optional firmware test skips when no firmware was built |

The patch and compact targets replace the same bass binary. Run the compact target last for the tested configuration. Motion has its own output. The optional [old-board firmware experiment](../firmware/README.md) is unrelated to playing the bank. Never send that system image to a Cortex-M7.

## Run the audio tests

From an x64 Visual Studio developer shell after building the patch, run

```powershell
cl.exe /nologo /std:c++17 /EHsc /O2 /W4 /Ipatch tests\dsp.cpp /Fo:build\dsp.obj /Fe:build\dsp.exe
.\build\dsp.exe
cl.exe /nologo /std:c++17 /EHsc /O2 /W4 /Ipatch tests\motion.cpp /Fo:build\motion.obj /Fe:build\motion.exe
.\build\motion.exe
```

With a native GCC C++17 compiler and an existing `build` directory, the equivalent is

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Ipatch tests/dsp.cpp -o build/dsp
./build/dsp
g++ -std=c++17 -O2 -Wall -Wextra -Ipatch tests/motion.cpp -o build/motion-test
./build/motion-test
```

Keep assertions enabled. [dsp.cpp](../tests/dsp.cpp) exercises all ten sounds, gate timing, pickup, release, encoder bounce and wraparound, segment writes, clock, sub-octave frequency, mono bass, Drop, transitions and stress at three sample rates. It also feeds the Motion outputs into the bass CV controls. [motion.cpp](../tests/motion.cpp) tests the sequencer, both LFOs, random and constant sources, two independent gesture loops, click timing and hand mapping. The host DSP tests do not establish device compatibility at those rates.

## Render a listening test

[demo.cpp](../examples/demo.cpp) plays one bass line at 120 BPM through the actual patch logic and effects. A small synthetic oscillator, filter and VCA stand in for the external synth. IN R is idle. Each six-second section starts at low A and B, turns both up and drops at four seconds. The output is a 60-second, 48 kHz stereo WAV in digit order.

Run from the root with an existing `build` directory. This writes `build/Licher-demo.wav` and leaves MIDI and the module alone.

```powershell
cl.exe /nologo /std:c++17 /EHsc /O2 /W4 /Ipatch examples\demo.cpp /Fo:build\demo.obj /Fe:build\demo.exe
.\build\demo.exe
```

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Ipatch examples/demo.cpp -o build/demo
./build/demo
```

## Make your first change

To lengthen Dub's repeats, change its first value in `Performance::recipes` from `0.75f` to `1.00f`. This places the first repeat on a quarter note. In `modesAndClock()`, update the free-running delay expectation from `45.0f / 124` to `60.0f / 124` and the clocked expectation from `0.375f` to `0.5f`. Run the native tests, build compact and run the Python checks. You can audition with `--load-ram` before [installing and checking startup](../README.md#load-licher). One second is the delay buffer limit.

To replace a sound, keep its digit and change its voice in [Voices.hpp](../patch/Voices.hpp). Keep the preset table and tests in sync. Allocate buffers during construction only. Clear effect history on preset switches, keep the direct bass centered and leave IN R out of the audio path.

## Source map

- [compact/Bank.cpp](../compact/Bank.cpp) checks board ID, audio format and block size, reads panel inputs, updates CV and renders one block. The tested path uses 24-bit samples in 32-bit stereo frames, 48 kHz, and at most 128 frames per block.
- [Performance.hpp](../patch/Performance.hpp) handles gates, buttons, pickup, timing and modulation. A 4 ms attack completes even on a short trigger. C adds to the filter target. D reduces the VCA envelope by up to 85%. CV outputs are limited to 50% and 80% of full scale (roughly +5 V and +8 V, unmeasured).
- [Effects.hpp](../patch/Effects.hpp) handles mono input, stereo delay, reverb, fades and output limiting. [Voices.hpp](../patch/Voices.hpp) runs one effect at a time. Slice borrows the ping-pong buffer. Changing sounds briefly fades through the dry input and clears the previous effect history.
- [Bank.hpp](../patch/Bank.hpp) controls selection and Drop. [Encoder.hpp](../patch/Encoder.hpp) samples PA0 and PA1 together once per block. It counts four net transitions per step, following the [Lich3 timer inputs](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich3/Core/Src/stm32h7xx_hal_msp.c) and the [STM32 encoder sequence](https://docs.dirba.io/rm0433-stm32h742-743-753-750/38-advanced-control-timers-tim1-tim8/#38322-encoder-interface-mode). OpenWare can rewrite the slot counter without changing the preset. A skipped phase discards that cycle, so very fast turns may miss a step.
- [Display.hpp](../patch/Display.hpp) refreshes the seven digit segments even during a slot preview. OpenWare controls the decimal point and also refreshes the digit, so faint extra segments may be visible.
- [LicherPatch.hpp](../patch/LicherPatch.hpp) maps the OWL parameters and reads the discrete gate and switch inputs. Stock [Lich3 firmware](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich3/Core/Src/Lich.cpp) combines each switch and gate. The patch reads the GPIO input registers separately on the Lich M4 and M7 only. On unknown hardware it falls back to the combined controls with Shift and clock disabled.
- [Motion.cpp](../compact/Motion.cpp) reads the second module's calibration and maps both hand inputs to CV. It samples the PATCH switch on PC10 separately from the encoder phases. A short click cycles the pattern length on release. OpenWare still handles slot changes if other patches are installed. [Gesture.hpp](../patch/Gesture.hpp) uses 32 KiB of static recording buffers for two hands, with a second page per hand to preserve the playing loop during click detection. The bass bank takes the resulting controls on A and B and ignores IN R. The compact bass bank reports [one-second ranges](TROUBLESHOOTING.md#check-the-modulation-path) for C, D and the two CV outputs.

### Device test

The 9,120-byte compact build keeps C and D active during Drop. Native tests cover modulation changes during Drop in all ten presets. With A and B at zero in Dub, the filter and VCA commands matched a second run with no Drop toggles for every block of a 16-step Motion sequence. An M7 simulation of the compiled patch also checked both CV commands after pressing Drop.

The previous 9,128-byte compact bass bank with Groove and Duck passed both RAM load checks on a Cortex-M7 Lich at 48 kHz with [OpenWare v23.0.0](https://github.com/RebelTechnology/OpenWare/releases/tag/v23.0.0). The installer wrote user slot 1 and verified all bytes, the active slot and the running patch. The [meters](TROUBLESHOOTING.md#check-the-modulation-path) reported live data. The installer only changes the patch, so updating OpenWare is a separate operation.

The earlier 8,912-byte compact bass build passed both RAM load checks on a Cortex-M7 Lich with stock v22.5.0, 48 kHz and 32 frames per block. The module reported `Licher BASS 1`, 12–13% CPU in Dub and 429,440 bytes of allocated audio buffers. USB messages on the preceding encoder build confirmed forward and reverse selection and wraparound. The bass bank has yet to be tested on a Cortex-M4.

The same binary was stored in user flash slot 1 and read back byte-for-byte. The [USB tool](../tools/lich.py) uses the [OpenWare MIDI handler](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/MidiHandler.cpp) for patch STORE and SEND. It compares all bytes, checks the transfer CRC and confirms the active slot and program memory use. The tool leaves startup settings intact. A [cold start without USB](../README.md#before-a-show) tests the saved startup selection separately.

In the native tests, [bassSweep](../tests/dsp.cpp) measures the fundamental after folding stereo down to mono. With 45, 80 and 110 Hz sine waves at 0.125 amplitude and Shift + D at 72%, presets 1–9 retained at least 1.21 times the input fundamental with A and B at 12%, and 1.05 times with both at maximum. Clean stayed at unity. The Motion pairing test feeds preset 2 into Dub with a held note, A and B at zero and full C/D attenuation knobs open. It observes four accents and about 4.12 V of extra filter command at the strongest peak. These are software measurements, independent of the East Beast and mixer levels.

To check the encoder build, keep monitoring low. Start at 1, turn two clicks clockwise to 3, then three back through 2, 1 and 0. Another click left should give 9. Wait five seconds and check that 9 stays selected. Verify that Drop and any virtual hand settings survive a preset change.

See [troubleshooting](TROUBLESHOOTING.md#hardware-observation) for the upload issue observed on one board.

## Sharing changes

Please include the test commands and results with proposed changes. For sound changes, describe the input, preset and knob positions so another player can reproduce what you heard. Identify simulations and physical tests separately. Keep generated binaries, tool caches and local diagnostics outside Git.
