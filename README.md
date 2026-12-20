# LatencyUnlock

Beat Saber Quest mod focused on configurable audio latency compensation.

Target game build: 1.40.8_7379.

## Status

Experimental. Validate hook behavior and audio timing on-device before treating any latency value as effective. Automatic calibration based on note-cut deviation is intentionally disabled; use manual calibration and per-device profiles.

## Build

Built as a QMOD with QPM and the Android NDK through GitHub Actions. Pushes and pull requests trigger the build workflow.

## AI Disclosure

AI tools were used during the development of LatencyUnlock. AI assistance included:

- Generating and modifying C++ code.
- Debugging and troubleshooting implementation issues.
- Researching Beat Saber's IL2CPP classes, methods, and APIs.
- Investigating game integration and hooking approaches.
- Analyzing build errors and helping refine implementation details.

The project maintainer defined the project goals and feature requirements, directed development, reviewed AI-assisted changes, and performed testing on actual Quest hardware. AI-assisted code and suggestions were iteratively evaluated rather than accepted as automatically correct.

This disclosure is provided to make the use of AI in the development process transparent.