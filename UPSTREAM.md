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
