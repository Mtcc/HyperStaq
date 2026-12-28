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

### 1. Correct the stutter speeds

Status: pitched

- **Why:** The rate table is 4x too fast for its labels. 1/32 is set to 0.03125 beats, but a 1/32 note is 0.125 beats.
- **What:** Correct the table so each label matches its real note length.
- **Size:** Small
- **Risk:** Changes how existing sessions and presets sound.

### 2. Add automatic sound tests

Status: pitched

- **Why:** Nothing catches a change that breaks the audio.
- **What:** Test the gate, macros, filters, crusher and saved settings, and run the tests on GitHub for every push.
- **Size:** Medium
- **Risk:** Low. No change to the sound.

### 3. Fix the lowest bit depth and remove clicks

Status: pitched

- **Why:** At exactly 1 bit the crusher switches off instead of crushing hardest. Hard gate edges and knob moves can also click.
- **What:** Fix the 1-bit case and add short smoothing to the gate and main knobs.
- **Size:** Medium
- **Risk:** Slightly softens the gate edges.


## Done

Nothing yet.
