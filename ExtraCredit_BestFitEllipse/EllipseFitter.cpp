#include "EllipseFitter.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Articulus
{
    namespace
    {
        constexpr double kDuplicateTolerance = 1e-9;
        constexpr double kCollinearTolerance = 1e-10;
        constexpr double kZeroEigenTolerance = 1e-10;
        constexpr double kMaxAxisToSpanRatio = 1e3;

        bool countDistinctAndSpan(const std::vector<Point2D>& points,
                                  int& outDistinct,
                                  double& outSpan)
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

                bool dup = false;
                for (const Point2D& u : unique) {
                    if (distanceSquared(p, u) <= kDuplicateTolerance * kDuplicateTolerance) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) {
                    unique.push_back(p);
                }
            }

            outDistinct = static_cast<int>(unique.size());
            outSpan = std::hypot(maxX - minX, maxY - minY);
            return outSpan > kDuplicateTolerance;
        }

        //! Approximate Euclidean distance from a point to an ellipse by Newton iteration
        //! in the ellipse's principal coordinate frame.
        double pointToEllipseDistance(const Point2D& pt, const Ellipse2D& e)
        {
            const double dx = pt.x - e.center.x;
            const double dy = pt.y - e.center.y;
            const double cosP = std::cos(e.angleRad);
            const double sinP = std::sin(e.angleRad);

            // Transform into ellipse-local axes and fold into first quadrant by symmetry.
            const double px = std::fabs(dx * cosP + dy * sinP);
            const double py = std::fabs(-dx * sinP + dy * cosP);
            const double a = e.semiMajor;
            const double b = e.semiMinor;

            double tx = px;
            double ty = py;
            double t = std::atan2(a * ty, b * tx);
            for (int iter = 0; iter < 6; ++iter) {
                const double cosT = std::cos(t);
                const double sinT = std::sin(t);
                const double ex = a * cosT;
                const double ey = b * sinT;
                const double rx = ex - px;
                const double ry = ey - py;
                const double dxdt = -a * sinT;
                const double dydt = b * cosT;
                const double f = rx * dxdt + ry * dydt;
                const double df = dxdt * dxdt + dydt * dydt - rx * ex - ry * ey;
                if (std::fabs(df) <= 1e-14) {
                    break;
                }
                const double step = f / df;
                t = std::clamp(t - step, 0.0, kPi * 0.5);
                if (std::fabs(step) < 1e-10) {
                    break;
                }
            }

            const double cx = a * std::cos(t);
            const double cy = b * std::sin(t);
            return std::hypot(px - cx, py - cy);
        }
    }

    EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& points)
    {
        EllipseFitResult result;

        if (points.size() < 5) {
            result.message = "Insufficient points: select at least 5 non-collinear points for an ellipse.";
            return result;
        }

        int distinctCount = 0;
        double rawSpan = 0.0;
        if (!countDistinctAndSpan(points, distinctCount, rawSpan) || distinctCount < 5) {
            result.message = "Insufficient distinct points: select at least 5 distinct points.";
            return result;
        }

        Point2D centroid;
        if (!computeCentroid(points, centroid)) {
            result.message = "Invalid non-finite point coordinates.";
            return result;
        }

        // Compute uniform isotropic scale from RMS radius to keep conic terms well-conditioned.
        double sumRadSq = 0.0;
        for (const Point2D& p : points) {
            sumRadSq += distanceSquared(p, centroid);
        }
        const double scale = std::sqrt(sumRadSq / static_cast<double>(points.size()));
        if (!std::isfinite(scale) || scale <= kDuplicateTolerance) {
            result.message = "Degenerate point distribution.";
            return result;
        }

        // Normalize points and accumulate Halir-Flusser scatter blocks S1, S2, S3.
        double s1[3][3] = {};
        double s2[3][3] = {};
        double s3[3][3] = {};

        for (const Point2D& p : points) {
            const double u = (p.x - centroid.x) / scale;
            const double v = (p.y - centroid.y) / scale;
            const double d1[3] = { u * u, u * v, v * v };
            const double d2[3] = { u, v, 1.0 };

            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    s1[r][c] += d1[r] * d1[c];
                    s2[r][c] += d1[r] * d2[c];
                    s3[r][c] += d2[r] * d2[c];
                }
            }
        }

        // Check collinearity via the 2x2 centered covariance block of S3.
        const double covDet = s3[0][0] * s3[1][1] - s3[0][1] * s3[0][1];
        const double covTrace = s3[0][0] + s3[1][1];
        if (covTrace <= 0.0 || covDet <= kCollinearTolerance * covTrace * covTrace) {
            result.message = "Collinear points cannot form a unique ellipse.";
            return result;
        }

        // Invert 3x3 S3 column by column using Gaussian elimination with partial pivoting.
        double s3Inv[3][3] = {};
        for (int col = 0; col < 3; ++col) {
            std::vector<std::vector<double>> mat(3, std::vector<double>(3, 0.0));
            std::vector<double> rhs(3, 0.0);
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    mat[r][c] = s3[r][c];
                }
            }
            rhs[col] = 1.0;

            std::vector<double> sol;
            if (!solveLinearSystem(mat, rhs, sol, kCollinearTolerance)) {
                result.message = "Degenerate point layout: linear block is singular.";
                return result;
            }
            for (int r = 0; r < 3; ++r) {
                s3Inv[r][col] = sol[r];
            }
        }

        // T = -S3^{-1} * S2^T
        double tMat[3][3] = {};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                double sum = 0.0;
                for (int k = 0; k < 3; ++k) {
                    sum += s3Inv[r][k] * s2[c][k];
                }
                tMat[r][c] = -sum;
            }
        }

        // Reduced scatter matrix M = S1 + S2 * T (symmetrized).
        double mMat[3][3] = {};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                double sum = s1[r][c];
                for (int k = 0; k < 3; ++k) {
                    sum += s2[r][k] * tMat[k][c];
                }
                mMat[r][c] = sum;
            }
        }
        for (int r = 0; r < 3; ++r) {
            for (int c = r + 1; c < 3; ++c) {
                const double avg = 0.5 * (mMat[r][c] + mMat[c][r]);
                mMat[r][c] = avg;
                mMat[c][r] = avg;
            }
        }

        // Diagonalize M = V * diag(evalsM) * V^T to handle both exact/rank-deficient conics
        // (e.g., 5 points or noiseless circles/ellipses) and full-rank noisy point clouds.
        double evalsM[3] = {};
        double evecsM[3][3] = {};
        if (!jacobiEigenSymmetric3x3(mMat, evalsM, evecsM)) {
            result.message = "Eigensolver failed on reduced scatter matrix.";
            return result;
        }

        const double maxEvalM = (std::max)({ evalsM[0], evalsM[1], evalsM[2], 0.0 });
        if (maxEvalM <= 0.0) {
            result.message = "Degenerate scatter matrix.";
            return result;
        }

        const double zeroThreshold = kZeroEigenTolerance * maxEvalM;
        int zeroCount = 0;
        int zeroIdx = -1;
        for (int i = 0; i < 3; ++i) {
            if (evalsM[i] <= zeroThreshold) {
                ++zeroCount;
                zeroIdx = i;
            }
        }

        double a1[3] = {};
        bool foundQuadratic = false;

        if (zeroCount >= 2) {
            result.message = "Degenerate point configuration (multiple conic solutions / parallel lines).";
            return result;
        } else if (zeroCount == 1) {
            // Exact conic fit: unique nullvector of M must satisfy 4*a*c - b^2 > 0.
            for (int r = 0; r < 3; ++r) {
                a1[r] = evecsM[r][zeroIdx];
            }
            const double disc = 4.0 * a1[0] * a1[2] - a1[1] * a1[1];
            const double normSq = a1[0] * a1[0] + a1[1] * a1[1] + a1[2] * a1[2];
            if (disc > 1e-10 * normSq) {
                foundQuadratic = true;
            } else {
                result.message = "Selected points lie on a non-elliptic conic (parabola/hyperbola).";
                return result;
            }
        } else {
            // Full-rank SPD M: whiten with W = V * D^{-1/2} and diagonalize K = W^T * C1 * W.
            // Constraint matrix C1 = [[0, 0, 2], [0, -1, 0], [2, 0, 0]].
            double wMat[3][3] = {};
            for (int c = 0; c < 3; ++c) {
                const double invSqrt = 1.0 / std::sqrt(evalsM[c]);
                for (int r = 0; r < 3; ++r) {
                    wMat[r][c] = evecsM[r][c] * invSqrt;
                }
            }

            // Compute C1 * W, then K = W^T * (C1 * W).
            double c1W[3][3] = {};
            for (int c = 0; c < 3; ++c) {
                c1W[0][c] = 2.0 * wMat[2][c];
                c1W[1][c] = -wMat[1][c];
                c1W[2][c] = 2.0 * wMat[0][c];
            }

            double kMat[3][3] = {};
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    double sum = 0.0;
                    for (int k = 0; k < 3; ++k) {
                        sum += wMat[k][r] * c1W[k][c];
                    }
                    kMat[r][c] = sum;
                }
            }
            for (int r = 0; r < 3; ++r) {
                for (int c = r + 1; c < 3; ++c) {
                    const double avg = 0.5 * (kMat[r][c] + kMat[c][r]);
                    kMat[r][c] = avg;
                    kMat[c][r] = avg;
                }
            }

            double evalsK[3] = {};
            double evecsK[3][3] = {};
            if (!jacobiEigenSymmetric3x3(kMat, evalsK, evecsK)) {
                result.message = "Eigensolver failed on constrained ellipse matrix.";
                return result;
            }

            double bestEval = -std::numeric_limits<double>::infinity();
            for (int k = 0; k < 3; ++k) {
                if (evalsK[k] <= 0.0) {
                    continue;
                }
                double cand[3] = {};
                for (int r = 0; r < 3; ++r) {
                    cand[r] = wMat[r][0] * evecsK[0][k]
                            + wMat[r][1] * evecsK[1][k]
                            + wMat[r][2] * evecsK[2][k];
                }
                const double disc = 4.0 * cand[0] * cand[2] - cand[1] * cand[1];
                const double normSq = cand[0] * cand[0] + cand[1] * cand[1] + cand[2] * cand[2];
                if (disc > 1e-12 * normSq && evalsK[k] > bestEval) {
                    bestEval = evalsK[k];
                    a1[0] = cand[0];
                    a1[1] = cand[1];
                    a1[2] = cand[2];
                    foundQuadratic = true;
                }
            }
        }

        if (!foundQuadratic) {
            result.message = "No valid ellipse satisfies the selected point configuration.";
            return result;
        }

        // Recover linear and constant terms a2 = T * a1 = [d, e, f]^T.
        double a2[3] = {};
        for (int r = 0; r < 3; ++r) {
            a2[r] = tMat[r][0] * a1[0] + tMat[r][1] * a1[1] + tMat[r][2] * a1[2];
        }

        double coeffA = a1[0];
        double coeffB = a1[1];
        double coeffC = a1[2];
        double coeffD = a2[0];
        double coeffE = a2[1];
        double coeffF = a2[2];

        // Normalize sign so coeffA > 0 (since 4*A*C - B^2 > 0, A and C share the same sign).
        if (coeffA < 0.0) {
            coeffA = -coeffA;
            coeffB = -coeffB;
            coeffC = -coeffC;
            coeffD = -coeffD;
            coeffE = -coeffE;
            coeffF = -coeffF;
        }

        const double denom = 4.0 * coeffA * coeffC - coeffB * coeffB;
        if (!std::isfinite(denom) || denom <= 0.0) {
            result.message = "Invalid conic discriminant: not an ellipse.";
            return result;
        }

        // Center in normalized coordinates.
        const double uc = (coeffB * coeffE - 2.0 * coeffC * coeffD) / denom;
        const double vc = (coeffB * coeffD - 2.0 * coeffA * coeffE) / denom;
        const double fc = coeffA * uc * uc + coeffB * uc * vc + coeffC * vc * vc
                        + coeffD * uc + coeffE * vc + coeffF;
        if (!std::isfinite(fc) || -fc <= 0.0) {
            result.message = "Degenerate/imaginary ellipse fit rejected.";
            return result;
        }

        // Diagonalize 2x2 quadratic form [[A, B/2], [B/2, C]].
        const double halfB = 0.5 * coeffB;
        const double traceHalf = 0.5 * (coeffA + coeffC);
        const double diffHalf = 0.5 * (coeffA - coeffC);
        const double rad = std::hypot(diffHalf, halfB);
        const double lamMax = traceHalf + rad;
        const double lamMin = traceHalf - rad;
        if (lamMin <= 0.0 || lamMax <= 0.0) {
            result.message = "Non-positive quadratic eigenvalues.";
            return result;
        }

        const double normMajor = std::sqrt(-fc / lamMin);
        const double normMinor = std::sqrt(-fc / lamMax);
        const double normSpan = rawSpan / scale;
        if (!std::isfinite(normMajor) || !std::isfinite(normMinor) ||
            normMajor <= 0.0 || normMinor <= 0.0 ||
            normMajor > kMaxAxisToSpanRatio * normSpan) {
            result.message = "Unstable ellipse fit: axes exceed conditioning bounds.";
            return result;
        }

        // Major-axis direction corresponds to eigenvector of smaller eigenvalue lamMin.
        double vx = lamMin - coeffC;
        double vy = halfB;
        if (std::hypot(vx, vy) < std::hypot(halfB, lamMin - coeffA)) {
            vx = halfB;
            vy = lamMin - coeffA;
        }
        const double angleRad = std::atan2(vy, vx);

        Ellipse2D fitted;
        fitted.center = { centroid.x + scale * uc, centroid.y + scale * vc };
        fitted.semiMajor = scale * normMajor;
        fitted.semiMinor = scale * normMinor;
        fitted.angleRad = angleRad;

        if (!isFinitePoint(fitted.center) || !std::isfinite(fitted.semiMajor) ||
            !std::isfinite(fitted.semiMinor) || !std::isfinite(fitted.angleRad)) {
            result.message = "Non-finite ellipse geometry rejected.";
            return result;
        }

        double sse = 0.0;
        for (const Point2D& p : points) {
            const double d = pointToEllipseDistance(p, fitted);
            sse += d * d;
        }

        result.success = true;
        result.ellipse = fitted;
        result.rmsError = std::sqrt(sse / static_cast<double>(points.size()));
        result.message = "Best-fit ellipse computed successfully.";
        return result;
    }
}
