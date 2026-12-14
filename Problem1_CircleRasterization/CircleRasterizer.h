#ifndef CIRCLE_RASTERIZER_H
#define CIRCLE_RASTERIZER_H

#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"

namespace Articulus
{
    //! Result of rasterizing a continuous circle onto the discrete 20x20 grid.
    struct RasterizationResult
    {
        bool hasCircle = false;
        bool hasBounds = false;
        int selectedCount = 0;
        double innerRadius = 0.0;
        double outerRadius = 0.0;
    };

    //! Rasterizes a continuous floating-point circle (in logical grid space) onto a GridModel
    //! without snapping the circle center to grid coordinates.
    class CircleRasterizer
    {
    public:
        //! Highlight the grid points that best represent the given continuous circle and compute
        //! the concentric inner and outer bounding circle radii from the selected point set.
        //! \param circle   User-defined circle in logical grid coordinates.
        //! \param grid     Target grid model (cleared and updated with selected points).
        //! \return Summary containing selection count and inner/outer radii.
        static RasterizationResult rasterize(const Circle2D& circle, GridModel& grid);
    };
}

#endif // CIRCLE_RASTERIZER_H
