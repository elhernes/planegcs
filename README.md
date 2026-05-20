# planegcs

FreeCAD's 2D geometric-constraint solver, spun off as a stand-alone
SwiftPM package for Swift project consumption (macOS + iOS).

- `PlaneGCSCxx` — the C++ solver. Consume via Swift/C++ interop.
- `PlaneGCS` — placeholder for a future idiomatic Swift facade.

Decoupled from FreeCAD and Boost-free. See `UPSTREAM.md` for provenance
and `docs/superpowers/specs/` for the design. LGPL-2.1-or-later.
