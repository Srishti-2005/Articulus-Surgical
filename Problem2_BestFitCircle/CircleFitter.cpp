#include "CircleFitter.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Articulus
{
    namespace
    {
        constexpr double kDuplicateTolerance = 1e-9;
        constexpr double kCollinearTolerance = 1e-10;
        constexpr double kMaxRadiusToSpanRatio = 1e4;
        constexpr int kMaxLmIterations = 20;

        bool hasAtLeastThreeDistinctPoints(const std::vector<Point2D>& points, double& outSpan)
        {
            std::vector<Point2D> unique;
            unique.reserve(points.size());

            double minX = std::numeric_limits<double>::infinity();
            double maxX = -std::numeric_limits<double>::infinity();
            double minY = std::numeric_limits<double>::infinity();
            double maxY = -std::numeric_limits<double>::infinity();

            for (const Point2D& p : points) {
                if (!isFinitePoint(p)) {
                    return false;
                }
                minX = (std::min)(minX, p.x);
                maxX = (std::max)(maxX, p.x);
                minY = (std::min)(minY, p.y);
                maxY = (std::max)(maxY, p.y);

                bool isDup = false;
                for (const Point2D& u : unique) {
                    if (distanceSquared(p, u) <= kDuplicateTolerance * kDuplicateTolerance) {
                        isDup = true;
                        break;
                    }
                }
                if (!isDup) {
                    unique.push_back(p);
                }
            }

            const double dx = maxX - minX;
            const double dy = maxY - minY;
            outSpan = std::sqrt(dx * dx + dy * dy);
            return unique.size() >= 3 && outSpan > kDuplicateTolerance;
        }

        double computeGeometricCost(const std::vector<Point2D>& centered,
                                    double cx,
                                    double cy,
                                    double r)
        {
            double sse = 0.0;
            for (const Point2D& p : centered) {
                const double d = std::hypot(p.x - cx, p.y - cy);
                const double err = d - r;
                sse += err * err;
            }
            return sse;
        }
    }

    CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points)
    {
        CircleFitResult result;

        if (points.size() < 3) {
            result.message = "Insufficient points: select at least 3 non-collinear points.";
            return result;
        }

        double pointSpan = 0.0;
        if (!hasAtLeastThreeDistinctPoints(points, pointSpan)) {
            result.message = "Insufficient distinct points: select at least 3 distinct points.";
            return result;
        }

        Point2D centroid;
        if (!computeCentroid(points, centroid)) {
            result.message = "Invalid non-finite point coordinates.";
            return result;
        }

        // Shift coordinates to centroid to improve numerical conditioning.
        std::vector<Point2D> centered;
        centered.reserve(points.size());
        double suu = 0.0;
        double suv = 0.0;
        double svv = 0.0;
        double su = 0.0;
        double sv = 0.0;
        double suuu = 0.0;
        double suvv = 0.0;
        double svvv = 0.0;
        double svuu = 0.0;
        double sRadSq = 0.0;

        for (const Point2D& p : points) {
            const double u = p.x - centroid.x;
            const double v = p.y - centroid.y;
            centered.push_back({ u, v });

            const double u2 = u * u;
            const double v2 = v * v;
            const double r2 = u2 + v2;

            su += u;
            sv += v;
            suu += u2;
            suv += u * v;
            svv += v2;
            suuu += u2 * u;
            suvv += u * v2;
            svvv += v2 * v;
            svuu += v * u2;
            sRadSq += r2;
        }

        // Verify non-collinearity via 2x2 centered covariance determinant.
        const double covDet = suu * svv - suv * suv;
        const double covTrace = suu + svv;
        if (covTrace <= 0.0 || covDet <= kCollinearTolerance * covTrace * covTrace) {
            result.message = "Collinear or degenerate points: cannot fit a unique circle.";
            return result;
        }

        // Solve 3x3 algebraic normal equations: u^2 + v^2 + A*u + B*v + C = 0.
        const double n = static_cast<double>(points.size());
        std::vector<std::vector<double>> mat = {
            { suu, suv, su },
            { suv, svv, sv },
            { su,  sv,  n  }
        };
        std::vector<double> rhs = {
            -(suuu + suvv),
            -(svuu + svvv),
            -sRadSq
        };
        std::vector<double> coeffs;
        if (!solveLinearSystem(mat, rhs, coeffs, kCollinearTolerance)) {
            result.message = "Singular system: points are collinear or poorly conditioned.";
            return result;
        }

        const double coeffA = coeffs[0];
        const double coeffB = coeffs[1];
        const double coeffC = coeffs[2];

        double cx = -0.5 * coeffA;
        double cy = -0.5 * coeffB;
        const double rSq = 0.25 * (coeffA * coeffA + coeffB * coeffB) - coeffC;
        if (!std::isfinite(rSq) || rSq <= 0.0) {
            result.message = "Invalid circle fit: computed radius squared is non-positive.";
            return result;
        }

        double r = std::sqrt(rSq);
        if (!std::isfinite(r) || r > kMaxRadiusToSpanRatio * pointSpan) {
            result.message = "Points are nearly collinear: fitted circle radius is unstable.";
            return result;
        }

        // Stage 2: Damped Gauss-Newton (Levenberg-Marquardt) refinement on geometric distances.
        double currentCost = computeGeometricCost(centered, cx, cy, r);
        double lambda = 1e-3;

        for (int iter = 0; iter < kMaxLmIterations; ++iter) {
            std::vector<std::vector<double>> jtj(3, std::vector<double>(3, 0.0));
            std::vector<double> negJte(3, 0.0);

            for (const Point2D& p : centered) {
                const double dx = p.x - cx;
                const double dy = p.y - cy;
                const double d = std::hypot(dx, dy);
                if (d <= 1e-12) {
                    continue;
                }

                const double err = d - r;
                const double j0 = -dx / d;
                const double j1 = -dy / d;
                const double j2 = -1.0;

                jtj[0][0] += j0 * j0; jtj[0][1] += j0 * j1; jtj[0][2] += j0 * j2;
                jtj[1][0] += j1 * j0; jtj[1][1] += j1 * j1; jtj[1][2] += j1 * j2;
                jtj[2][0] += j2 * j0; jtj[2][1] += j2 * j1; jtj[2][2] += j2 * j2;

                negJte[0] -= j0 * err;
                negJte[1] -= j1 * err;
                negJte[2] -= j2 * err;
            }

            for (int k = 0; k < 3; ++k) {
                jtj[k][k] += lambda * (std::max)(1.0, jtj[k][k]);
            }

            std::vector<double> delta;
            if (!solveLinearSystem(jtj, negJte, delta, 1e-12)) {
                break;
            }

            const double nextCx = cx + delta[0];
            const double nextCy = cy + delta[1];
            const double nextR = r + delta[2];
            if (!std::isfinite(nextCx) || !std::isfinite(nextCy) || !std::isfinite(nextR) || nextR <= 0.0) {
                lambda *= 10.0;
                continue;
            }

            const double nextCost = computeGeometricCost(centered, nextCx, nextCy, nextR);
            if (nextCost <= currentCost) {
                const double stepNorm = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
                cx = nextCx;
                cy = nextCy;
                r = nextR;
                currentCost = nextCost;
                lambda = (std::max)(1e-9, lambda * 0.3);
                if (stepNorm < 1e-10) {
                    break;
                }
            } else {
                lambda *= 10.0;
            }
        }

        if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(r) ||
            r <= 0.0 || r > kMaxRadiusToSpanRatio * pointSpan) {
            result.message = "Numerically unstable circle fit rejected.";
            return result;
        }

        result.success = true;
        result.circle.center = { centroid.x + cx, centroid.y + cy };
        result.circle.radius = r;
        result.rmsError = std::sqrt(currentCost / n);
        result.message = "Best-fit circle computed successfully.";
        return result;
    }
}
