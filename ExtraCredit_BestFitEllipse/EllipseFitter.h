#ifndef ELLIPSE_FITTER_H
#define ELLIPSE_FITTER_H

#include "../Common/GeometryUtils.h"
#include <string>
#include <vector>

namespace Articulus
{
    //! Output of constrained direct least-squares ellipse fitting.
    struct EllipseFitResult
    {
        bool success = false;
        Ellipse2D ellipse;
        double rmsError = 0.0;
        std::string message;
    };

    //! Fits a general rotated 2D ellipse to a set of points using the numerically
    //! stable Halir-Flusser (1998) formulation of direct least-squares conic fitting
    //! with the exact ellipse discriminant constraint (4*a*c - b^2 > 0).
    class EllipseFitter
    {
    public:
        //! Compute the best-fit ellipse for the supplied 2D points.
        //! Rejects fewer than 5 distinct points, collinear/degenerate inputs, and non-elliptic fits.
        static EllipseFitResult fit(const std::vector<Point2D>& points);
    };
}

#endif // ELLIPSE_FITTER_H
