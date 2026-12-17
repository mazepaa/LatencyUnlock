# LatencyUnlock

Beat Saber Quest mod focused on configurable audio latency compensation.

Target game build: 1.40.8_7379.

## Status

Experimental. Validate hook behavior and audio timing on-device before treating any latency value as effective. Automatic calibration based on note-cut deviation is intentionally disabled; use manual calibration and per-device profiles.

## Build

Built as a QMOD with QPM and the Android NDK through GitHub Actions. Pushes and pull requests trigger the build workflow.
