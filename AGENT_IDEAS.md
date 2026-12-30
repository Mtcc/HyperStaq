# HyperStaq: agent ideas

This file runs the background agent for this repo (the HyperCrush plugin).
Edit anything here, then commit and push to main. The agent reads it at the start of each run.

**How to steer it**
- Build an idea: change its status to `approved`
- Change an idea: rewrite it, then set `approved`
- Drop an idea: set `rejected`
- Add your own: copy the format and set `approved`
- Pause all building: set Mode to `paused`

The agent builds only `approved` ideas, top to bottom, one per run. It never approves its own.

Mode: active

## Direction

What the agent should focus on. Rewrite this freely.

- Make HyperCrush reliable and good sounding enough to release.

## Ideas

### 1. Stop old audio playing when bypass is switched

Status: pitched

- **Why:** The bypass delay only records while bypass is on, so switching to bypass first plays leftover audio from the last time it was used. In a test at 48 kHz, a silent input came out at 0.8 peak for 1332 samples (28 ms) with VOX on. The first use leaves a gap of the same length. Echo and reverb tails also freeze during bypass and come back when it is switched off (0.29 peak on a silent input after 10 seconds bypassed).
- **What:** Feed the bypass delay all the time, add a short crossfade both ways, and clear old tails when the plugin comes back on. Add tests for each case.
- **Size:** Small
- **Risk:** Low. Only the moment of switching changes.

### 2. Make the limiter catch peaks between samples

Status: pitched

- **Why:** The limiter only checks the samples themselves, so the real waveform can go over 0 dB and distort on playback or MP3/AAC export. Measured with 8x oversampling on the test song: FIZZY POP reaches +1.4 dB. With the input doubled, CLOUD SAVE reaches +1.3 dB and BUFFER UNDERRUN +1.0 dB.
- **What:** Detect the in-between peaks in the HD limiter and hold them at 0 dB. Add a test across all HD presets. CLASSIC is unchanged.
- **Size:** Medium
- **Risk:** Loud HD patches get slightly quieter at their peaks, so existing HD presets change a little. It may add a few samples of latency and some CPU.

### 3. Make "no" and "without" work in MAKE IT

Status: pitched

- **Why:** "no reverb" only skips the word reverb. "dreamy, no reverb" builds exactly the same patch as "dreamy", with Halo at 48%. "robot vocal without autotune" still sets Hard Tune to 100%.
- **What:** Make a negated word switch off its effect in the finished patch, wherever it appears in the sentence, and show it in the message (for example "dreamy, no reverb"). Add tests.
- **Size:** Small
- **Risk:** Low. Only prompts that use "no", "not" or "without" change.

## Done

### Anime HyperBloom, Understory, HyperBeat and Seedpod (2026-12-30, requested by Matt in chat, branch `synths-and-drums`)

- HyperBloom 1.1: anime interface, arcade glitch steps, chip chords, drag and drop modulation, 8 game presets.
- Understory: botanical synth on the same core, with its own oscillators, forest sounds, presets and paper forest interface.
- HyperBeat and Seedpod: synthesized drum machines with a beat maker, rolls, chance, uneven lane lengths and MIDI export.

### HyperCrush v3 (2026-12-28, requested by Matt in chat, commit "HyperCrush v3")

- New HD engine: VOX, GLITCH, NEON, HYPER, ECHO, HALO, GLOSS, new drive modes, limiter.
- Modulation: 2 LFOs, envelope, drift, 6 slots, EVOLVE, MUTATE, patches from typed words.
- New interface, 20 new presets, user preset saving, undo, A/B.
- The v2 sound is kept as the CLASSIC engine. Older sessions and the v2 presets use it automatically.

This also covered the three ideas that were pitched here:

1. **Correct the stutter speeds:** labels match real note lengths in HD. CLASSIC keeps the old speeds so old sessions do not change.
2. **Add automatic sound tests:** see `Tests/Main.cpp`, run on GitHub for every push to main.
3. **Fix the lowest bit depth and remove clicks:** fixed in HD. CLASSIC is unchanged.
