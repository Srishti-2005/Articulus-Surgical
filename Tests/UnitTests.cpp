#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "../Problem1_CircleRasterization/CircleRasterizer.h"
#include "../Problem2_BestFitCircle/CircleFitter.h"
#include "../ExtraCredit_BestFitEllipse/EllipseFitter.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace Articulus;

namespace
{
    int gPassed = 0;
    int gFailed = 0;

    void check(bool condition, const std::string& name)
    {
        if (condition) {
            ++gPassed;
            std::cout << "[PASS] " << name << "\n";
        } else {
            ++gFailed;
            std::cout << "[FAIL] " << name << "\n";
        }
    }

    double normalizeAxisAngleDiff(double a, double b)
    {
        // Ellipses are symmetric under 180-degree rotation.
        double diff = std::fmod(std::fabs(a - b), kPi);
        if (diff > kPi * 0.5) {
            diff = kPi - diff;
        }
        return diff;
    }

    void testGridAndMapper()
    {
        GridModel grid;
        check(grid.rows() == 20 && grid.cols() == 20 && grid.totalPoints() == 400,
              "GridModel initializes 20x20 = 400 points");
        check(grid.selectedCount() == 0, "GridModel starts with 0 selected points");

        check(grid.toggleSelected(5, 7) && grid.isSelected(5, 7),
              "GridModel toggle selects point (5,7)");
        check(!grid.toggleSelected(5, 7) && !grid.isSelected(5, 7),
              "GridModel second toggle deselects point (5,7)");
        grid.setSelected(0, 0, true);
        grid.setSelected(19, 19, true);
        check(grid.selectedCount() == 2, "GridModel tracks multiple selections");
        grid.clearSelection();
        check(grid.selectedCount() == 0, "GridModel clearSelection resets all points");

        CoordinateMapper mapper(20, 20);
        mapper.setCanvasSize(600, 600);
        const Point2D p0 = mapper.gridIndexToCanvas(0, 0);
        const Point2D p19 = mapper.gridIndexToCanvas(19, 19);
        check(p0.x > 0.0 && p0.y > 0.0 && p19.x < 600.0 && p19.y < 600.0,
              "CoordinateMapper keeps 20x20 grid within canvas margins");

        // Un-snapped fractional round-trip test.
        const Point2D fractionalGrid{ 9.37, 11.64 };
        const Point2D roundTrip = mapper.canvasToGrid(mapper.gridToCanvas(fractionalGrid));
        check(distance(fractionalGrid, roundTrip) < 1e-9,
              "CoordinateMapper preserves un-snapped floating-point coordinates");

        int row = -1;
        int col = -1;
        const Point2D nearPt{ p0.x + 2.0, p0.y - 2.0 };
        check(mapper.findNearestGridPoint(nearPt, row, col) && row == 0 && col == 0,
              "CoordinateMapper hit-tests nearby grid point");
        check(!mapper.findNearestGridPoint({ 1.0, 1.0 }, row, col),
              "CoordinateMapper rejects distant margin click");
    }

    void testProblem1Rasterizer()
    {
        GridModel grid;

        // Typical un-snapped circle inside the grid.
        const Circle2D circle{ { 9.37, 10.62 }, 5.42 };
        const RasterizationResult res = CircleRasterizer::rasterize(circle, grid);
        check(res.hasCircle && res.hasBounds && res.selectedCount > 16,
              "CircleRasterizer selects circumference points for medium circle");

        bool boundsValid = true;
        for (const Point2D& pt : grid.getSelectedGridPoints()) {
            const double d = distance(circle.center, pt);
            if (d + 1e-9 < res.innerRadius || d - 1e-9 > res.outerRadius) {
                boundsValid = false;
            }
        }
        check(boundsValid && res.innerRadius <= circle.radius + 1e-9 && res.outerRadius >= circle.radius - 1e-9,
              "CircleRasterizer inner/outer bounds enclose selected points and user circle");

        // Small circle inside cell fallback.
        const Circle2D tiny{ { 5.45, 5.45 }, 0.20 };
        const RasterizationResult tinyRes = CircleRasterizer::rasterize(tiny, grid);
        check(tinyRes.hasCircle && tinyRes.selectedCount >= 1,
              "CircleRasterizer handles tiny circle inside grid cell");

        // Boundary clipping circle.
        const Circle2D edge{ { 0.3, 0.3 }, 3.2 };
        const RasterizationResult edgeRes = CircleRasterizer::rasterize(edge, grid);
        check(edgeRes.hasCircle && edgeRes.selectedCount > 0,
              "CircleRasterizer handles circle clipped by grid boundaries");

        // Zero-radius and off-grid empty selection cases.
        const RasterizationResult zeroRes = CircleRasterizer::rasterize({ { 5.0, 5.0 }, 0.0 }, grid);
        check(!zeroRes.hasCircle && zeroRes.selectedCount == 0 && !zeroRes.hasBounds,
              "CircleRasterizer handles zero-radius safely");

        const RasterizationResult offRes = CircleRasterizer::rasterize({ { -10.0, -10.0 }, 1.5 }, grid);
        check(offRes.selectedCount == 0 && !offRes.hasBounds,
              "CircleRasterizer handles empty off-grid selection safely");
    }

    void testProblem2CircleFitter()
    {
        check(!CircleFitter::fit({}).success, "CircleFitter rejects 0 points");
        check(!CircleFitter::fit({ { 1, 1 } }).success, "CircleFitter rejects 1 point");
        check(!CircleFitter::fit({ { 1, 1 }, { 5, 5 } }).success, "CircleFitter rejects 2 points");
        check(!CircleFitter::fit({ { 2, 2 }, { 2, 2 }, { 2, 2 }, { 4, 4 } }).success,
              "CircleFitter rejects repeated points with <3 distinct locations");
        check(!CircleFitter::fit({ { 1, 3 }, { 5, 3 }, { 12, 3 } }).success,
              "CircleFitter rejects horizontal collinear points");
        check(!CircleFitter::fit({ { 2, 2 }, { 5, 5 }, { 11, 11 } }).success,
              "CircleFitter rejects diagonal collinear points");

        // Exact integer circle points on (9, 9) with R = 5 (3-4-5 Pythagorean triples).
        const std::vector<Point2D> exactPts = {
            { 14, 9 }, { 13, 12 }, { 12, 13 }, { 9, 14 },
            { 6, 13 }, { 5, 12 }, { 4, 9 }, { 5, 6 },
            { 6, 5 }, { 9, 4 }, { 12, 5 }, { 13, 6 }
        };
        const CircleFitResult exactFit = CircleFitter::fit(exactPts);
        check(exactFit.success &&
              std::fabs(exactFit.circle.center.x - 9.0) < 1e-6 &&
              std::fabs(exactFit.circle.center.y - 9.0) < 1e-6 &&
              std::fabs(exactFit.circle.radius - 5.0) < 1e-6,
              "CircleFitter recovers exact circle parameters on 12-point circle");

        // Noisy arc points.
        const std::vector<Point2D> noisyPts = {
            { 4, 9 }, { 5, 6 }, { 7, 4 }, { 10, 4 }, { 13, 6 }, { 14, 9 }, { 13, 12 }
        };
        const CircleFitResult noisyFit = CircleFitter::fit(noisyPts);
        check(noisyFit.success && noisyFit.rmsError < 0.6,
              "CircleFitter fits noisy grid arc with low RMS error");
    }

    std::vector<Point2D> sampleEllipse(double cx, double cy, double a, double b, double angleRad, int count)
    {
        std::vector<Point2D> pts;
        const double cosP = std::cos(angleRad);
        const double sinP = std::sin(angleRad);
        for (int i = 0; i < count; ++i) {
            const double t = (2.0 * kPi * i) / static_cast<double>(count);
            const double lx = a * std::cos(t);
            const double ly = b * std::sin(t);
            pts.push_back({
                cx + lx * cosP - ly * sinP,
                cy + lx * sinP + ly * cosP
            });
        }
        return pts;
    }

    void testExtraCreditEllipseFitter()
    {
        check(!EllipseFitter::fit({ { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } }).success,
              "EllipseFitter rejects <5 points");
        check(!EllipseFitter::fit({ { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 } }).success,
              "EllipseFitter rejects collinear points");
        check(!EllipseFitter::fit({ { 0, 0 }, { 0, 2 }, { 0, 4 }, { 3, 0 }, { 3, 2 }, { 3, 4 } }).success,
              "EllipseFitter rejects parallel lines");

        // Horizontal ellipse.
        const auto horizPts = sampleEllipse(9.5, 9.5, 7.0, 3.0, 0.0, 12);
        const EllipseFitResult horizFit = EllipseFitter::fit(horizPts);
        check(horizFit.success &&
              std::fabs(horizFit.ellipse.center.x - 9.5) < 1e-4 &&
              std::fabs(horizFit.ellipse.center.y - 9.5) < 1e-4 &&
              std::fabs(horizFit.ellipse.semiMajor - 7.0) < 1e-4 &&
              std::fabs(horizFit.ellipse.semiMinor - 3.0) < 1e-4 &&
              normalizeAxisAngleDiff(horizFit.ellipse.angleRad, 0.0) < 1e-4,
              "EllipseFitter recovers horizontal ellipse");

        // Vertical ellipse.
        const auto vertPts = sampleEllipse(10.0, 8.0, 6.5, 2.5, kPi * 0.5, 12);
        const EllipseFitResult vertFit = EllipseFitter::fit(vertPts);
        check(vertFit.success &&
              std::fabs(vertFit.ellipse.center.x - 10.0) < 1e-4 &&
              std::fabs(vertFit.ellipse.center.y - 8.0) < 1e-4 &&
              std::fabs(vertFit.ellipse.semiMajor - 6.5) < 1e-4 &&
              std::fabs(vertFit.ellipse.semiMinor - 2.5) < 1e-4 &&
              normalizeAxisAngleDiff(vertFit.ellipse.angleRad, kPi * 0.5) < 1e-4,
              "EllipseFitter recovers vertical ellipse");

        // Rotated 35-degree ellipse.
        const double targetAngle = 35.0 * kPi / 180.0;
        const auto rotPts = sampleEllipse(9.2, 10.4, 6.0, 2.8, targetAngle, 14);
        const EllipseFitResult rotFit = EllipseFitter::fit(rotPts);
        check(rotFit.success &&
              std::fabs(rotFit.ellipse.center.x - 9.2) < 1e-4 &&
              std::fabs(rotFit.ellipse.center.y - 10.4) < 1e-4 &&
              std::fabs(rotFit.ellipse.semiMajor - 6.0) < 1e-4 &&
              std::fabs(rotFit.ellipse.semiMinor - 2.8) < 1e-4 &&
              normalizeAxisAngleDiff(rotFit.ellipse.angleRad, targetAngle) < 1e-4,
              "EllipseFitter recovers rotated 35-degree ellipse");

        // Nearly circular / circular points.
        const auto circPts = sampleEllipse(9.0, 9.0, 5.0, 5.0, 0.0, 10);
        const EllipseFitResult circFit = EllipseFitter::fit(circPts);
        check(circFit.success &&
              std::fabs(circFit.ellipse.semiMajor - 5.0) < 1e-4 &&
              std::fabs(circFit.ellipse.semiMinor - 5.0) < 1e-4,
              "EllipseFitter recovers circular points cleanly");

        // Grid-snapped noisy rotated ellipse.
        std::vector<Point2D> gridEllipse;
        for (const Point2D& p : rotPts) {
            gridEllipse.push_back({ std::round(p.x), std::round(p.y) });
        }
        const EllipseFitResult noisyEll = EllipseFitter::fit(gridEllipse);
        check(noisyEll.success && noisyEll.rmsError < 0.6,
              "EllipseFitter fits quantized grid ellipse points with low RMS error");
    }
}

int main()
{
    testGridAndMapper();
    testProblem1Rasterizer();
    testProblem2CircleFitter();
    testExtraCreditEllipseFitter();

    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return (gFailed == 0) ? 0 : 1;
}
