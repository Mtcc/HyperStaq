# HyperBeat and Seedpod

Two drum machines on one core (JUCE 8, C++17, VST3 and AU). Every sound is synthesized. There are no samples.

| | HyperBeat | Seedpod |
| --- | --- | --- |
| Sounds | KICK, SNARE, CLAP, HAT, CYMBAL, TOM, ZAP, CHIP, BOOM, COWBELL | LOG, HIDE, TWIG, SHAKER, LEAVES, GOURD, DROP, STONE, HUSK, BOWL |

![HyperBeat](../docs/hyperbeat.png)
![Seedpod](../docs/seedpod.png)

- **8 pads:** any sound on any pad, with tune, decay, tone, snap, drive, pan, level, room send and choke.
- **Pattern:** 4 patterns, chains, a glitch lane. Steps can be hit, accent, ghost, x2, x3, x4, 50% or 1 in 4 bars. Each lane can be 1 to 16 steps long.
- **Beat maker:** 8 styles, a weirdness control and one-click fills.
- **MIDI:** notes 36 to 43 play the pads, 48 and up plays the selected pad in tune (60 is its own pitch). DRAG MIDI drops the beat into the DAW.
- Shift-click a lane name to solo it, right-click to mute it.

Chance and chaos follow the song position, so a bounce matches what you heard.

Tests: `HyperBeatTests` and `SeedpodTests`, same options as the synths.
