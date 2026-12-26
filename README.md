# Mawj

Mawj is an independent JUCE/VST3 vocal tuning project focused on editable maqam intonation. It is not derived from QPitch. QPitch may be consulted as a technical reference only.

## Starter profiles

The `profiles/` folder now includes Rast (C), Bayati (D), Hijaz (D), Nahawand (C), Kurd (D), and Ajam (C). These are editable starter profiles, not a claim that each maqam has one universally fixed tuning. Bayati uses a common approximate teaching layout; the other entries use common interval templates and should be tuned against the intended performer, region, and repertoire before use. Values are in cents above the tonic; the octave is 1200 cents.

The Open University introduction to maqam Bayati gives approximate intervals of 100 cents (semitone), 150 cents (three-quarter tone), and 200 cents (tone), and explains that musicians may perform these pitches sharper or flatter: https://www.open.edu/openlearn/history-the-arts/introduction-music-theory-2-pitch-and-notation/content-section-8.3

## First milestone

- JUCE VST3 shell loads the bundled JSON profile files and displays the selected profile degrees in `Source/`.
- The processor now tracks monophonic pitch and reports the nearest enabled profile degree and cents offset. Audio still passes through unchanged; pitch shifting/correction is not implemented yet.
- Next: load and edit the profile JSON files dynamically in the plugin UI.
- Next: present each degree as cents from the tonic, with separate ascending and descending values, tolerance, and enabled state.
- Next: implement the pitch-shifting stage and connect correction amount, speed, and tolerance controls.

## Build on Windows

Install CMake 3.22+ and Visual Studio 2022 with the Desktop development with C++ workload, then run from this folder:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target Mawj_VST3
```

The first configure fetches JUCE from GitHub. The VST3 output is under `build/Mawj_artefacts/Release/VST3/`.

## Profile format

See `profiles/profile.schema.json`, `profiles/index.json`, and `profiles/template.json`.




