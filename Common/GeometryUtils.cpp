#include "GeometryUtils.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Articulus
{
    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(distanceSquared(a, b));
    }

    bool isFinitePoint(const Point2D& p)
    {
        return std::isfinite(p.x) && std::isfinite(p.y);
    }

    bool computeCentroid(const std::vector<Point2D>& points, Point2D& outCentroid)
    {
        if (points.empty()) {
            return false;
        }

        double sumX = 0.0;
        double sumY = 0.0;
        for (const Point2D& p : points) {
            if (!isFinitePoint(p)) {
                return false;
            }
            sumX += p.x;
            sumY += p.y;
        }

        const double count = static_cast<double>(points.size());
        outCentroid.x = sumX / count;
        outCentroid.y = sumY / count;
        return isFinitePoint(outCentroid);
    }

    bool solveLinearSystem(std::vector<std::vector<double>>& a,
                           std::vector<double>& b,
                           std::vector<double>& x,
                           double pivotTol)
    {
        const std::size_t n = a.size();
        if (n == 0 || b.size() != n) {
            return false;
        }
        for (const auto& row : a) {
            if (row.size() != n) {
                return false;
            }
        }

        // Track matrix scale so singularity checks remain invariant to coordinate magnitude.
        double maxAbsEntry = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
            for (std::size_t c = 0; c < n; ++c) {
                if (!std::isfinite(a[r][c])) {
                    return false;
                }
                maxAbsEntry = (std::max)(maxAbsEntry, std::fabs(a[r][c]));
            }
            if (!std::isfinite(b[r])) {
                return false;
            }
        }
        if (maxAbsEntry <= 0.0) {
            return false;
        }

        const double minPivot = pivotTol * maxAbsEntry;

        // Forward elimination with partial pivoting.
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivotRow = col;
            double bestAbs = std::fabs(a[col][col]);
            for (std::size_t row = col + 1; row < n; ++row) {
                const double candidate = std::fabs(a[row][col]);
                if (candidate > bestAbs) {
                    bestAbs = candidate;
                    pivotRow = row;
                }
            }

            if (bestAbs <= minPivot) {
                return false;
            }

            if (pivotRow != col) {
                std::swap(a[col], a[pivotRow]);
                std::swap(b[col], b[pivotRow]);
            }

            const double diag = a[col][col];
            for (std::size_t row = col + 1; row < n; ++row) {
                const double factor = a[row][col] / diag;
                if (factor == 0.0) {
                    continue;
                }
                a[row][col] = 0.0;
                for (std::size_t k = col + 1; k < n; ++k) {
                    a[row][k] -= factor * a[col][k];
                }
                b[row] -= factor * b[col];
            }
        }

        // Back substitution.
        x.assign(n, 0.0);
        for (std::size_t i = n; i-- > 0;) {
            double rhs = b[i];
            for (std::size_t j = i + 1; j < n; ++j) {
                rhs -= a[i][j] * x[j];
            }
            if (std::fabs(a[i][i]) <= minPivot) {
                return false;
            }
            x[i] = rhs / a[i][i];
            if (!std::isfinite(x[i])) {
                return false;
            }
        }

        return true;
    }

    bool jacobiEigenSymmetric3x3(const double mat[3][3],
                                 double eigenvalues[3],
                                 double eigenvectors[3][3])
    {
        double a[3][3];
        double maxAbs = 0.0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (!std::isfinite(mat[r][c])) {
                    return false;
                }
                a[r][c] = mat[r][c];
                maxAbs = (std::max)(maxAbs, std::fabs(mat[r][c]));
                eigenvectors[r][c] = (r == c) ? 1.0 : 0.0;
            }
        }

        const double tol = (maxAbs > 0.0) ? (1e-14 * maxAbs) : 1e-14;
        const int maxSweeps = 50;

        for (int sweep = 0; sweep < maxSweeps; ++sweep) {
            // Locate largest off-diagonal entry in upper triangle.
            int p = 0;
            int q = 1;
            double largestOffDiag = std::fabs(a[0][1]);
            if (std::fabs(a[0][2]) > largestOffDiag) {
                p = 0;
                q = 2;
                largestOffDiag = std::fabs(a[0][2]);
            }
            if (std::fabs(a[1][2]) > largestOffDiag) {
                p = 1;
                q = 2;
                largestOffDiag = std::fabs(a[1][2]);
            }

            if (largestOffDiag <= tol) {
                break;
            }

            const double app = a[p][p];
            const double aqq = a[q][q];
            const double apq = a[p][q];
            const double tau = (aqq - app) / (2.0 * apq);
            const double t = (tau >= 0.0)
                ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
            const double c = 1.0 / std::sqrt(1.0 + t * t);
            const double s = t * c;

            // Apply Givens similarity transform to matrix a.
            a[p][p] = app - t * apq;
            a[q][q] = aqq + t * apq;
            a[p][q] = 0.0;
            a[q][p] = 0.0;

            for (int r = 0; r < 3; ++r) {
                if (r == p || r == q) {
                    continue;
                }
                const double arp = a[r][p];
                const double arq = a[r][q];
                a[r][p] = c * arp - s * arq;
                a[p][r] = a[r][p];
                a[r][q] = s * arp + c * arq;
                a[q][r] = a[r][q];
            }

            // Accumulate eigenvectors.
            for (int r = 0; r < 3; ++r) {
                const double vrp = eigenvectors[r][p];
                const double vrq = eigenvectors[r][q];
                eigenvectors[r][p] = c * vrp - s * vrq;
                eigenvectors[r][q] = s * vrp + c * vrq;
            }
        }

        for (int i = 0; i < 3; ++i) {
            eigenvalues[i] = a[i][i];
            if (!std::isfinite(eigenvalues[i])) {
                return false;
            }
        }
        return true;
    }
}
