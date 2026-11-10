# Sunsetter: Multi Band Reverb

A Faust rebuild of the Sunsetter design: a 4-band split (200 / 700 / 2000 Hz, 12 dB/oct)
feeding one reverb per band (L: Hall, LM: Lush, HM: Shimmer, H: Hall), summed into a
harmonic saturator (Drive 40%, Gain -10.8 dB, Mix 100%).

## Files

| File | What it is |
|---|---|
| `Sunsetter.dsp` | The sound: every control, range and default. |
| `assets/` | The artwork (background, knob bodies and pointers) and the Lexend font. |
| `Source/Layout.h` | Where each knob sits on the background (generated from the Canva layout). |
| `Source/PluginEditor.*` | Draws the artwork, turns the knobs, shows Type names and value readouts. |
| `Source/PluginProcessor.*`, `ParamCollector.h`, `faust-arch.h` | Connect the DSP to the DAW. Parameters are read from `Sunsetter.dsp` automatically. |
| `CMakeLists.txt` | Build recipe. Bump `VERSION` when you rebuild so DAWs rescan. |
| `.github/workflows/build.yml` | Builds and validates the Mac AU on GitHub's servers. |

## Hear it right now (no install)

1. Open https://faustide.grame.fr
2. Replace the editor contents with `Sunsetter.dsp`.
3. Click run, pick an audio file or your mic as input, and turn the knobs.

## Get a real Audio Unit (no Xcode needed)

1. Create a new **private** repo on GitHub.
2. Upload everything in this folder. If Finder hides `.github`, create it on
   GitHub instead: **Add file > Create new file**, name it
   `.github/workflows/build.yml`, and paste in that file's contents.
3. Open the **Actions** tab. The build starts on every push (or press **Run workflow**).
   It takes about 10 minutes and ends by running Apple's `auval` validator on the AU.
4. Open the finished run, download **Sunsetter-macOS**, and unzip it.
5. Unzip `Sunsetter.component.zip` and move `Sunsetter.component` to
   `~/Library/Audio/Plug-Ins/Components/`.
6. Downloaded plugins are quarantined by macOS. Clear that once in Terminal:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Sunsetter.component
   ```

7. Restart your DAW (Logic rescans AUs on launch).

A VST3 is in the same download for DAWs that prefer it (`~/Library/Audio/Plug-Ins/VST3/`).

## Build locally instead (optional)

Requires Xcode command line tools, CMake and Faust (`brew install cmake faust`):

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Using the interface

Drag a knob up or down to turn it (hold Shift for fine control), scroll over it, or
double-click to reset it to its default. Type knobs click between Room, Plate, Hall,
Lush and Shimmer, and show the name underneath. Values appear above a knob while you
drag it.

## Controls

Per band (L, LM, HM, H): **Type** (Room, Plate, Hall, Lush, Shimmer), **Pre-Delay**
(0 to 500 ms), **Size**, **Decay** (about 0.3 s to 12 s), **Dry**, **Wet**.
Global: **Harmonic Drive**, **Harmonic Gain**, **Harmonic Mix**.
The crossover points are constants at the top of `Sunsetter.dsp`.

## Licensing note

The reverb engine (`re.jpverb`) is GPL and JUCE is AGPL for non-commercial use.
Lexend is under the SIL Open Font License (`assets/Lexend-OFL.txt`), which allows embedding.
That is fine for personal use. Selling the plugin would need a JUCE license
and a non-GPL reverb.
