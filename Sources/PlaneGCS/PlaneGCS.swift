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
