# Broken Mathematics

Experimental monophonic modular mathematical instrument. Instrument first; effect later. C++20, JUCE, CMake, Windows, VST3 and Standalone.

Private experimental project; licensing undecided. Prototype, not a release.

Build: `cmake -S . -B build -A x64`, then `cmake --build build --config Release`, then `ctest --test-dir build -C Release --output-on-failure`. Use `-DBM_PLUGIN=OFF` for core-only tests.

See [status](docs/STATUS.md), [design](docs/DESIGN.md), [architecture](docs/ARCHITECTURE.md), [DSP](docs/DSP_SPEC.md), [ideas](docs/IDEAS.md), [log](docs/CHANGELOG.md).
