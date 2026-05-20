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
