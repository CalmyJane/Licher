# Licensing and source files

The original Licher code and documentation are available under the [MIT License](../LICENSE). Copyright © 2026 Calmy Jane. Existing third-party work keeps its original notices and license terms.

For example, you can reuse the DSP in [Effects.hpp](../patch/Effects.hpp) and its local dependencies in another project, including a commercial one. When distributing copies or substantial portions of Licher, keep the copyright and permission notice from `LICENSE`.

## Compact RAM patch

The compiled `build/patch/Licher.bin` in the release ZIP includes the startup code from [Rebel Technology's OwlProgram](https://github.com/RebelTechnology/OwlProgram/tree/a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a). The combined patch is distributed under [GNU GPL version 3](https://github.com/RebelTechnology/OwlProgram/blob/a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a/LICENSE). The ZIP ships its sources alongside it. If you redistribute the binary, keep the license notices and provide the corresponding source under GPLv3. For a modified release, identify your changes and their dates and supply the matching updated sources.

| Location in Licher.zip | Contents |
| --- | --- |
| `patch/`, `compact/` | Licher panel, DSP and entry point |
| `tools/build.py`, `tools/owl.py` | Build and packaging instructions |
| `vendor/OwlProgram/Source/` | Unmodified startup assembly, linker script and three interface headers from the pinned SDK |
| `vendor/OwlProgram/LICENSE` | GNU GPL version 3 |
| `vendor/gcc-12.2.1/` | GCC license and GCC Runtime Library Exception 3.1 |
| `vendor/newlib-4.2.0/COPYING.NEWLIB` | newlib runtime notices |
| `SHA256SUMS.txt` | SHA-256 digests of the other files in the release package |

For the [compact build](BUILD.md#build-from-source), the Git checkout fetches the pinned SDK. The release ZIP includes the SDK files used by that build. The Windows build uses xPack Arm GCC 12.2.1-1.2. See [the build script](../tools/build.py) for exact revisions, build flags and tool archive checksums.

## Other dependencies

The alternative SDK target pulls in [owl-dsp](https://github.com/RebelTechnology/owl-dsp/tree/5e4509edca120dbb257efa800b7819870ee7786e) with its own third-party notices. The optional firmware experiment uses [OpenWare v22.5.0](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/LICENSE) separately. Neither the system firmware nor the alternate patch binary is included in the release ZIP. The USB tool installs [python-rtmidi](https://pypi.org/project/python-rtmidi/1.5.8/) separately.
