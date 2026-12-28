# NEONFORGE — Pocket Studio

A touch-first music sketchpad for Nintendo Switch handheld mode, with a futuristic studio-style interface.

## Current build
- 16-step beat sequencer with Kick, Snare, Hi-Hat and 808 lanes
- Large touch targets designed for handheld play
- Play/stop and tempo controls
- Channel mixer with per-lane level controls
- FX rack with toggleable delay, drive and space processing
- 808 touch keyboard for bass preview
- Joy-Con / controller navigation

## Build
GitHub Actions builds a Nintendo Switch `.nro` with devkitPro and uploads it as the `NeonForge-NRO` artifact.

## Controls
- Touch a step to toggle it.
- Touch bottom navigation to switch Beat / Mixer / FX Rack / Keys.
- Touch the mixer strips to set channel level.
- Touch FX module switches to enable or bypass effects.
- D-pad left/right selects a step; up/down changes page.
- A toggles the first lane's selected step.
- Plus: play/stop; Minus: lower tempo; Page Up: raise tempo.
- B / Escape: quit.

This remains an early prototype. Project save/load, piano roll, sample import, WAV export and more advanced synth controls are not implemented yet.
