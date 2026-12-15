# Broken Mathematics
Experimental monophonic modular mathematical instrument. Public source repository; licensing and distribution terms undecided. Instrument first; effect later.

## Test lab 0.6
Windows x64 Standalone and VST3. After a successful main build and publishing step, download the [rolling Standalone ZIP](https://github.com/s2000591/broken_maths/releases/download/continuous-test/Broken-Mathematics-Standalone-Windows-x64.zip) without signing in. The Actions artifact still includes both formats. Start with physical monitoring volume low. Drone is off by default; enable to hear the current patch without MIDI. Startup and unmute ramp takes five seconds from first active MIDI gate or Drone. Panic immediately mutes audio. 43 module types, 40 factory patches, resizable module-card editor, per-slot exception counts, post-safety stereo scope and patch file save/open (.bmpatch), undo/redo, bounded mutation, internal scope taps and active-route overview, and audio-rate route modulation with signal or exception sources, clickable patch graph, module help, example patches, output-path focus and live signal diagnostics. See [testing](docs/TESTING.md) and [safety](docs/SAFETY.md).

Build: `cmake -S . -B build -A x64`, then `cmake --build build --config Release`, then `ctest --test-dir build -C Release --output-on-failure`. Use `-DBM_PLUGIN=OFF` for core-only tests.

See [status](docs/STATUS.md), [design](docs/DESIGN.md), [architecture](docs/ARCHITECTURE.md), [DSP](docs/DSP_SPEC.md), [ideas](docs/IDEAS.md), [log](docs/CHANGELOG.md).
