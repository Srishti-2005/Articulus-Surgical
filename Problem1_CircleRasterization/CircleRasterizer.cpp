#include "CircleRasterizer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace Articulus
{
    namespace
    {
        constexpr double kMinValidRadius = 1e-6;
        constexpr double kOctantOverlapMargin = 0.5;
        constexpr double kTieTolerance = 1e-9;
        constexpr double kFallbackMaxRadialError = 0.75;
    }

    RasterizationResult CircleRasterizer::rasterize(const Circle2D& circle, GridModel& grid)
    {
        grid.clearSelection();

        RasterizationResult result;
        if (!isFinitePoint(circle.center) || !std::isfinite(circle.radius) || circle.radius <= kMinValidRadius) {
            return result;
        }

        result.hasCircle = true;

        const int rows = grid.rows();
        const int cols = grid.cols();
        const double cx = circle.center.x;
        const double cy = circle.center.y;
        const double r = circle.radius;
        const double rSq = r * r;

        // Pass 1: Horizontal grid line crossings (y = row) in steep octants (|dx| >= |dy| - 0.5).
        // The 0.5 overlap margin prevents diagonal gaps near the 45-degree octant boundaries.
        for (int row = 0; row < rows; ++row) {
            const double dy = static_cast<double>(row) - cy;
            const double absDy = std::fabs(dy);
            if (absDy > r) {
                continue;
            }

            const double dx = std::sqrt((std::max)(0.0, rSq - dy * dy));
            if (dx + kOctantOverlapMargin < absDy) {
                continue;
            }

            const int colRight = static_cast<int>(std::llround(cx + dx));
            if (grid.isValidIndex(row, colRight)) {
                grid.setSelected(row, colRight, true);
            }

            const int colLeft = static_cast<int>(std::llround(cx - dx));
            if (grid.isValidIndex(row, colLeft)) {
                grid.setSelected(row, colLeft, true);
            }
        }

        // Pass 2: Vertical grid line crossings (x = col) in shallow octants (|dy| >= |dx| - 0.5).
        for (int col = 0; col < cols; ++col) {
            const double dx = static_cast<double>(col) - cx;
            const double absDx = std::fabs(dx);
            if (absDx > r) {
                continue;
            }

            const double dy = std::sqrt((std::max)(0.0, rSq - dx * dx));
            if (dy + kOctantOverlapMargin < absDx) {
                continue;
            }

            const int rowBottom = static_cast<int>(std::llround(cy + dy));
            if (grid.isValidIndex(rowBottom, col)) {
                grid.setSelected(rowBottom, col, true);
            }

            const int rowTop = static_cast<int>(std::llround(cy - dy));
            if (grid.isValidIndex(rowTop, col)) {
                grid.setSelected(rowTop, col, true);
            }
        }

        // Fallback for very small circles that fit strictly between grid lines inside the grid:
        // select the grid point(s) with minimum radial error |d - R| if within half-cell diagonal.
        if (grid.selectedCount() == 0) {
            double bestError = std::numeric_limits<double>::infinity();
            for (int row = 0; row < rows; ++row) {
                for (int col = 0; col < cols; ++col) {
                    const double d = distance(circle.center, { static_cast<double>(col), static_cast<double>(row) });
                    const double err = std::fabs(d - r);
                    if (err < bestError) {
                        bestError = err;
                    }
                }
            }

            if (bestError <= kFallbackMaxRadialError) {
                for (int row = 0; row < rows; ++row) {
                    for (int col = 0; col < cols; ++col) {
                        const double d = distance(circle.center, { static_cast<double>(col), static_cast<double>(row) });
                        const double err = std::fabs(d - r);
                        if (err <= bestError + kTieTolerance) {
                            grid.setSelected(row, col, true);
                        }
                    }
                }
            }
        }

        // Compute concentric inner and outer bounding radii over the selected grid points.
        const std::vector<Point2D> selected = grid.getSelectedGridPoints();
        result.selectedCount = static_cast<int>(selected.size());
        if (!selected.empty()) {
            double minDist = std::numeric_limits<double>::infinity();
            double maxDist = 0.0;
            for (const Point2D& pt : selected) {
                const double d = distance(circle.center, pt);
                minDist = (std::min)(minDist, d);
                maxDist = (std::max)(maxDist, d);
            }
            result.hasBounds = true;
            result.innerRadius = minDist;
            result.outerRadius = maxDist;
        }

        return result;
    }
}
