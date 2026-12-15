# Development log
## 2026-12-15 — 0.6 patch observability
Owner reports module swaps often go silent, patch relevance difficult to see and new UI needed. Added metadata for all modules, category menus, output-path reachability, matrix focus, graph/inspector, block telemetry and undoable module example patches. Kept existing factory bank, schema and safety chain. 0.5 CI succeeded; 0.6 verification pending.
## 2026-12-15 — 0.5 dynamic routing
Added per-route audio-rate gain modulation from signal or exception outputs, explicit previous-sample timing, zero-base active routes, route inspector and schema 3 migration. Added eight modules and 18 factory patches, preserving previous 22 patch definitions. Updated mutation and regression tests. 0.4 CI succeeded; 0.5 verification pending.
## 2026-12-15 — 0.4 test lab
Expanded descriptor capacity to four inputs and four parameters, with schema 1 migration and existing presets retained. Added six modules, six factory patches, undo/redo, bounded mutation, internal scope selection and active-route overview. Added regression tests and build identity metadata to standalone package. 0.3 CI succeeded; 0.4 verification pending.
## 2026-12-15 — 0.3 test lab
Owner reports existing factory presets are acceptable; UI is rough. Added eight module types, six patches, extracted editor, resizable module cards, routing matrix styling/clear page, patch save/open, post-guard scope, per-slot exception counters and optional port names. Added registry, scope and concurrent mailbox tests. Existing factory bank and safety code unchanged. Build and visual/audio verification pending.
## 2026-12-15 — updater distribution
Run 49502854281 completed successfully and produced the Windows artifact. Added automatic rolling prerelease Standalone ZIP publication after successful main CI, so the updater can use a public direct HTTPS URL without GitHub CLI. Publication verification pending; no DSP changes.
## 2026-12-15 — safety refinement
Extracted final OutputGuard for direct unit testing; startup ramp is armed until first active gate, including Drone after idle, and Panic rearms it. Added ramp, cap and nonfinite tests. Verification pending.
## 2026-12-15 — 0.2 test lab
Owner made repo public and requested larger test batch, presets, Standalone, Drone, hearing protection and 5-second fade. Added registry, separate patch/runtime, graph scheduling, mailbox, factory patches, UI and state persistence, safety chain, test coverage and downloadable Windows CI artifacts. Chose conservative hard cap and disabled automatic Drone restore. Builds/listening pending.
## 2026-12-15 — bootstrap
Owner approved initial architecture, instrument-first scope and experimental invalid-value propagation. Added design documents and initial DSP prototype.
