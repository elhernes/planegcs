# planegcs SwiftPM Spin-off — Design Spec

- **Date:** 2026-05-19
- **Status:** Approved (design); pending implementation plan
- **Scope:** `deps/planegcs` (and a sibling `deps/eigen`)

## Context

FreeCAD's `planegcs` is the 2D geometric-constraint solver behind its
Sketcher. Machina Scribo needs a parametric sketcher; planegcs is a
mature, self-contained solver that fits. This effort lifts planegcs out
of the FreeCAD tree into a stand-alone, Swift-consumable SwiftPM
package.

Upstream lives at `src/Mod/Sketcher/App/planegcs/` in the FreeCAD
repository. The snapshot is taken from:

- FreeCAD HEAD: `5a5d8d0425fdb440fb5dcb47f1c48422d07d3267`
- Last commit touching the planegcs path: `64bc717c82c7188e9f102e5c121a2b5283320d17` (2026-03-17)

Source files (11): `Constraints.{cpp,h}`, `GCS.{cpp,h}`,
`Geo.{cpp,h}`, `qp_eq.{cpp,h}`, `SubSystem.{cpp,h}`, `Util.h`.

## Goal

A buildable, dependency-clean SwiftPM package that exposes planegcs as a
C++ target for macOS and iOS, consumed by Swift via C++ interop.

### Non-goals

- A clean/idiomatic Swift API over `GCS::System`. A placeholder Swift
  target is reserved for it; its design is a **separate later spec**.
- machina-scribo's consumption wiring (submodules, path dependency).
- A CMake build. SwiftPM is the only build system. This copy of
  planegcs exists solely for Swift project consumption.

## Migration strategy: snapshot copy

Vendor the **current files**, not a `git subtree`/`filter-repo` history
extraction.

Rationale: planegcs is coupled to FreeCAD at the `#include` layer, and
decoupling must rewrite those lines. Once decoupled, upstream changes
touching those lines conflict on merge regardless — so the subtree
payoff (clean `git pull`) is largely lost. The 233 FreeCAD commits
touching the path reference files and blame that won't exist in a
solver-only repo.

Instead: a single vendor commit, with provenance recorded in
`UPSTREAM.md` (FreeCAD SHA + path + snapshot date). Re-syncing later is
a reviewed `git diff <oldSHA> <newSHA> -- <path>` against a local
FreeCAD clone.

Every local divergence from upstream is marked with a greppable
`// PLANEGCS-LOCAL:` comment, so a future re-sync diff is auditable.

## Deliverables

Two snapshot-vendored SwiftPM packages, each its own git repository,
both under `deps/`:

- **`deps/planegcs`** — planegcs decoupled from FreeCAD, Boost-free,
  building as a C++ target for macOS + iOS.
- **`deps/eigen`** — the Eigen header tree as a SwiftPM package;
  planegcs's only external dependency.

## `planegcs` package layout

```
deps/planegcs/
  Package.swift
  UPSTREAM.md            FreeCAD SHA + path + snapshot date
  LICENSE                LGPL (inherited)
  README.md
  docs/superpowers/specs/ this spec
  Sources/
    PlaneGCSCxx/         C++ target — the actual product
      include/           public headers:
                           GCS.h, Constraints.h, Geo.h, SubSystem.h,
                           qp_eq.h, Util.h
                           planegcs_export.h      (new — shim)
                           planegcs_base_shim.h   (new — shim)
      GCS.cpp, Constraints.cpp, Geo.cpp, SubSystem.cpp, qp_eq.cpp
      planegcs_base_shim.cpp                       (new — shim impl)
    PlaneGCS/            Swift facade — placeholder stub, grows later
  Tests/
    PlaneGCSTests/       smoke test
```

`PlaneGCSCxx` is the real artifact. External Swift consumers import it
via C++ interop. `PlaneGCS` is an essentially-empty Swift target that
enables `.interoperabilityMode(.Cxx)` and is reserved for the future
Swift facade.

Header layout: public headers live in `include/`; `.cpp` sources sit in
the target root. Sources `#include "GCS.h"` and headers cross-include
each other (`"Geo.h"`, etc.) — all resolved via SwiftPM's
`-I include` for the target. `publicHeadersPath` defaults to `include`.

## FreeCAD decoupling — minimal-diff via shim headers

Guiding principle: change as few lines of the original `.cpp` sources as
possible, to keep upstream re-syncs cheap. Shim headers re-create the
small FreeCAD surface planegcs uses, so call sites stay untouched.

| Coupling | Sites | Treatment |
|---|---|---|
| `Base::Console` (logging) | ~20, all in `GCS.cpp` | New `planegcs_base_shim.{h,cpp}` re-implements `Base::Console` with `log`/`warning` methods. Output routes to a consumer-settable callback; default no-op. Only the `#include` changes; call sites untouched. |
| `Base::TimeElapsed` (timing) | ~6, in `GCS.cpp` | Same shim, backed by `std::chrono`. Provides `TimeElapsed` + `diffTimeF`. Call sites untouched. |
| `SketcherExport` (dllexport macro) | ~16, across `Geo.h`, `Constraints.h`, `GCS.h` | New `planegcs_export.h` with `#define SketcherExport` (empty — a static library needs no export macros). Replaces `#include "../../SketcherGlobal.h"`. Call sites untouched. |
| `<FCConfig.h>` | 1, in `GCS.cpp` | Delete the include — no `FC_*` macros are used anywhere in the sources. |

Net decoupling diff: ~5 `#include` line changes + 3 new shim files. No
call-site rewrites.

### Logging shim behavior

planegcs's solver logging is verbose debug/diagnostic output. The shim's
default callback is a **no-op** — appropriate for an iPad app. A
consumer may install a callback (e.g. route to `os_log` or stderr) for
debugging. The callback is process-global and set through a small
function declared in `planegcs_base_shim.h`.

## Boost removal

planegcs's Boost usage is minimal and is removed entirely — vendoring
even a Boost subset (BGL drags in `property_map`, `iterator`, `mpl`,
`config` — hundreds of headers via `bcp`) is not justified, and Boost on
iOS is a known pain.

- **Boost.Graph** — one block in `GCS.cpp` (~L1783–1801): builds an
  undirected `boost::adjacency_list`, then `add_vertex` / `add_edge` /
  `num_vertices` / `connected_components`. Replaced with a small
  union-find (disjoint-set) that computes the same connected-component
  labelling. This is the **only logic rewrite** in the project;
  isolated, self-contained, `// PLANEGCS-LOCAL:`-marked.
- **Dead includes** — `Constraints.cpp` includes
  `boost/graph/graph_concepts.hpp` and `Geo.h` includes
  `boost/math/constants/constants.hpp`, neither with any live use.
  Both deleted. (`<numbers>` already covers `std::numbers::pi` if any
  constant were needed.)

Result: planegcs has zero Boost dependency.

## `eigen` package

`deps/eigen` — Eigen receives the same snapshot treatment. Eigen is
already a clean stand-alone, header-only library upstream.

- Vendor the Eigen 3.4.x header tree **wholesale**. It is header-only
  (no build), and trimming to only the modules planegcs uses
  (`Core`, `Dense`, `QR`) is fragile — Eigen modules are
  interdependent.
- `UPSTREAM.md` records the upstream Eigen tag/SHA.
- A `CEigen` target exposes the header tree. SwiftPM requires a target
  to have at least one source file, so the target carries one trivial
  anchor `.cpp`; its real purpose is to export the `include/` path
  (which contains the `Eigen/` directory, so `<Eigen/Dense>` resolves).
- `PlaneGCSCxx` declares a dependency on the `eigen` package via a
  local path (`.package(path: "../eigen")`).

## Build configuration

- **C++ standard:** C++20 (`cxxLanguageStandard: .cxx20`). The sources
  already use `<numbers>`, `<future>`, and `<optional>`.
- **Platforms:** `.macOS(.v13)`, `.iOS(.v16)` — modern libc++ for
  `std::numbers` and `<future>`.
- **Interop:** C++/Swift interoperability is the consumer's opt-in. The
  `PlaneGCS` placeholder target sets `.interoperabilityMode(.Cxx)` so
  it is ready to import `PlaneGCSCxx`.

## Smoke test

`PlaneGCSTests` — a Swift test target (C++ interop enabled) that:

1. Constructs a minimal `GCS::System`.
2. Adds two points and a point-to-point distance constraint.
3. Solves.
4. Asserts the solver converges and the distance is satisfied.

Purpose: prove the package builds, links, and runs the solver on both
macOS and iOS — not to test solver correctness comprehensively.

## License & provenance

- planegcs is LGPL (FreeCAD Sketcher). Per-file LGPL headers are
  preserved verbatim; `LICENSE` carries the LGPL text.
- `UPSTREAM.md` records the exact FreeCAD SHA, source path, and
  snapshot date — the deterministic re-sync recipe.
- ⚠️ **Flag, not a blocker:** statically linking LGPL code into a
  closed-source iOS app carries known relinking obligations. To be
  resolved by the project owner before shipping; out of scope for this
  packaging work.

## Risks & open items

- **C++/Swift interop maturity** — `GCS::System`'s API passes
  `std::vector<double*>` and raw pointers. The smoke test will reveal
  how much of the surface imports cleanly. This informs (but does not
  block) the future Swift-facade spec.
- **iOS toolchain** — C++20 `<future>`/threading on iOS should be fine
  on the v16 SDK; the smoke test confirms it.
- **Eigen size** — wholesale vendoring adds a large header tree to the
  repo. Accepted: it is inert (header-only) and trimming is fragile.

## Out of scope

- The Swift facade beyond an empty placeholder target.
- The Swift API design over `GCS::System`.
- machina-scribo's consumption wiring.
- Any CMake build.
