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
