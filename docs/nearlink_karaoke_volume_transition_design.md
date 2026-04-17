# Nearlink Karaoke Volume Transition Design

## Background

Nearlink music normally uses device absolute volume. In this mode, framework volume is ignored.

For karaoke:

- `karaoke_enable=enable`
  - framework volume should become effective
  - device absolute volume should converge to max volume
- `karaoke_enable=false`
  - revert to current device absolute volume logic
  - framework volume should stop affecting Nearlink music

Direct switching causes a loud spike because framework-side gain and device-side absolute volume can overlap for a short time.

## Goal

Avoid audible jumps, especially sudden loud sound, when toggling karaoke.

## Solution

Introduce a short transition state driven by the Nearlink render loop:

- one transition step per rendered frame
- device absolute volume changes by `1` step each frame
- framework music volume changes in the opposite direction each frame
- transition step count is based on the device absolute volume delta

This keeps the total perceived loudness close to the pre-switch level.

## State Model

Nearlink karaoke volume mode has four states:

- `DEVICE_ABS`
- `TRANSITION_TO_FWK`
- `FWK`
- `TRANSITION_TO_DEVICE`

## Transition Rules

### Enable

1. Read current Nearlink device abs volume as `startAbs`.
2. Read current user music volume as `logicalVolume`.
3. Set transition target:
   - `targetAbs = maxVolume`
   - `startFwk = maxVolume`
   - `targetFwk = logicalVolume`
4. Switch Nearlink music to framework-controlled render path immediately:
   - `sharedSleAbsVolumeScene = false`
   - `isSleVoiceStatus = true`
5. Apply temporary framework volume `startFwk`.
6. On every rendered frame, advance one transition step.
7. When done, stay in `FWK`.

### Disable

1. Read current logical user music volume as `logicalVolume`.
2. Set transition target:
   - `targetAbs = logicalVolume`
   - `targetFwk = maxVolume`
3. Keep framework render path active during the transition.
4. On every rendered frame, advance one transition step.
5. When done:
   - restore `sharedSleAbsVolumeScene = true`
   - restore `isSleVoiceStatus = false`
   - restore stored framework volume back to `logicalVolume`
6. State returns to `DEVICE_ABS`.

## Per-frame Step

For every rendered frame while transition is active:

1. Move device abs volume by one level toward `targetAbs`.
2. Recompute framework temporary volume for the remaining steps.
3. Apply both updates in the same step.

## Volume Event Handling During Transition

When a new music volume set event arrives during transition:

- update `logicalVolume`
- do not break the current transition
- recompute the remaining framework target from the current position
- if the current direction is `TRANSITION_TO_DEVICE`, also update `targetAbs`

## Render-driven Scheduling

No dedicated timer thread is used.

`audio_service` calls `AdvanceNearlinkKaraokeTransition()` once per Nearlink render frame from the existing render loop. The policy side performs a no-op when no transition is active.
