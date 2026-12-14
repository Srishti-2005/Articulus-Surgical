#include "MyCanvas.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace Articulus
{
    namespace
    {
        constexpr double kMinDragPixels = 2.0;

        constexpr GLubyte kOrigCircleR = 0;
        constexpr GLubyte kOrigCircleG = 90;
        constexpr GLubyte kOrigCircleB = 255;

        constexpr GLubyte kBoundCircleR = 220;
        constexpr GLubyte kBoundCircleG = 25;
        constexpr GLubyte kBoundCircleB = 25;

        constexpr GLfloat kPreviewLineWidth = 1.8f;
        constexpr GLfloat kThickLineWidth = 3.2f;
        constexpr GLfloat kThinLineWidth = 1.1f;
    }

    Problem1Canvas::Problem1Canvas()
        : _isDragging(false)
        , _hasFinalResult(false)
    {
        _statusMessage = "Click and drag with left mouse button to draw a circle (ESC: Exit)";
    }

    Problem1Canvas::~Problem1Canvas()
    {
    }

    void Problem1Canvas::resetState()
    {
        _grid.clearSelection();
        _isDragging = false;
        _hasFinalResult = false;
        _activeCircleGrid = Circle2D{};
        _result = RasterizationResult{};
    }

    void Problem1Canvas::display()
    {
        clear();

        renderGridPoints();

        const Point2D centerCanvas = _mapper.gridToCanvas(_activeCircleGrid.center);
        const GLfloat cx = static_cast<GLfloat>(centerCanvas.x);
        const GLfloat cy = static_cast<GLfloat>(centerCanvas.y);

        if (_isDragging) {
            const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_activeCircleGrid.radius));
            if (radiusPx > 0.5f) {
                drawCircleF(cx, cy, radiusPx, kOrigCircleR, kOrigCircleG, kOrigCircleB, kPreviewLineWidth);
            }
        } else if (_hasFinalResult && _result.hasCircle) {
            const GLfloat origRadiusPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_activeCircleGrid.radius));
            drawCircleF(cx, cy, origRadiusPx, kOrigCircleR, kOrigCircleG, kOrigCircleB, kThickLineWidth);

            if (_result.hasBounds) {
                const GLfloat innerPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_result.innerRadius));
                const GLfloat outerPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_result.outerRadius));
                drawCircleF(cx, cy, innerPx, kBoundCircleR, kBoundCircleG, kBoundCircleB, kThinLineWidth);
                drawCircleF(cx, cy, outerPx, kBoundCircleR, kBoundCircleG, kBoundCircleB, kThinLineWidth);
            }
        }

        renderStatusText(_statusMessage, _statusIsError);
        swapBuffers();
    }

    void Problem1Canvas::onMouseButton(int button, int state, int x, int y)
    {
        if (button != GLUT_LEFT_BUTTON) {
            return;
        }

        const Point2D clickCanvas{ static_cast<double>(x), static_cast<double>(y) };

        if (state == GLUT_DOWN) {
            // Reset previous rasterization and preserve the exact (un-snapped) grid-space center.
            resetState();
            _activeCircleGrid.center = _mapper.canvasToGrid(clickCanvas);
            _activeCircleGrid.radius = 0.0;
            _isDragging = true;
            _statusIsError = false;
            _statusMessage = "Dragging... release left mouse button to rasterize";
            refresh();
        } else if (state == GLUT_UP && _isDragging) {
            const Point2D releaseGrid = _mapper.canvasToGrid(clickCanvas);
            _activeCircleGrid.radius = distance(_activeCircleGrid.center, releaseGrid);
            _isDragging = false;

            const double radiusPx = _mapper.gridRadiusToCanvas(_activeCircleGrid.radius);
            if (radiusPx < kMinDragPixels) {
                resetState();
                _statusIsError = false;
                _statusMessage = "Grid reset. Click and drag to draw a circle (ESC: Exit)";
                refresh();
                return;
            }

            _result = CircleRasterizer::rasterize(_activeCircleGrid, _grid);
            _hasFinalResult = true;

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "Points: " << _result.selectedCount
                << " | R=" << _activeCircleGrid.radius;
            if (_result.hasBounds) {
                oss << " | R_in=" << _result.innerRadius
                    << " | R_out=" << _result.outerRadius;
            } else {
                oss << " (outside grid)";
            }
            _statusIsError = (_result.selectedCount == 0);
            _statusMessage = oss.str();

            std::cout << "[Problem 1] Center(grid)=(" << _activeCircleGrid.center.x << ", "
                      << _activeCircleGrid.center.y << ") " << _statusMessage << std::endl;

            refresh();
        }
    }

    void Problem1Canvas::onMouseMotion(int x, int y)
    {
        if (!_isDragging) {
            return;
        }

        const Point2D dragGrid = _mapper.canvasToGrid({ static_cast<double>(x), static_cast<double>(y) });
        _activeCircleGrid.radius = distance(_activeCircleGrid.center, dragGrid);
        refresh();
    }

    void Problem1Canvas::onKeyboard(unsigned char key, int x, int y)
    {
        if (key == 'c' || key == 'C') {
            resetState();
            _statusIsError = false;
            _statusMessage = "Grid cleared. Click and drag to draw a circle (ESC: Exit)";
            refresh();
            return;
        }
        GridCanvas::onKeyboard(key, x, y);
    }
}
