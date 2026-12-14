#include "MyCanvas.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace Articulus
{
    namespace
    {
        constexpr GLubyte kFittedCircleR = 220;
        constexpr GLubyte kFittedCircleG = 25;
        constexpr GLubyte kFittedCircleB = 25;
        constexpr GLfloat kFittedLineWidth = 2.4f;
    }

    Problem2Canvas::Problem2Canvas()
        : _hasFittedCircle(false)
    {
        _statusMessage = "Click points to select | G: Best-Fit Circle | C: Clear | ESC: Exit";
    }

    Problem2Canvas::~Problem2Canvas()
    {
    }

    void Problem2Canvas::display()
    {
        clear();

        renderGridPoints();

        if (_hasFittedCircle && _fitResult.success) {
            const Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.circle.center);
            const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_fitResult.circle.radius));
            drawCircleF(static_cast<GLfloat>(centerCanvas.x),
                        static_cast<GLfloat>(centerCanvas.y),
                        radiusPx,
                        kFittedCircleR,
                        kFittedCircleG,
                        kFittedCircleB,
                        kFittedLineWidth);
        }

        renderStatusText(_statusMessage, _statusIsError);
        swapBuffers();
    }

    void Problem2Canvas::onMouseButton(int button, int state, int x, int y)
    {
        if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
            return;
        }

        int row = -1;
        int col = -1;
        if (_mapper.findNearestGridPoint({ static_cast<double>(x), static_cast<double>(y) }, row, col)) {
            _grid.toggleSelected(row, col);
            _hasFittedCircle = false;
            _statusIsError = false;

            std::ostringstream oss;
            oss << "Selected: " << _grid.selectedCount() << " points | Press G to fit circle, C to clear";
            _statusMessage = oss.str();
            refresh();
        }
    }

    void Problem2Canvas::onKeyboard(unsigned char key, int x, int y)
    {
        if (key == 'g' || key == 'G') {
            const std::vector<Point2D> selected = _grid.getSelectedGridPoints();
            _fitResult = CircleFitter::fit(selected);

            if (_fitResult.success) {
                _hasFittedCircle = true;
                _statusIsError = false;

                std::ostringstream oss;
                oss << std::fixed << std::setprecision(2)
                    << "Circle center=(" << _fitResult.circle.center.x << ", "
                    << _fitResult.circle.center.y << ") | R=" << _fitResult.circle.radius
                    << " | RMS=" << _fitResult.rmsError;
                _statusMessage = oss.str();
                std::cout << "[Problem 2] " << _statusMessage << std::endl;
            } else {
                _hasFittedCircle = false;
                _statusIsError = true;
                _statusMessage = _fitResult.message;
                std::cout << "[Problem 2] " << _statusMessage << std::endl;
            }
            refresh();
            return;
        }

        if (key == 'c' || key == 'C') {
            _grid.clearSelection();
            _hasFittedCircle = false;
            _fitResult = CircleFitResult{};
            _statusIsError = false;
            _statusMessage = "Grid cleared | Click points to select | G: Fit | C: Clear";
            std::cout << "[Problem 2] Grid cleared." << std::endl;
            refresh();
            return;
        }

        GridCanvas::onKeyboard(key, x, y);
    }
}
