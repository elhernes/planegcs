# planegcs SwiftPM Spin-off Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Vendor FreeCAD's planegcs as a stand-alone, Swift-consumable SwiftPM package — decoupled from FreeCAD, Boost-free, building for macOS + iOS.

**Architecture:** Two snapshot-vendored SwiftPM packages under `deps/`: `eigen` (header-only C++ dependency) and `planegcs` (a C++ target `PlaneGCSCxx` plus a placeholder Swift facade `PlaneGCS`). FreeCAD coupling is removed via shim headers that keep the original call sites untouched; Boost.Graph is replaced with a hand-rolled union-find.

**Tech Stack:** SwiftPM (swift-tools 5.9), C++20, Swift/C++ interop, Eigen 3.4.0.

---

## Reference design

Spec: `docs/superpowers/specs/2026-05-19-planegcs-swiftpm-spinoff-design.md`.

**Upstream snapshot source:**
- FreeCAD repo: `/Volumes/CSData/Development/github/FreeCAD`
- planegcs path: `src/Mod/Sketcher/App/planegcs/`
- FreeCAD SHA: `5a5d8d0425fdb440fb5dcb47f1c48422d07d3267`

Throughout this plan, `FCPGCS` refers to:
`/Volumes/CSData/Development/github/FreeCAD/src/Mod/Sketcher/App/planegcs`

**Working directories:**
- `deps/planegcs` — already a git repo (`main`), holds this plan + spec.
- `deps/eigen` — created in Task 1.

**Note on the smoke test:** this plan refines the spec's smoke-test approach. The spec called for a Swift test that runs a full solve. Driving a solve needs `double*` parameters, which are awkward across the Swift/C++ interop boundary before the Swift facade exists. So: a C++ executable (`planegcs-smoke`) runs the real solve (Task 8), and the Swift test target verifies the package is importable from Swift (Task 8). Together they meet the spec's stated purpose — prove the package builds, links, and runs the solver.

---

## File Structure

**`deps/eigen/`** (new git repo)
- `Package.swift` — declares the `CEigen` library target.
- `UPSTREAM.md` — Eigen version + provenance.
- `README.md`
- `Sources/CEigen/include/Eigen/...` — vendored Eigen 3.4.0 header tree.
- `Sources/CEigen/include/module.modulemap` — Clang module for Eigen.
- `Sources/CEigen/anchor.cpp` — trivial source so SwiftPM accepts the target.

**`deps/planegcs/`** (existing git repo)
- `Package.swift` — `PlaneGCSCxx` (C++), `PlaneGCS` (Swift facade placeholder), `planegcs-smoke` (C++ executable), `PlaneGCSTests` (Swift test).
- `UPSTREAM.md` — FreeCAD provenance + re-sync recipe.
- `LICENSE` — LGPL-2.1-or-later.
- `README.md`
- `.gitignore`
- `Sources/PlaneGCSCxx/include/` — 6 vendored public headers + 2 shim headers + `module.modulemap`.
- `Sources/PlaneGCSCxx/*.cpp` — 5 vendored sources + `planegcs_base_shim.cpp`.
- `Sources/PlaneGCS/PlaneGCS.swift` — placeholder Swift facade.
- `Sources/planegcs-smoke/main.cpp` — C++ smoke executable.
- `Tests/PlaneGCSTests/PlaneGCSTests.swift` — Swift import test.

---

## Task 1: Eigen package

**Files:**
- Create: `deps/eigen/` (new git repo)
- Create: `deps/eigen/Package.swift`
- Create: `deps/eigen/Sources/CEigen/anchor.cpp`
- Create: `deps/eigen/Sources/CEigen/include/module.modulemap`
- Create: `deps/eigen/Sources/CEigen/include/Eigen/...` (vendored)
- Create: `deps/eigen/UPSTREAM.md`, `deps/eigen/README.md`

- [ ] **Step 1: Create the repo and directory layout**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps
mkdir -p eigen/Sources/CEigen/include
cd eigen
git init -q
```

- [ ] **Step 2: Fetch and vendor the Eigen 3.4.0 header tree**

```bash
cd /tmp
curl -L -o eigen-3.4.0.tar.gz https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.gz
tar xzf eigen-3.4.0.tar.gz
cp -R eigen-3.4.0/Eigen \
  /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/eigen/Sources/CEigen/include/Eigen
```

Only the `Eigen/` directory is vendored — not `unsupported/`, `doc/`, `test/`, `bench/`, etc. Verify the umbrella headers landed:

```bash
ls /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/eigen/Sources/CEigen/include/Eigen/Dense
```
Expected: the file exists.

- [ ] **Step 3: Write `Sources/CEigen/anchor.cpp`**

```cpp
// Eigen is header-only. This translation unit exists only so SwiftPM
// accepts CEigen as a buildable target.
namespace {
[[maybe_unused]] int planegcs_eigen_anchor = 0;
}  // namespace
```

- [ ] **Step 4: Write `Sources/CEigen/include/module.modulemap`**

```
module CEigen [system] {
    umbrella "Eigen"
    requires cplusplus
    export *
}
```

The `[system]` attribute treats Eigen headers as system headers — suppresses Eigen's warnings and relaxes modular-header strictness.

> **Revised during Task 8:** the `umbrella "Eigen"` form compiles for
> plain C++ consumers but fails when a Swift target imports a `CEigen`
> consumer via interop — the umbrella drags in non-standalone
> `Eigen/src/**` fragments and optional backends that need uninstalled
> external libraries. It was replaced with an explicit per-header
> enumeration (standalone top-level headers as `header`, everything
> else as `textual header`). See the `eigen` repo's `module.modulemap`
> and `UPSTREAM.md`.

- [ ] **Step 5: Write `Package.swift`**

```swift
// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "eigen",
    products: [
        .library(name: "CEigen", targets: ["CEigen"]),
    ],
    targets: [
        .target(name: "CEigen"),
    ],
    cxxLanguageStandard: .cxx20
)
```

- [ ] **Step 6: Write `UPSTREAM.md`**

```markdown
# Upstream provenance — Eigen

- **Library:** Eigen
- **Version:** 3.4.0
- **Source:** https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.gz
- **Vendored:** 2026-05-19
- **Scope:** the `Eigen/` header tree only (header-only; no build).

## Re-syncing

Download a newer Eigen release archive and replace
`Sources/CEigen/include/Eigen/` wholesale. Eigen is header-only, so
there is nothing to rebuild — only `swift build` to re-verify.
```

- [ ] **Step 7: Write `README.md`**

```markdown
# eigen

The [Eigen](https://eigen.tuxfamily.org) C++ linear-algebra library,
vendored as a SwiftPM package so `planegcs` can depend on it.

Header-only. See `UPSTREAM.md` for version and provenance.
Eigen is MPL2-licensed.
```

- [ ] **Step 8: Build to verify**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/eigen
swift build
```
Expected: `Build complete!`

- [ ] **Step 9: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/eigen
git add Package.swift UPSTREAM.md README.md Sources
git -c user.name="Eric L. Hernes" commit -m "Vendor Eigen 3.4.0 as a SwiftPM package"
```

---

## Task 2: planegcs package skeleton

**Files:**
- Create: `deps/planegcs/Package.swift`
- Create: `deps/planegcs/.gitignore`
- Create: `deps/planegcs/UPSTREAM.md`
- Create: `deps/planegcs/LICENSE`
- Create: `deps/planegcs/README.md`
- Create: empty target directories under `Sources/`

- [ ] **Step 1: Create directory layout**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
mkdir -p Sources/PlaneGCSCxx/include Sources/PlaneGCS Sources/planegcs-smoke Tests/PlaneGCSTests
```

- [ ] **Step 2: Write `.gitignore`**

```
.build/
.build-ios/
.swiftpm/
*.xcodeproj
.DS_Store
```

(`.claude/` is intentionally not committed and not listed — leave it untracked.)

- [ ] **Step 3: Write `Package.swift`**

```swift
// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "planegcs",
    platforms: [
        .macOS(.v13),
        .iOS(.v16),
    ],
    products: [
        .library(name: "PlaneGCSCxx", targets: ["PlaneGCSCxx"]),
    ],
    dependencies: [
        .package(path: "../eigen"),
    ],
    targets: [
        // The PlaneGCS Swift facade, the planegcs-smoke executable, and
        // the PlaneGCSTests test target are added in Task 8, together with
        // their sources — SwiftPM rejects a target declared with no source
        // files, which blocks building PlaneGCSCxx on its own.
        .target(
            name: "PlaneGCSCxx",
            dependencies: [
                .product(name: "CEigen", package: "eigen"),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
```

Only `PlaneGCSCxx` is declared now. SwiftPM validates the whole package
graph before compiling anything, and a declared target with no source
files is a hard error — so the `PlaneGCS`, `planegcs-smoke`, and
`PlaneGCSTests` targets are added in Task 8 when their sources exist.

- [ ] **Step 4: Write `UPSTREAM.md`**

```markdown
# Upstream provenance — planegcs

planegcs is FreeCAD's 2D geometric-constraint solver, snapshot-vendored
here as a stand-alone SwiftPM package.

- **Source repo:** https://github.com/FreeCAD/FreeCAD
- **Source path:** `src/Mod/Sketcher/App/planegcs/`
- **FreeCAD SHA:** `5a5d8d0425fdb440fb5dcb47f1c48422d07d3267`
- **Vendored:** 2026-05-19

## Local divergences from upstream

Every change from upstream is marked with a `// PLANEGCS-LOCAL:`
comment. They fall into three groups:

1. **FreeCAD decoupling** — `<Base/Console.h>` and `SketcherGlobal.h`
   are replaced by local shim headers (`planegcs_base_shim.h`,
   `planegcs_export.h`); `<FCConfig.h>` is dropped.
2. **Boost removal** — `boost::adjacency_list` +
   `boost::connected_components` in `GCS.cpp` are replaced with a
   hand-rolled union-find; two dead Boost includes are dropped.
3. None other.

## Re-syncing with FreeCAD

```
git -C <freecad-clone> diff <oldSHA> <newSHA> -- src/Mod/Sketcher/App/planegcs/
```

Apply the diff by hand, re-checking each `// PLANEGCS-LOCAL:` site.
```

- [ ] **Step 5: Write `LICENSE`**

planegcs is LGPL-2.1-or-later (the per-file headers in the vendored
sources carry `SPDX-License-Identifier: LGPL-2.1-or-later` and are
authoritative). Copy the license text verbatim from the FreeCAD tree —
the exact text FreeCAD ships, with no network dependency:

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
cp /Volumes/CSData/Development/github/FreeCAD/LICENSE ./LICENSE
```

- [ ] **Step 6: Write `README.md`**

```markdown
# planegcs

FreeCAD's 2D geometric-constraint solver, spun off as a stand-alone
SwiftPM package for Swift project consumption (macOS + iOS).

- `PlaneGCSCxx` — the C++ solver. Consume via Swift/C++ interop.
- `PlaneGCS` — placeholder for a future idiomatic Swift facade.

Decoupled from FreeCAD and Boost-free. See `UPSTREAM.md` for provenance
and `docs/superpowers/specs/` for the design. LGPL-2.1-or-later.
```

- [ ] **Step 7: Verify the manifest parses**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift package dump-package > /dev/null && echo MANIFEST_OK
```
Expected: `MANIFEST_OK`. Use `dump-package` (which only evaluates the
manifest) — not `swift package describe`, which also validates the
target/product graph and errors on the not-yet-populated targets
(`target 'PlaneGCS' referenced in product 'PlaneGCS' is empty`).

- [ ] **Step 8: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Package.swift .gitignore UPSTREAM.md LICENSE README.md
git -c user.name="Eric L. Hernes" commit -m "Add planegcs SwiftPM package skeleton"
```

---

## Task 3: Vendor planegcs sources verbatim

Copy the 11 upstream files unchanged, as a clean snapshot commit. The
package will not build yet — that is expected and verified.

**Files:**
- Create: `Sources/PlaneGCSCxx/include/{GCS,Constraints,Geo,SubSystem,qp_eq,Util}.h`
- Create: `Sources/PlaneGCSCxx/{GCS,Constraints,Geo,SubSystem,qp_eq}.cpp`

- [ ] **Step 1: Copy headers into `include/`**

```bash
FCPGCS=/Volumes/CSData/Development/github/FreeCAD/src/Mod/Sketcher/App/planegcs
DEST=/Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs/Sources/PlaneGCSCxx
cp "$FCPGCS"/GCS.h "$FCPGCS"/Constraints.h "$FCPGCS"/Geo.h \
   "$FCPGCS"/SubSystem.h "$FCPGCS"/qp_eq.h "$FCPGCS"/Util.h \
   "$DEST/include/"
```

- [ ] **Step 2: Copy sources into the target root**

```bash
FCPGCS=/Volumes/CSData/Development/github/FreeCAD/src/Mod/Sketcher/App/planegcs
DEST=/Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs/Sources/PlaneGCSCxx
cp "$FCPGCS"/GCS.cpp "$FCPGCS"/Constraints.cpp "$FCPGCS"/Geo.cpp \
   "$FCPGCS"/SubSystem.cpp "$FCPGCS"/qp_eq.cpp \
   "$DEST/"
```

- [ ] **Step 3: Verify the build fails for the expected reason**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift build --target PlaneGCSCxx 2>&1 | head -20
```
Expected: FAIL with a missing-header `fatal error` — one of `boost/...`,
`Base/Console.h`, `FCConfig.h`, or `'../../SketcherGlobal.h'` not found
(clang stops at the first such include per translation unit). This
confirms the sources were copied and the only thing missing is the
FreeCAD/Boost coupling that Tasks 4–6 remove.

- [ ] **Step 4: Commit the clean snapshot**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCSCxx
git -c user.name="Eric L. Hernes" commit -m "Vendor planegcs sources from FreeCAD 5a5d8d0425"
```

---

## Task 4: Add shim headers

Create the three shim files that re-create the small FreeCAD surface
planegcs uses, so the original call sites compile unchanged.

**Files:**
- Create: `Sources/PlaneGCSCxx/include/planegcs_export.h`
- Create: `Sources/PlaneGCSCxx/include/planegcs_base_shim.h`
- Create: `Sources/PlaneGCSCxx/planegcs_base_shim.cpp`

- [ ] **Step 1: Write `include/planegcs_export.h`**

```cpp
#pragma once
// PLANEGCS-LOCAL: replaces FreeCAD's "../../SketcherGlobal.h".
// planegcs is built as a static library, so the dllexport/import
// SketcherExport macro expands to nothing.
#define SketcherExport
```

- [ ] **Step 2: Write `include/planegcs_base_shim.h`**

```cpp
#pragma once
// PLANEGCS-LOCAL: replaces FreeCAD's <Base/Console.h>.
// Re-creates the tiny Base:: surface planegcs uses (Console diagnostic
// logging and TimeElapsed) so the original call sites compile unchanged.
#include <chrono>

namespace Base {

// Solver diagnostic logging. Output routes to a process-global callback;
// the default is a no-op, since planegcs's logging is verbose debug text.
class ConsoleSink {
public:
    void log(const char* fmt, ...);
    void warning(const char* fmt, ...);
};

ConsoleSink& Console();

// Install a callback to receive solver log/warning text, already
// formatted. Pass nullptr to silence (the default). Not thread-safe;
// set once at startup.
using PlaneGcsLogCallback = void (*)(const char* text);
void setPlaneGcsLogCallback(PlaneGcsLogCallback callback);

// Replaces FreeCAD's Base::TimeElapsed (used only under PROFILE_DIAGNOSE).
class TimeElapsed {
public:
    TimeElapsed() : when(std::chrono::steady_clock::now()) {}

    static double diffTimeF(const TimeElapsed& start, const TimeElapsed& end) {
        return std::chrono::duration<double>(end.when - start.when).count();
    }

private:
    std::chrono::steady_clock::time_point when;
};

}  // namespace Base
```

- [ ] **Step 3: Write `planegcs_base_shim.cpp`**

```cpp
// PLANEGCS-LOCAL: implementation of the Base:: logging shim.
#include "planegcs_base_shim.h"

#include <cstdarg>
#include <cstdio>
#include <vector>

namespace Base {

namespace {

PlaneGcsLogCallback g_callback = nullptr;

void emit(const char* fmt, va_list args) {
    if (g_callback == nullptr) {
        return;
    }
    va_list copy;
    va_copy(copy, args);
    const int n = std::vsnprintf(nullptr, 0, fmt, copy);
    va_end(copy);
    if (n < 0) {
        return;
    }
    std::vector<char> buffer(static_cast<std::size_t>(n) + 1);
    std::vsnprintf(buffer.data(), buffer.size(), fmt, args);
    g_callback(buffer.data());
}

}  // namespace

void ConsoleSink::log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    emit(fmt, args);
    va_end(args);
}

void ConsoleSink::warning(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    emit(fmt, args);
    va_end(args);
}

ConsoleSink& Console() {
    static ConsoleSink instance;
    return instance;
}

void setPlaneGcsLogCallback(PlaneGcsLogCallback callback) {
    g_callback = callback;
}

}  // namespace Base
```

- [ ] **Step 4: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCSCxx/include/planegcs_export.h \
        Sources/PlaneGCSCxx/include/planegcs_base_shim.h \
        Sources/PlaneGCSCxx/planegcs_base_shim.cpp
git -c user.name="Eric L. Hernes" commit -m "Add FreeCAD decoupling shim headers"
```

---

## Task 5: Rewrite FreeCAD includes

Repoint the FreeCAD includes at the shims. Call sites are untouched.

**Files:**
- Modify: `Sources/PlaneGCSCxx/GCS.cpp`
- Modify: `Sources/PlaneGCSCxx/include/GCS.h`
- Modify: `Sources/PlaneGCSCxx/include/Constraints.h`
- Modify: `Sources/PlaneGCSCxx/include/Geo.h`

- [ ] **Step 1: `GCS.cpp` — replace the FreeCAD/Boost include block**

In `GCS.cpp`, the include block currently reads:

```cpp
#include <Base/Console.h>
#include <FCConfig.h>

#include <boost/graph/connected_components.hpp>
#include <boost_graph_adjacency_list.hpp>
```

Replace it with:

```cpp
// PLANEGCS-LOCAL: <Base/Console.h> -> shim; <FCConfig.h> dropped (no FC_*
// macros used); Boost.Graph includes dropped (replaced by union-find).
#include "planegcs_base_shim.h"
```

- [ ] **Step 2: `GCS.h` — repoint the export header**

In `GCS.h`, replace:

```cpp
#include "../../SketcherGlobal.h"
```

with:

```cpp
#include "planegcs_export.h"  // PLANEGCS-LOCAL: was "../../SketcherGlobal.h"
```

- [ ] **Step 3: `Constraints.h` — repoint the export header**

In `Constraints.h`, replace:

```cpp
#include "../../SketcherGlobal.h"
```

with:

```cpp
#include "planegcs_export.h"  // PLANEGCS-LOCAL: was "../../SketcherGlobal.h"
```

- [ ] **Step 4: `Geo.h` — repoint the export header and drop Boost.Math**

In `Geo.h`, there are two adjacent lines:

```cpp
#include <boost/math/constants/constants.hpp>
#include "../../SketcherGlobal.h"
```

Replace both with:

```cpp
// PLANEGCS-LOCAL: boost/math/constants dropped (unused).
#include "planegcs_export.h"  // PLANEGCS-LOCAL: was "../../SketcherGlobal.h"
```

- [ ] **Step 5: `Constraints.cpp` — drop the dead Boost.Graph include**

In `Constraints.cpp`, delete this line entirely:

```cpp
#include <boost/graph/graph_concepts.hpp>
```

Replace it with:

```cpp
// PLANEGCS-LOCAL: boost/graph/graph_concepts.hpp dropped (unused).
```

`Constraints.cpp` calls `assert()` unconditionally (its only
`#include <cassert>` sits inside the disabled `#if DEBUG_DERIVS` guard)
and was receiving `<cassert>` transitively through the dropped Boost
header. So also add an explicit unconditional include near the top of
`Constraints.cpp`'s include block:

```cpp
#include <cassert>  // PLANEGCS-LOCAL: was transitively included via boost/graph/graph_concepts.hpp
```

- [ ] **Step 6: Verify the build now fails only on the Boost.Graph code**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift build --target PlaneGCSCxx 2>&1 | grep -E 'error:' | head -10
```
Expected: errors now reference `boost::adjacency_list`, `boost::vecS`,
`boost::add_vertex`, `boost::connected_components`, or `Graph` in
`GCS.cpp` — i.e., the only thing left is the Boost.Graph removal in
Task 6. No more `file not found` errors. If `Base/Console` /
`SketcherGlobal` / `FCConfig` errors remain, Task 5 is incomplete.

- [ ] **Step 7: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCSCxx/GCS.cpp Sources/PlaneGCSCxx/Constraints.cpp \
        Sources/PlaneGCSCxx/include/GCS.h \
        Sources/PlaneGCSCxx/include/Constraints.h \
        Sources/PlaneGCSCxx/include/Geo.h
git -c user.name="Eric L. Hernes" commit -m "Repoint FreeCAD includes at decoupling shims"
```

---

## Task 6: Remove Boost.Graph (union-find)

Replace the single `boost::adjacency_list` + `boost::connected_components`
site in `GCS.cpp` with a hand-rolled union-find that produces identical
component numbering (components numbered by first vertex appearance —
which is also how Boost numbers them).

**Files:**
- Modify: `Sources/PlaneGCSCxx/GCS.cpp`

- [ ] **Step 1: Replace the `Graph` type alias with the union-find class**

In `GCS.cpp`, find this line (originally near line 460):

```cpp
using Graph = boost::adjacency_list<boost::vecS, boost::vecS, boost::undirectedS>;
```

Replace it with:

```cpp
// PLANEGCS-LOCAL: replaces boost::adjacency_list +
// boost::connected_components. Computes connected-component labels for
// an undirected graph, numbering components in order of first vertex
// appearance — matching Boost's connected_components numbering.
namespace {
class ComponentGraph
{
public:
    explicit ComponentGraph(int vertexCount)
        : parent(static_cast<std::size_t>(vertexCount))
    {
        for (int i = 0; i < vertexCount; ++i) {
            parent[static_cast<std::size_t>(i)] = i;
        }
    }

    int numVertices() const
    {
        return static_cast<int>(parent.size());
    }

    void addEdge(int a, int b)
    {
        parent[static_cast<std::size_t>(find(a))] = find(b);
    }

    // Fills `labels` (resized to numVertices()) with component ids
    // 0..k-1 and returns k, the number of components.
    int connectedComponents(std::vector<int>& labels)
    {
        labels.assign(parent.size(), -1);
        int next = 0;
        for (int i = 0; i < numVertices(); ++i) {
            const int root = find(i);
            if (labels[static_cast<std::size_t>(root)] < 0) {
                labels[static_cast<std::size_t>(root)] = next++;
            }
            labels[static_cast<std::size_t>(i)] =
                labels[static_cast<std::size_t>(root)];
        }
        return next;
    }

private:
    int find(int x)
    {
        while (parent[static_cast<std::size_t>(x)] != x) {
            parent[static_cast<std::size_t>(x)] =
                parent[static_cast<std::size_t>(parent[static_cast<std::size_t>(x)])];
            x = parent[static_cast<std::size_t>(x)];
        }
        return x;
    }

    std::vector<int> parent;
};
}  // namespace
```

- [ ] **Step 2: Replace the graph-construction + connected-components block**

In `GCS.cpp`, find this block (originally near line 1781):

```cpp
    // partitioning into decoupled components
    Graph g;
    for (int i = 0; i < int(plist.size() + clistR.size()); i++) {
        boost::add_vertex(g);
    }

    int cvtid = int(plist.size());
    for (const auto constr : clistR) {
        VEC_pD& cparams = c2p[constr];
        for (const auto param : cparams) {
            MAP_pD_I::const_iterator it = pIndex.find(param);
            if (it != pIndex.end()) {
                boost::add_edge(cvtid, it->second, g);
            }
        }
        ++cvtid;
    }

    VEC_I components(boost::num_vertices(g));
    int componentsSize = 0;
    if (!components.empty()) {
        componentsSize = boost::connected_components(g, &components[0]);
    }
```

Replace it with:

```cpp
    // partitioning into decoupled components
    // PLANEGCS-LOCAL: was boost::adjacency_list + boost::connected_components.
    ComponentGraph g(int(plist.size() + clistR.size()));

    int cvtid = int(plist.size());
    for (const auto constr : clistR) {
        VEC_pD& cparams = c2p[constr];
        for (const auto param : cparams) {
            MAP_pD_I::const_iterator it = pIndex.find(param);
            if (it != pIndex.end()) {
                g.addEdge(cvtid, it->second);
            }
        }
        ++cvtid;
    }

    VEC_I components(g.numVertices());
    int componentsSize = 0;
    if (!components.empty()) {
        componentsSize = g.connectedComponents(components);
    }
```

`VEC_I` is `std::vector<int>` (from `Util.h`), so it matches
`connectedComponents`'s parameter type directly.

- [ ] **Step 3: Confirm no Boost references remain**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
grep -rn 'boost' Sources/PlaneGCSCxx/
```
Expected: no output. planegcs is now Boost-free.

- [ ] **Step 4: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCSCxx/GCS.cpp
git -c user.name="Eric L. Hernes" commit -m "Replace Boost.Graph with a union-find"
```

---

## Task 7: Build the C++ target

Get `PlaneGCSCxx` compiling and linking. This is the integration task —
the previous tasks built up the change; this one is the green build.

**Files:**
- Create: `Sources/PlaneGCSCxx/include/module.modulemap`
- Modify (only if the build requires it): `Package.swift`

- [ ] **Step 1: Write `include/module.modulemap`**

```
module PlaneGCSCxx {
    umbrella "."
    requires cplusplus
    export *
}
```

`umbrella "."` covers all eight headers in `include/` (the six vendored
headers plus the two shims), making them one Clang module that Swift
targets can import.

- [ ] **Step 2: Build the C++ target**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift build --target PlaneGCSCxx 2>&1 | tail -25
```
Expected: `Build complete!`

- [ ] **Step 3: Resolve integration issues if the build fails**

Work through any errors. The likely ones and their fixes:

- **Eigen modular-header errors** (errors inside `Eigen/...` headers
  about non-modular or non-self-contained includes): the `[system]`
  attribute on the `CEigen` modulemap is the primary defense and
  usually suffices. If errors persist, the lever is `CEigen`'s
  modulemap and how its headers are consumed — try, in order:
  (a) confirm the modulemap is actually picked up (it must sit at
  `Sources/CEigen/include/module.modulemap`);
  (b) stop Clang from implicitly modularizing the textually-included
  Eigen headers by adding `cxxSettings: [.unsafeFlags(["-fno-implicit-modules"])]`
  to the `PlaneGCSCxx` target — SwiftPM still builds the `PlaneGCSCxx`
  module explicitly, so it stays importable from Swift;
  (c) as a last resort, drop `CEigen`'s modulemap entirely so Eigen is
  consumed purely as a header search path (nothing imports `CEigen` —
  only `PlaneGCSCxx`'s C++ `#include`s it).
  Treat this as expected integration iteration; `swift build` is the
  verification at each step.
- **A genuinely missing FreeCAD symbol** (some `Base::` or `FC_` name
  the surveys missed): extend `planegcs_base_shim.h` with a minimal
  stand-in and mark it `// PLANEGCS-LOCAL:`. Do not pull in FreeCAD.
- **C++20 availability** (`std::numbers`, `<future>`): confirmed
  available on the macOS 13 / iOS 16 SDKs; if a `-std` error appears,
  verify `cxxLanguageStandard: .cxx20` is set in `Package.swift`.

Re-run Step 2 until it reports `Build complete!`.

- [ ] **Step 4: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCSCxx/include/module.modulemap Package.swift
git -c user.name="Eric L. Hernes" commit -m "Build PlaneGCSCxx clean: modulemap + Eigen integration"
```

---

## Task 8: Swift facade placeholder, smoke executable, and tests

**Files:**
- Modify: `Package.swift` — re-add the `PlaneGCS` target + product, the
  `planegcs-smoke` executable target, and the `PlaneGCSTests` test
  target (the Task 2 skeleton declares only `PlaneGCSCxx`; these three
  are declared here, alongside the sources created below, so the
  package never has an empty declared target).
- Create: `Sources/PlaneGCS/PlaneGCS.swift`
- Create: `Sources/planegcs-smoke/main.cpp`
- Create: `Tests/PlaneGCSTests/PlaneGCSTests.swift`

- [ ] **Step 1: Write the placeholder Swift facade `Sources/PlaneGCS/PlaneGCS.swift`**

```swift
// PlaneGCS — placeholder for the idiomatic Swift facade over planegcs.
//
// The C++ solver lives in the `PlaneGCSCxx` module and is usable today
// via Swift/C++ interop. A Swift-friendly API over `GCS::System` will be
// designed and built here in a later effort (its own spec).
//
// This file exists so the `PlaneGCS` target compiles and the module is
// importable; it intentionally has no public surface yet.

import PlaneGCSCxx

enum PlaneGCS {
    /// The FreeCAD commit this planegcs snapshot was vendored from.
    static let upstreamFreeCADCommit = "5a5d8d0425fdb440fb5dcb47f1c48422d07d3267"
}
```

- [ ] **Step 2: Write the C++ smoke executable `Sources/planegcs-smoke/main.cpp`**

```cpp
// planegcs smoke test: proves the package builds, links, and the solver
// runs. Solves a point-to-point distance constraint and checks the
// result. Exits 0 on success, 1 on failure.
#include "GCS.h"

#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    GCS::System sys;

    double px1 = 0.0;
    double py1 = 0.0;  // p1 is fixed at the origin (not an unknown)
    double px2 = 4.0;
    double py2 = 0.0;  // p2 starts off-target
    double distance = 5.0;

    GCS::Point p1;
    p1.x = &px1;
    p1.y = &py1;

    GCS::Point p2;
    p2.x = &px2;
    p2.y = &py2;

    sys.addConstraintP2PDistance(p1, p2, &distance);

    GCS::VEC_pD unknowns = {&px2, &py2};
    sys.declareUnknowns(unknowns);
    sys.initSolution();

    const int status = sys.solve();
    sys.applySolution();

    const double solved = std::sqrt((px2 * px2) + (py2 * py2));
    std::printf("planegcs-smoke: status=%d solved-distance=%.6f\n",
                status, solved);

    const bool ok =
        (status == GCS::Success) && (std::fabs(solved - distance) < 1e-6);
    if (!ok) {
        std::fprintf(stderr, "planegcs-smoke: FAILED\n");
        return 1;
    }
    std::printf("planegcs-smoke: PASSED\n");
    return 0;
}
```

- [ ] **Step 3: Run the smoke executable**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift run planegcs-smoke
```
Expected: ends with `planegcs-smoke: PASSED` and exit code 0. This
proves the solver runs — and exercises the union-find, since
`initSolution()` runs the component-partitioning code.

- [ ] **Step 4: Write the Swift import test `Tests/PlaneGCSTests/PlaneGCSTests.swift`**

```swift
import XCTest
import PlaneGCSCxx

// Verifies that planegcs is importable from Swift via C++ interop and
// links. A full solve is covered by the `planegcs-smoke` executable;
// driving the solver from Swift waits on the `PlaneGCS` facade.
final class PlaneGCSTests: XCTestCase {
    func testCxxModuleImportsAndSystemConstructs() {
        // Default-constructing GCS::System exercises the C++ module
        // import and proves the target links.
        let system = GCS.System()
        _ = system
    }
}
```

> **Swift/C++ interop note:** the exact Swift spelling of C++ symbols is
> the one area that may need a small adjustment. If `swift test` reports
> that `GCS.System` is not found, check the imported name with
> `swift build` diagnostics and use the reported spelling (e.g. it may
> surface as `GCS.System` or require `GCSSystem`-style flattening). The
> test's intent — construct a `GCS::System` from Swift — does not change.

- [ ] **Step 5: Run the test suite**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
swift test 2>&1 | tail -15
```
Expected: `Test Suite 'All tests' passed` with 1 test executed. If the
build fails on the interop symbol name, apply the note from Step 4 and
re-run.

- [ ] **Step 6: Verify the iOS build**

Run:
```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
xcodebuild build -scheme PlaneGCSCxx \
  -destination 'generic/platform=iOS' \
  -derivedDataPath .build-ios 2>&1 | tail -15
```
Expected: `** BUILD SUCCEEDED **`. This confirms `PlaneGCSCxx` compiles
for iOS, not just macOS. (`.build-ios/` is git-ignored.)

- [ ] **Step 7: Commit**

```bash
cd /Volumes/CSData/Development/QInc/Projects/machina-meta/machina-scribo/deps/planegcs
git add Sources/PlaneGCS Sources/planegcs-smoke Tests/PlaneGCSTests
git -c user.name="Eric L. Hernes" commit -m "Add Swift facade placeholder, smoke executable, and import test"
```

---

## Done

At this point:
- `deps/eigen` — Eigen 3.4.0 as a SwiftPM package.
- `deps/planegcs` — planegcs decoupled from FreeCAD, Boost-free, building
  for macOS + iOS, with a passing smoke solve and Swift import test.

Out of scope (future, separate specs): the idiomatic Swift facade over
`GCS::System`, and machina-scribo's consumption wiring.
