# NoctraVox — vocal processor VST3

NoctraVox is an original JUCE/C++ vocal-processing plugin project for Windows. It takes broad workflow inspiration from the publicly described ZETEO feature set, but uses its own name, code, interface and visual identity. It does not include KAG Audio assets, presets, source code or trademarks.

## Included
- VST3 and Standalone targets (64-bit)
- Dark charcoal / red interface
- Input and output gain
- Drive/saturation, tonal shaping and air control
- Six-band-style tone controls (simple broad tonal shaping in this prototype)
- Basic dynamics, gate and de-essing controls
- Reverb, delay, feedback, ducking, chorus and autopan controls
- Host state save/restore
- GitHub Actions workflow to build the Windows VST3 artifact

## Important DSP status
This is a **compilable prototype**, not a feature-equivalent commercial replacement. The Tune controls are currently UI/state parameters only; a transparent, high-quality pitch detection and correction engine is not implemented. Harmony generation, six independent parametric EQ filters, multiple preamp circuit models, tempo-synced note divisions, advanced formant shifting and preset browser/folders are also future milestones. The current EQ controls provide broad tonal shaping rather than six independent filters. Do not market this prototype as containing those unfinished algorithms.

## Build on Windows 10/11
Install:
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.22+
- Git

Then in PowerShell from this folder:

```powershell
cmake -B build -S . -A x64
cmake --build build --config Release --target NoctraVox_VST3
```

JUCE 8.0.6 is fetched automatically by CMake. The plugin bundle is generated under:

`build\NoctraVox_artefacts\Release\VST3\NoctraVox.vst3`

Copy the `.vst3` bundle to:

`C:\Program Files\Common Files\VST3`

Restart or rescan plugins in your DAW.

## Build on GitHub
1. Create a new empty GitHub repository.
2. Extract this project and upload/commit all files to the repository root.
3. Open **Actions** and run **Build Windows VST3**, or push a commit to `main`.
4. Download the `NoctraVox-Windows-VST3` artifact from the workflow run.

## Next development milestones
1. Add real-time pitch tracking and scale-aware correction.
2. Add harmony voices and formant-preserving pitch shifting.
3. Replace broad tone shaping with six independent parametric EQ bands and filters.
4. Add selectable preamp models and analog-style saturation.
5. Implement tempo-synced delay, ping-pong and ducking envelope.
6. Add preset browser, factory presets and user preset folders.
7. Add module bypass buttons, meters and proper per-module routing.

## License
This repository is a starter project. JUCE is fetched separately under its own license. Review JUCE licensing terms for your intended distribution and commercial use.
