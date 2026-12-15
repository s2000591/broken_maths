# Proposed UI direction (not approved final design)
Owner wants a new interface and reports that changing module types often yields silence; matrix does not reveal what matters. Main objective: make causality visible without sacrificing arbitrary networks.
## Proposed structure
- Central interactive patch canvas, nodes grouped/colored by function, named ports, visible signal/EX/modulation cables, clear L/R output nodes. Zoom, pan, selection, route editing and optional automatic layout.
- Contextual inspector for selected module/connection: full parameter names, ranges/defaults, descriptions, input requirements, actual levels and exceptions, compatible replacement suggestions, scope and example action.
- Searchable module and preset library; categories, short sound/use descriptions and explicit demo patches.
- Persistent transport/safety strip: MIDI/Drone, master, Panic, actual output meter and gate/fade state. No hidden or bypassed safety path.
- Secondary advanced matrix and route table; keep all pages available, focus active/relevant routes by default. Allow creation of new routes regardless of current relevance.
## Workflow
Select a module, inspect incoming/outgoing paths and live levels, preview/replace explicitly, compare with undo. Distinguish structural potential from observed activity; do not imply static controls are useless. Show missing inputs, DC/zero/nonfinite, no gate and output path issues. Never silently rewrite a patch to make sound.
## Current 0.6 bridge
Read-only graph and module inspector are experiments on top of existing editor, not the finished UI. Next design decisions: node density vs rack, inspector placement, scalable typography, small display support, keyboard workflow, route editing and graphical style. Ask owner for feedback after first use.
