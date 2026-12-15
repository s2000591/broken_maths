# First listening session
Download the rolling Standalone ZIP from Releases once publishing succeeds; no login required. Alternatively download the Windows Actions artifact after CI succeeds. Extract entire Standalone folder and run executable; or copy full VST3 bundle to VST3 location. Lower physical monitoring first. Enable Drone for continuous audio, or play MIDI notes. Startup fades in over five seconds from first MIDI note or Drone, so waiting silently does not bypass the ramp. Master starts low. Panic immediately mutes and unmuting restarts fade. Reset DSP recovers poisoned state. Factory selector loads complete patch; choose again to reset. Module changes and sliders edit current patch. Matrix columns source, rows destination; choose Signal/Exception and A/B ports; signed gains, zero disconnects; double click resets gain. Left/right selectors choose output slots. Host session stores current patch, not Drone.
## Factory patches (designed, not listened to yet)
- Reference Sine: basic MIDI pitch and sine reference.
- Logistic Radio: stepped chaotic amplitude and stereo map.
- Broken Division: slowly varying denominator with hard edges.
- Exception Telegraph: comparator forces division faults, event pulse drives envelope.
- Folded Geometry: modulated folding.
- Henon Dust: chaotic map and amplitude modulation.
- XOR Transmission: two sine signals through 16-bit XOR.
- Feedback Arithmetic: feedback loop through fold and adder.
- Staircase FM: quantized phase modulation.
- Sampled Chaos: clocked chaotic sample/hold and phase modulation.
Report preset, sample rate, format, exact edits, sound, exception count and any instability. Do not test loud.

## 0.3 additions
Save patch / Open patch writes or reads a .bmpatch file (same binary XML as session state). Loading a file leaves Drone as currently set; host restore disables it. Scope shows final stereo samples, decimated 4:1; not a precise measurement tool. EX counters on individual cards help locate nonfinite values. Matrix gain color teal positive, amber negative; clear page clears only selected output/input port page. Resize editor if needed. New patches: Circle Interference (circle-map AM), Tent Transmissions (smoothed tent-map phase modulation), Polynomial Organ (Chebyshev stereo), Bit Rotation (variable bit shift), Residue Clockwork (clock division and residue sequence), Singularity Sweep (oscillator phase divided by swept denominator). Report layout problems, exact patch, edits and audio behavior.

## 0.4 additions
Use Params 1-2 / 3-4 selector to reach extra controls. Matrix has Input A/B/C/D pages; unavailable inputs disabled. Bottom list shows all active routes. Scope selector switches from final stereo output to selected internal module signal and exception pulse (display only, +/-1 and nonfinite shown as zero). Undo/Redo restores configuration, not DSP runtime. Mutate makes small parameter and existing-route gain changes; no new connections or master changes, undo restores patch. Old .bmpatch files import via schema 1 migration; new files are schema 2. New presets: Lorenz Weather, Coupled Oscillations, Rational Interference, Shift Register Broadcast, Standard Map Drift and Four-way Collision. Test old patch loading and compare old sounds. Package includes build-info.json with version and commit.
## 0.5 additions
Choose source and target slots in ROUTE MOD; port selection follows the matrix page. Select a modulator signal or EX and set depth. Matrix value is base gain. A route may be active with zero base; purple indicates nonzero depth. Disconnect clears base and modulation. Clear page clears both. Changing a module to fewer ports clears incompatible extended routes. The all-route overview displays modulation source and depth. Modulation is delayed by exactly one sample. Old schema 1/2 files import without modulation. Use Undo to compare.
New factory patches: Breathing Circuit, Exception Relay, Inverted Carrier, Chaotic Crossfade, Rossler Atmosphere, Duffing Resonance, Complex Escape, Euclidean Static, Three-way Broadcast, Dead Zone Bass, Reciprocal Glass, Feedback Weather, Digital Rain, Fault Loom, Slow Orbit, Fractured Telegraph, Interference Chamber, Unstable Bridge. Start with low hardware monitoring volume. Test exception-driven routes using Exception Relay and Fault Loom; test zero-base routing using Inverted Carrier.