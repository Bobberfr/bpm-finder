# KeyTempo Analyzer (JUCE / VST3)

A real-time FL Studio analyzer plugin that estimates:
- Musical key (pitch class + major/minor)
- Tempo in BPM
- Separate heuristic confidence indicators

It is an **analyzer**, not an effect: it passes audio through unchanged.

## Build on Windows

1. Install **Visual Studio 2022** with the *Desktop development with C++* workload.
2. Install **CMake 3.22+** and **Git**.
3. Clone this repository and open a terminal in its root.
4. Configure and build:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

JUCE 8.0.6 is fetched automatically by CMake on the first configure, so an internet connection is needed.

The VST3 will be generated under a path similar to:

`build/KeyTempoAnalyzer_artefacts/Release/VST3/KeyTempo Analyzer.vst3`

Copy that `.vst3` bundle into your VST3 folder (commonly `C:\Program Files\Common Files\VST3`) and rescan plugins in FL Studio. The Standalone target is also generated.

## GitHub Actions

The included workflow builds the VST3 on Windows whenever you push to GitHub. Download the generated artifact from the Actions run.

## How to use

1. Put the plugin on the master channel or a mixer insert.
2. Play a representative section of the beat/song.
3. Give it at least 10–20 seconds for a more stable estimate.
4. Read the detected note + mode and BPM.
5. Press **RESET ANALYSIS** before analyzing a different song.

## Accuracy notes

This first version uses FFT-based chroma accumulation with Krumhansl-Schmuckler major/minor profiles for key estimation, plus spectral-flux onset detection and autocorrelation for tempo. The estimates improve with clear, tonal material and a steady beat.

No automatic key detector is guaranteed to be correct on every track. Chords, modal music, detuned samples, heavy distortion, sparse intros, swing, half-time/double-time grooves, and songs that change key can confuse it. BPM may report a half-time or double-time interpretation. Confidence is a relative heuristic, not a calibrated probability.

For best results, analyze a full representative section rather than only an intro or drum fill.
