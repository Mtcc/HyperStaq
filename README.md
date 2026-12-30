# HyperCrush

Hyperpop multi-effect for VST3 and AU (JUCE 8, C++17).

![HyperCrush](docs/hypercrush.png)

**Signal path (HD engine):** VOX > GLITCH > SMASH / CRUSH > NEON > FILTER > GATE > HYPER > ECHO > HALO > GLOSS > OUTPUT

| Module | What it does |
| --- | --- |
| VOX | Pitch, independent formant, hard tune to key. VOICE for one singer, POLY for chords and mixes |
| GLITCH | 16 paintable steps: chop, roll, reverse, tape stop, octave up/down, crush, mute |
| SMASH | Drive with 4x oversampling: hard, tube, fold, shred, digi |
| CRUSH | Bit depth to a true 1 bit, rate reduction, clock jitter |
| NEON | Resonators tuned to a chord in the song key |
| HYPER | Supersaw-style unison on any input |
| ECHO / HALO | Ducking ping-pong delay, shimmer reverb |
| GLOSS | Three-band upward and downward compression |
| MODULATION | 2 LFOs, envelope, drift, 6 slots. Right-click a knob to assign |
| EVOLVE | Moves the patch to new variations along the song, repeatable on every bounce |
| MAKE IT / MUTATE | Patch from typed words (offline word list) / new variation of the current patch |

**CLASSIC** is the v2 engine, unchanged. Sessions saved before v3 open on it automatically.

**Also here:** the synths [HyperBloom and Understory](Synth/README.md) and the drum machines [HyperBeat and Seedpod](Drums/README.md).

## Build

`./build.sh` on Apple Silicon. Tests: add `-DHYPERCRUSH_TESTS=ON`, build `HyperCrushTests`, run `ctest`.
`HyperCrushTests --render=DIR` writes preset audio (create `DIR/wav` first) and UI screenshots.

Fonts: Unbounded and Chakra Petch, SIL Open Font License (see `Resources/`).
