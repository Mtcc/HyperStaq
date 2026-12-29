# HyperBloom

Hyperpop synth for VST3 and AU (JUCE 8, C++17). Shares its effects and look with HyperCrush.

![HyperBloom](../docs/hyperbloom.png)

**Signal path:** OSC A + OSC B + SUB + NOISE > FILTER > AMP (per voice) > TALK > SMASH > CRUSH > GLITCH > HYPER > ECHO > HALO > GLOSS > OUTPUT

| Part | What it does |
| --- | --- |
| OSC A / B | SUPERSAW, PULSE, FM, VOX (singing vowels), PLUCK (string model), CHIP, SINE (808s). Up to 7 unison voices each |
| Shape + Tone | Two character knobs whose meaning follows the oscillator type |
| FILTER | 24 / 12 dB low-pass, band-pass, high-pass, with drive, envelope and key tracking |
| VOICE | 16-voice poly, mono or legato with glide. CHORD plays in-key chords from one finger |
| ARP | 6 note orders, 16 paintable steps: play, rest, accent, octave up, ratchet, tie |
| GLITCH | 16 paintable steps: chop, roll, reverse, tape stop, octave up/down, crush, mute |
| Macros | BLOOM (open and wide), TALK (talkbox), WRECK (destroy), MELT (tape) |
| MODULATION | 2 LFOs, mod envelope, velocity, wheel, key, random, drift, pressure. 6 slots. Right-click a knob to assign |
| MAKE IT / MUTATE | Patch from typed words (offline word list, understands "no reverb") / new variation |

Tests: configure with `-DHYPERCRUSH_TESTS=ON`, build `HyperBloomTests`, run `ctest`.
`HyperBloomTests --render=DIR` writes a WAV per preset, a demo track and UI screenshots.
