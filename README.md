# Resonanz E-Guitar

Windows-only VST3 electric-guitar instrument built with C++17, JUCE 8 and CMake.

## Features

- Polyphonic six-string-inspired plucked-string synthesis using a damped Karplus-Strong physical string model.
- MIDI note input; plucked notes naturally decay after note-off.
- Amp models: US Clean, British Crunch and Modern High Gain.
- Selectable effects: None, Overdrive, Chorus, Delay and Reverb.
- Controls for amp gain, tone, string damping, pick position, effect mix and output.
- Output safety stage with peak gain reduction, soft clipping, finite-value sanitization and denormal flushing. `juce::ScopedNoDenormals` is also enabled per audio block.
- Parameter state is saved and restored by the host.

## Build on Windows

Requirements: Windows 10/11, Visual Studio 2022 C++ workload, CMake 3.22+, Git and an internet connection for the first configure (JUCE is fetched from its official repository).

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target ResonanzEGuitar_VST3 --parallel
```

The VST3 bundle is generated under `build/ResonanzEGuitar_artefacts/Release/VST3/` (the exact intermediate path can vary by CMake/JUCE version). Copy `Resonanz E-Guitar.vst3` to your DAW's VST3 directory, commonly `C:\Program Files\Common Files\VST3`.

## GitHub Actions

Push this repository to GitHub. The workflow `.github/workflows/build-windows.yml` configures with the Visual Studio 2022 generator on `windows-2022`, builds only the VST3 target, and publishes `Resonanz-E-Guitar-Windows-VST3.zip` as a downloadable Actions artifact. No Visual Studio discovery is attempted on a non-Windows runner.

## Important notes

- This is a functional first version / engineering baseline, not a commercial AmpliTube-equivalent product. The amp and effect algorithms are original lightweight DSP approximations; the physical string engine is a Karplus-Strong-family model, not a full finite-difference solver or measured pickup/cabinet convolution system.
- JUCE is fetched from its official upstream repository at tag `8.0.6`. Review JUCE's current licensing terms (GPLv3 or commercial licensing) before distributing binaries or source in a closed-source/commercial product: https://juce.com/legal/.
- Test the resulting plugin in a 64-bit DAW and rescan VST3 plugins after installation.
