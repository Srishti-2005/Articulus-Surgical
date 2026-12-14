#include "CoordinateMapper.h"

#include <algorithm>
#include <cmath>

namespace Articulus
{
    CoordinateMapper::CoordinateMapper(int rows, int cols, double marginRatio)
        : _rows((std::max)(2, rows))
        , _cols((std::max)(2, cols))
        , _marginRatio(std::clamp(marginRatio, 0.02, 0.40))
        , _canvasWidth(600)
        , _canvasHeight(600)
        , _spacing(1.0)
        , _originX(0.0)
        , _originY(0.0)
    {
        recalculateLayout();
    }

    void CoordinateMapper::setCanvasSize(int width, int height)
    {
        _canvasWidth = (std::max)(1, width);
        _canvasHeight = (std::max)(1, height);
        recalculateLayout();
    }

    void CoordinateMapper::recalculateLayout()
    {
        const double minDim = static_cast<double>((std::min)(_canvasWidth, _canvasHeight));
        const double marginPx = minDim * _marginRatio;
        const double usableWidth = (std::max)(1.0, static_cast<double>(_canvasWidth) - 2.0 * marginPx);
        const double usableHeight = (std::max)(1.0, static_cast<double>(_canvasHeight) - 2.0 * marginPx);

        const double stepX = usableWidth / static_cast<double>(_cols - 1);
        const double stepY = usableHeight / static_cast<double>(_rows - 1);
        _spacing = (std::max)(1.0, (std::min)(stepX, stepY));

        const double totalGridW = _spacing * static_cast<double>(_cols - 1);
        const double totalGridH = _spacing * static_cast<double>(_rows - 1);
        _originX = (static_cast<double>(_canvasWidth) - totalGridW) * 0.5;
        _originY = (static_cast<double>(_canvasHeight) - totalGridH) * 0.5;
    }

    Point2D CoordinateMapper::gridToCanvas(const Point2D& gridPoint) const
    {
        return {
            _originX + gridPoint.x * _spacing,
            _originY + gridPoint.y * _spacing
        };
    }

    Point2D CoordinateMapper::gridIndexToCanvas(int row, int col) const
    {
        return gridToCanvas({ static_cast<double>(col), static_cast<double>(row) });
    }

    Point2D CoordinateMapper::canvasToGrid(const Point2D& canvasPoint) const
    {
        return {
            (canvasPoint.x - _originX) / _spacing,
            (canvasPoint.y - _originY) / _spacing
        };
    }

    double CoordinateMapper::gridRadiusToCanvas(double gridRadius) const
    {
        return gridRadius * _spacing;
    }

    double CoordinateMapper::canvasRadiusToGrid(double canvasRadius) const
    {
        return canvasRadius / _spacing;
    }

    bool CoordinateMapper::findNearestGridPoint(const Point2D& canvasPoint,
                                                int& outRow,
                                                int& outCol,
                                                double maxPixelDistance) const
    {
        if (!isFinitePoint(canvasPoint)) {
            return false;
        }

        const Point2D gridPos = canvasToGrid(canvasPoint);
        const int nearestCol = std::clamp(static_cast<int>(std::llround(gridPos.x)), 0, _cols - 1);
        const int nearestRow = std::clamp(static_cast<int>(std::llround(gridPos.y)), 0, _rows - 1);

        const Point2D candidateCanvas = gridIndexToCanvas(nearestRow, nearestCol);
        const double threshold = (maxPixelDistance >= 0.0) ? maxPixelDistance : (kDefaultHitRatio * _spacing);

        if (distance(canvasPoint, candidateCanvas) <= threshold) {
            outRow = nearestRow;
            outCol = nearestCol;
            return true;
        }
        return false;
    }
}
