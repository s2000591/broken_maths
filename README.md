# Broken Mathematics
Experimental monophonic modular mathematical instrument. Public source repository; licensing and distribution terms undecided. Instrument first; effect later.

## Test lab 0.2
Windows x64 Standalone and VST3. After successful Actions build, download the Windows artifact from the run. Start with physical monitoring volume low. Drone is off by default; enable to hear the current patch without MIDI. Startup and unmute ramp takes five seconds from first active MIDI gate or Drone. Panic immediately mutes audio. See [testing](docs/TESTING.md) and [safety](docs/SAFETY.md).

Build: `cmake -S . -B build -A x64`, then `cmake --build build --config Release`, then `ctest --test-dir build -C Release --output-on-failure`. Use `-DBM_PLUGIN=OFF` for core-only tests.

See [status](docs/STATUS.md), [design](docs/DESIGN.md), [architecture](docs/ARCHITECTURE.md), [DSP](docs/DSP_SPEC.md), [ideas](docs/IDEAS.md), [log](docs/CHANGELOG.md).
