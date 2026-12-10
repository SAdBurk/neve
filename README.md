# Purr73

A class-A transformer preamp and inductor-style EQ in the spirit of the classic '73 console module, with a purple panel and Olympinyan, a black cat.

![Purr73 UI](docs/ui.png)

## Controls

| Control | Range | What it does |
| --- | --- | --- |
| Gain | -20 to +30 dB, 5 dB steps | Drive into the class-A stage. More gain, more 2nd-harmonic grit. Trim with Output. |
| High 12k | ±16 dB | Fixed 12 kHz high shelf |
| Mid Freq / Mid | 360, 700, 1.6k, 3.2k, 4.8k, 7.2k Hz / ±18 dB | Broad bell |
| Low Freq / Low | Off, 35, 60, 110, 220 Hz / ±16 dB | Low shelf with the inductor bump just above the corner |
| High Pass | Off, 50, 80, 160, 300 Hz | 18 dB/oct |
| EQ In | on/off | Bypasses the three EQ bands (not the high pass) |
| Phase Flip | on/off | Inverts polarity |
| Output | -24 to +12 dB | Output trim |

Signal path, all at 4x oversampling: gain, class-A stage (biased tanh, mostly 2nd harmonic), high pass, EQ, output transformer (symmetric tanh, mostly 3rd harmonic), output trim. This is an approximation by ear and by spec, not a circuit-level model of any hardware.

## Build

Needs CMake 3.22+ and a C++17 compiler. JUCE 9.0.7 is downloaded at configure time.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build --config Release --parallel 4
```

```bash
ctest --test-dir build -C Release --output-on-failure
```

Plugins land in `build/Purr73_artefacts/Release/`. On Linux, install the JUCE deps first: `libasound2-dev libfontconfig1-dev libfreetype-dev libx11-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev`. On a Mac, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` for a universal binary.

The `build` GitHub Actions workflow builds macOS, Windows and Linux and uploads the plugins as artifacts.

### Formats

- **VST3**: every platform.
- **AAX**: macOS and Windows, from the AAX SDK bundled with JUCE. Unsigned AAX plugins load only in Pro Tools Developer. Retail Pro Tools needs the plugin signed with PACE wraptool, which takes an Avid developer account and a PACE iLok signing account.
- **VST2**: Steinberg no longer licenses the VST2 SDK. If you have a copy of the 2.4 SDK, configure with `-DVST2_SDK_PATH=/path/to/vstsdk2.4` and a `VST` plugin is built too.

### Licences

JUCE is AGPLv3 or commercial. Selling or giving away closed-source builds needs a JUCE commercial licence. The bundled AAX SDK is GPLv3 or an Avid licence.

## Install

Copy the plugin to your plugin folder and rescan in your DAW.

| | VST3 | AAX |
| --- | --- | --- |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Application Support/Avid/Audio/Plug-Ins/` |
| Windows | `C:\Program Files\Common Files\VST3\` | `C:\Program Files\Common Files\Avid\Audio\Plug-Ins\` |
| Linux | `~/.vst3/` | |

On macOS, a plugin downloaded from GitHub is quarantined. Clear it with `xattr -dr com.apple.quarantine <plugin>` before you rescan.
