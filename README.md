# Sunsetter: Multi Band Reverb

A free multi-band reverb by **2182kHz**. Sunsetter splits your audio into four bands
(200 / 700 / 2000 Hz crossovers) and gives each band its own reverb, so you can, for
example, keep the low end tight and dry while the top end shimmers. The four bands are
summed into a harmonic saturator for warmth and glue.

Formats: Audio Unit and VST3 (macOS).

## Controls

Per band (L, LM, HM, H):

| Control | Range |
|---|---|
| Type | Room, Plate, Hall, Lush, Shimmer |
| Pre-Delay | 0 to 500 ms |
| Size | 0 to 100% |
| Decay | 0 to 100% (about 0.3 s to 12 s) |
| Dry / Wet | 0 to 100% each |

Global: **Harmonic Drive** (0 to 100%), **Harmonic Gain** (-24 to +12 dB), **Harmonic Mix** (0 to 100%).

Drag a knob up or down to turn it (hold Shift for fine control), scroll over it, or
double-click to reset it. Values appear above a knob while you drag it.

## Presets

Factory presets come from [`assets/presets.csv`](assets/presets.csv) and appear in your
DAW's preset menu. To add or change presets, open that file in any spreadsheet app
(Numbers, Excel, Google Sheets), edit it, export it as CSV with the same name, and rebuild:

- One row per preset. The first column is the name shown in the DAW.
- Leave a cell empty to use the default value.
- Type cells take a name: Room, Plate, Hall, Lush or Shimmer.
- Numbers are in the same units the knobs show (ms, %, dB).

## Building

Every push to GitHub builds and validates the plugin automatically
(`.github/workflows/build.yml`). Download the result from the **Actions** tab.

To build on a Mac instead, install Xcode command line tools, CMake and Faust
(`brew install cmake faust`), then:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Bump `VERSION` in `CMakeLists.txt` with each release so DAWs rescan the plugin.

## Project files

| File | What it is |
|---|---|
| `Sunsetter.dsp` | The sound: every control, range and default (Faust language). |
| `assets/` | Artwork, the Lexend font, and `presets.csv`. |
| `Source/Layout.h` | Where each knob sits on the background. |
| `Source/PluginEditor.*` | Draws the interface and handles the knobs. |
| `Source/PluginProcessor.*`, `ParamCollector.h`, `faust-arch.h` | Connect the DSP to the DAW and load presets. Parameters are read from `Sunsetter.dsp` automatically. |
| `CMakeLists.txt` | Build recipe. |

## License

Sunsetter is free software, released under the **GNU Affero General Public License v3**
(see [`LICENSE`](LICENSE)). It is built with:

- [JUCE](https://juce.com), used under the AGPLv3.
- The [Faust](https://faust.grame.fr) libraries. The reverb engine (`re.jpverb`, by Julian
  Parker) is GPL2+; the other Faust library functions used are under permissive licenses.
- The [Lexend](https://fonts.google.com/specimen/Lexend) font, under the SIL Open Font
  License (`assets/Lexend-OFL.txt`).

Sunsetter and 2182kHz are names of Jeremy Clark's 2182kHz project.
