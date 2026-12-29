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

None pitched right now. The next run can add new ones.

## Done

### HyperCrush v3 (2026-12-28, requested by Matt in chat, commit "HyperCrush v3")

- New HD engine: VOX, GLITCH, NEON, HYPER, ECHO, HALO, GLOSS, new drive modes, limiter.
- Modulation: 2 LFOs, envelope, drift, 6 slots, EVOLVE, MUTATE, patches from typed words.
- New interface, 20 new presets, user preset saving, undo, A/B.
- The v2 sound is kept as the CLASSIC engine. Older sessions and the v2 presets use it automatically.

This also covered the three ideas that were pitched here:

1. **Correct the stutter speeds:** labels match real note lengths in HD. CLASSIC keeps the old speeds so old sessions do not change.
2. **Add automatic sound tests:** see `Tests/Main.cpp`, run on GitHub for every push to main.
3. **Fix the lowest bit depth and remove clicks:** fixed in HD. CLASSIC is unchanged.
