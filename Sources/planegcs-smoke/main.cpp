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
