# Ideas (not commitments)
- Complex stateful mathematical machines, symbolic/iterative systems, modulo networks and bit manglers.
- More policies: Wrap, Invert, typed exceptions, separate near-singularity/overflow/domain events, event history.
- Modulated connection weights; graph compilation off audio thread for larger graphs.
- Named ports/parameters and per-module state, dynamic counts, graph visualizer.
- Inspect NaN/Inf propagation visually; scope, event history and sustained HF/loudness monitoring.
- Standalone patch library/import/export, randomize/mutate with undo, safe transition audition.
- External input effect build, gate and MIDI strategy.
- Explore musical usefulness before committing to a fixed module taxonomy.

- UI: clickable routing overview, source/destination names, search/filter module catalog, patch browser with tags, undo/redo, mutation with preview, per-module selectable scope and spectrum, exception timeline.
- Architecture: per-descriptor stable parameter and port IDs; migrate schema 1; separate compile plan from mutable runtime, preserve state across graph edits and smooth route changes. Consider a UI-independent patch codec.

- After 0.4: route modulation via explicit modulation source, typed event categories, stable per-port/parameter IDs and richer module state, graph cable visualization with selection, patch mutation strength and history labels, scope trigger/zoom and event timeline. Consider staged graph transitions and producer-side compilation for larger graphs.

- After 0.5: multiple modulation sources, route modulation transforms (rectify, threshold, hold), independent route smoothing, graph visualization and dependency diagnostics, richer exception categories, searchable preset/module browser and patch families.

- UI redesign: see UI_DIRECTION.md. Prioritize intelligibility and patch exploration over adding modules. Compare a node-canvas approach with a compact instrument rack plus inspector before committing to visual style.
