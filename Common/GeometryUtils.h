#ifndef GEOMETRY_UTILS_H
#define GEOMETRY_UTILS_H

#include <vector>

namespace Articulus
{
    //! Mathematical constants used across geometry algorithms.
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDefaultEpsilon = 1e-10;

    //! 2D floating-point point in either logical grid space or canvas pixel space.
    struct Point2D
    {
        double x = 0.0;
        double y = 0.0;
    };

    //! 2D circle defined by a floating-point center and radius.
    struct Circle2D
    {
        Point2D center;
        double radius = 0.0;
    };

    //! 2D rotated ellipse defined by center, semi-axes, and major-axis angle (radians).
    struct Ellipse2D
    {
        Point2D center;
        double semiMajor = 0.0;
        double semiMinor = 0.0;
        double angleRad = 0.0;
    };

    //! Compute squared Euclidean distance between two 2D points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Compute Euclidean distance between two 2D points.
    double distance(const Point2D& a, const Point2D& b);

    //! Return true if both coordinates of the point are finite numbers.
    bool isFinitePoint(const Point2D& p);

    //! Compute centroid (arithmetic mean) of a non-empty point set.
    //! \return True if points is non-empty and all values are finite.
    bool computeCentroid(const std::vector<Point2D>& points, Point2D& outCentroid);

    //! Solve dense N x N linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \param a        Coefficient matrix (modified in place).
    //! \param b        Right-hand side vector (modified in place).
    //! \param x        Output solution vector.
    //! \param pivotTol Minimum relative pivot threshold to reject singular/ill-conditioned systems.
    //! \return True if a unique well-conditioned solution was found.
    bool solveLinearSystem(std::vector<std::vector<double>>& a,
                           std::vector<double>& b,
                           std::vector<double>& x,
                           double pivotTol = 1e-10);

    //! Compute eigenvalues and orthonormal eigenvectors of a 3x3 real symmetric matrix
    //! using the cyclic Jacobi rotation algorithm.
    //! \param mat          Input 3x3 symmetric matrix.
    //! \param eigenvalues  Output array of 3 eigenvalues.
    //! \param eigenvectors Output 3x3 matrix whose columns are the corresponding eigenvectors.
    //! \return True if the matrix contains finite values and converged within iteration budget.
    bool jacobiEigenSymmetric3x3(const double mat[3][3],
                                 double eigenvalues[3],
                                 double eigenvectors[3][3]);
}

#endif // GEOMETRY_UTILS_H
