#ifndef COORDINATE_MAPPER_H
#define COORDINATE_MAPPER_H

#include "GeometryUtils.h"
#include "GridModel.h"

namespace Articulus
{
    //! Maps bidirectionally between logical 20x20 grid coordinates [0..cols-1, 0..rows-1]
    //! and canvas pixel coordinates [0..width, 0..height].
    //! Uses uniform horizontal and vertical spacing so geometric circles in pixel space
    //! remain exact circles in logical grid space regardless of window aspect ratio.
    class CoordinateMapper
    {
    public:
        //! Default margin fraction reserved around the grid (10% of the smaller canvas dimension).
        static constexpr double kDefaultMarginRatio = 0.10;
        //! Default click hit-radius as a fraction of grid spacing.
        static constexpr double kDefaultHitRatio = 0.45;

        CoordinateMapper(int rows = kDefaultGridRows,
                         int cols = kDefaultGridCols,
                         double marginRatio = kDefaultMarginRatio);

        //! Update the canvas dimensions used by coordinate conversions.
        void setCanvasSize(int width, int height);

        //! Spacing between adjacent grid points in canvas pixels.
        double spacing() const { return _spacing; }

        //! Top-left grid point (col=0, row=0) X position in canvas pixels.
        double originX() const { return _originX; }

        //! Top-left grid point (col=0, row=0) Y position in canvas pixels.
        double originY() const { return _originY; }

        //! Convert logical grid coordinates (x=col, y=row) to canvas pixel coordinates.
        Point2D gridToCanvas(const Point2D& gridPoint) const;

        //! Convert integer grid indices (row, col) to canvas pixel coordinates.
        Point2D gridIndexToCanvas(int row, int col) const;

        //! Convert canvas pixel coordinates to continuous (un-snapped) logical grid coordinates.
        Point2D canvasToGrid(const Point2D& canvasPoint) const;

        //! Convert a scalar distance/radius from logical grid units to canvas pixels.
        double gridRadiusToCanvas(double gridRadius) const;

        //! Convert a scalar distance/radius from canvas pixels to logical grid units.
        double canvasRadiusToGrid(double canvasRadius) const;

        //! Find the nearest grid point to a canvas pixel position within maxPixelDistance.
        //! If maxPixelDistance < 0, defaults to kDefaultHitRatio * spacing().
        //! \return True if a grid point lies within the hit threshold.
        bool findNearestGridPoint(const Point2D& canvasPoint,
                                  int& outRow,
                                  int& outCol,
                                  double maxPixelDistance = -1.0) const;

    private:
        void recalculateLayout();

        int _rows;
        int _cols;
        double _marginRatio;
        int _canvasWidth;
        int _canvasHeight;
        double _spacing;
        double _originX;
        double _originY;
    };
}

#endif // COORDINATE_MAPPER_H
