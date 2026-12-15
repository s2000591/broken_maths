# Output safety — prototype
Start with hardware monitor/headphone volume low. Digital limits do NOT guarantee safe sound pressure. Chaotic signals can be harsh and high-frequency. No claim of certified hearing protection.
1. Internal graph may propagate NaN/Inf. Only output taps sanitize nonfinite to zero and bound finite values to +/-8.
2. Independent per-channel 12 Hz DC blocker.
3. tanh soft saturation; smoothed master/gate (8 ms), default master 0.12; core hard cap +/-0.5.
4. Plugin final finite check and hard cap +/-0.25 (-12.04 dBFS sample peak; not true peak). This is an amplitude ceiling, not a lookahead limiter or loudness meter.
5. Five-second linear startup ramp from zero after prepareToPlay, and after releasing Panic. Patch loads/reset add 250 ms ramp. Drone is off by default and not persisted. Panic mutes immediately, does not stop calculation, and resets startup ramp. Note gate uses smoothing. Always audition at low volume.
Remaining work: independent safety unit tests for plugin ramp and cap, DC after nonlinear stage/true peak/loudness monitoring, click-free graph edits and protection against sustained high-frequency noise; evaluate CPU and host behavior.
