// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "planegcs",
    platforms: [
        .macOS(.v13),
        .iOS(.v16),
    ],
    products: [
        .library(name: "PlaneGCS", targets: ["PlaneGCS"]),
        .library(name: "PlaneGCSCxx", targets: ["PlaneGCSCxx"]),
    ],
    dependencies: [
        .package(path: "../eigen"),
    ],
    targets: [
        .target(
            name: "PlaneGCSCxx",
            dependencies: [
                .product(name: "CEigen", package: "eigen"),
            ]
        ),
        .target(
            name: "PlaneGCS",
            dependencies: ["PlaneGCSCxx"],
            swiftSettings: [.interoperabilityMode(.Cxx)]
        ),
        .executableTarget(
            name: "planegcs-smoke",
            dependencies: ["PlaneGCSCxx"]
        ),
        .testTarget(
            name: "PlaneGCSTests",
            dependencies: ["PlaneGCSCxx"],
            swiftSettings: [.interoperabilityMode(.Cxx)]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
