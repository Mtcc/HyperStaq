# HyperBloom and Understory

Two synths on one core (JUCE 8, C++17, VST3 and AU).

| | HyperBloom | Understory |
| --- | --- | --- |
| Look | Anime, cel shaded | Paper forest, handwritten |
| Oscillators | SUPERSAW, PULSE, FM, VOX, PLUCK, CHIP, SINE | BOW, REED, CHIME, WHISPER, ROOT STRING, SEEDS, HOLLOW |
| Step sounds | Coin, Jump, Power Up, Laser, Boom, Warp | Drip, Chirp, Crackle, Gust, Cricket, Knock |

![HyperBloom](../docs/hyperbloom.png)
![Understory](../docs/understory.png)

**Signal path:** OSC A + OSC B + SUB + NOISE > FILTER > AMP (per voice) > talkbox > drive > crush > glitch and step sounds > unison > echo > reverb > compression > limiter

- **Stage:** drag on it to play two macros at once.
- **Modulation:** drag a coloured source chip onto a knob. 6 slots.
- **Glitch lane:** 8 buffer effects plus 6 sounds that follow the note being played.
- **Chip chord:** one voice races through a chord.
- **Arp:** 6 orders, 16 paintable steps. **Chord:** in-key chords from one finger.
- **MAKE IT / GROW IT:** a patch from typed words, offline.

Tests: configure with `-DHYPERCRUSH_TESTS=ON`, build `HyperBloomTests` or `UnderstoryTests`, run `ctest`. `--render=DIR` writes a WAV per preset and a demo, `--shots=DIR` writes screenshots.
