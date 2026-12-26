# Mawj

Mawj is an independent JUCE/VST3 vocal tuning project focused on editable maqam intonation. It is not derived from QPitch. QPitch may be consulted as a technical reference only.

## Starter profiles

The `profiles/` folder includes Rast (C), Bayati (D), Hijaz (D), Nahawand (C), Kurd (D), and Ajam (C). These are editable starter profiles, not a claim that each maqam has one universally fixed tuning. Bayati uses a common approximate teaching layout; the other entries use common interval templates and should be tuned against the intended performer, region, and repertoire before use. Values are in cents above the tonic; the octave is 1200 cents.

The [Open University introduction to maqam Bayati](https://www.open.edu/openlearn/history-the-arts/introduction-music-theory-2-pitch-and-notation/content-section-8.3) gives approximate intervals of 100 cents (semitone), 150 cents (three-quarter tone), and 200 cents (tone), and notes that musicians may perform these pitches sharper or flatter.

## Current prototype

- JUCE VST3 shell with bundled JSON profiles and a live degree readout.
- Monophonic pitch tracking and nearest enabled maqam degree analysis.
- First real-time pitch-shifting pass using Signalsmith Stretch; controls for correction amount, retune speed, and tolerance.
- The DSP prototype has not yet been compiled or auditioned. It needs CMake and a C++ toolchain on Windows before its audio behavior can be verified.

## Build on Windows

Install CMake 3.24+ and Visual Studio 2022 with the Desktop development with C++ workload, then run from this folder:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target Mawj_VST3
```

The first configure fetches JUCE and Signalsmith Stretch from GitHub. The VST3 output is under `build/Mawj_artefacts/Release/VST3/`.

## Licensing note

Signalsmith Stretch is MIT-licensed; see [its repository](https://github.com/Signalsmith-Audio/signalsmith-stretch). JUCE has its own licensing terms; review [JUCE's current licensing options](https://juce.com/get-juce/) before distributing Mawj. Mawj has not selected a standalone license yet.

## Profile format

See `profiles/profile.schema.json`, `profiles/index.json`, and `profiles/template.json`.
