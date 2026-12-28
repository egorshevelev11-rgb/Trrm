# NEONFORGE

A homebrew music sketchpad for Nintendo Switch, focused on futuristic trap.

## Current prototype
- 16-step pattern sequencer
- Kick, snare, closed hat and 808 bass voices
- Touchscreen step editing
- Joy-Con / controller navigation
- Tempo control and live playback
- SDL2 audio output

## Build
GitHub Actions builds a Nintendo Switch `.nro` with devkitPro and uploads it as the `NeonForge-NRO` artifact.

## Controls
- Touch a step cell to toggle it.
- D-pad left/right: select step.
- D-pad up/down: select lane.
- A: toggle selected step.
- L / R: change lane.
- Plus: play/stop.
- Minus: lower tempo; Page Up: raise tempo.
- B / Escape: quit.

This is an early prototype; project save/load, piano roll, mixer and WAV export are planned.
