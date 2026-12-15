# Development log
## 2026-12-15 — safety refinement
Extracted final OutputGuard for direct unit testing; startup ramp is armed until first active gate, including Drone after idle, and Panic rearms it. Added ramp, cap and nonfinite tests. Verification pending.
## 2026-12-15 — 0.2 test lab
Owner made repo public and requested larger test batch, presets, Standalone, Drone, hearing protection and 5-second fade. Added registry, separate patch/runtime, graph scheduling, mailbox, factory patches, UI and state persistence, safety chain, test coverage and downloadable Windows CI artifacts. Chose conservative hard cap and disabled automatic Drone restore. Builds/listening pending.
## 2026-12-15 — bootstrap
Owner approved initial architecture, instrument-first scope and experimental invalid-value propagation. Added design documents and initial DSP prototype.
