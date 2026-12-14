#ifndef CIRCLE_FITTER_H
#define CIRCLE_FITTER_H

#include "../Common/GeometryUtils.h"
#include <string>
#include <vector>

namespace Articulus
{
    //! Output of best-fit circle estimation.
    struct CircleFitResult
    {
        bool success = false;
        Circle2D circle;
        double rmsError = 0.0;
        std::string message;
    };

    //! Fits a 2D circle to a set of points using centroid-shifted algebraic least-squares
    //! initialization (Kasa) followed by damped Gauss-Newton (Levenberg-Marquardt)
    //! orthogonal distance refinement.
    class CircleFitter
    {
    public:
        //! Compute the best-fit circle for the supplied 2D points.
        //! Rejects fewer than 3 distinct points, collinear configurations, and invalid numbers.
        static CircleFitResult fit(const std::vector<Point2D>& points);
    };
}

#endif // CIRCLE_FITTER_H
