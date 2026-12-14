#include "MyCanvas.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace Articulus
{
    namespace
    {
        constexpr GLubyte kFittedEllipseR = 220;
        constexpr GLubyte kFittedEllipseG = 25;
        constexpr GLubyte kFittedEllipseB = 25;
        constexpr GLfloat kFittedLineWidth = 2.4f;
    }

    ExtraCreditCanvas::ExtraCreditCanvas()
        : _hasFittedEllipse(false)
    {
        _statusMessage = "Click points to select (>=5) | G: Best-Fit Ellipse | C: Clear | ESC: Exit";
    }

    ExtraCreditCanvas::~ExtraCreditCanvas()
    {
    }

    void ExtraCreditCanvas::display()
    {
        clear();

        renderGridPoints();

        if (_hasFittedEllipse && _fitResult.success) {
            const Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.ellipse.center);
            const GLfloat majorPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_fitResult.ellipse.semiMajor));
            const GLfloat minorPx = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_fitResult.ellipse.semiMinor));
            drawEllipseF(static_cast<GLfloat>(centerCanvas.x),
                         static_cast<GLfloat>(centerCanvas.y),
                         majorPx,
                         minorPx,
                         static_cast<GLfloat>(_fitResult.ellipse.angleRad),
                         kFittedEllipseR,
                         kFittedEllipseG,
                         kFittedEllipseB,
                         kFittedLineWidth);
        }

        renderStatusText(_statusMessage, _statusIsError);
        swapBuffers();
    }

    void ExtraCreditCanvas::onMouseButton(int button, int state, int x, int y)
    {
        if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
            return;
        }

        int row = -1;
        int col = -1;
        if (_mapper.findNearestGridPoint({ static_cast<double>(x), static_cast<double>(y) }, row, col)) {
            _grid.toggleSelected(row, col);
            _hasFittedEllipse = false;
            _statusIsError = false;

            std::ostringstream oss;
            oss << "Selected: " << _grid.selectedCount() << " points | Press G to fit ellipse, C to clear";
            _statusMessage = oss.str();
            refresh();
        }
    }

    void ExtraCreditCanvas::onKeyboard(unsigned char key, int x, int y)
    {
        if (key == 'g' || key == 'G') {
            const std::vector<Point2D> selected = _grid.getSelectedGridPoints();
            _fitResult = EllipseFitter::fit(selected);

            if (_fitResult.success) {
                _hasFittedEllipse = true;
                _statusIsError = false;

                const double angleDeg = _fitResult.ellipse.angleRad * (180.0 / kPi);
                std::ostringstream oss;
                oss << std::fixed << std::setprecision(2)
                    << "Ellipse c=(" << _fitResult.ellipse.center.x << "," << _fitResult.ellipse.center.y
                    << ") a=" << _fitResult.ellipse.semiMajor
                    << " b=" << _fitResult.ellipse.semiMinor
                    << " ang=" << angleDeg << "deg | RMS=" << _fitResult.rmsError;
                _statusMessage = oss.str();
                std::cout << "[Extra Credit] " << _statusMessage << std::endl;
            } else {
                _hasFittedEllipse = false;
                _statusIsError = true;
                _statusMessage = _fitResult.message;
                std::cout << "[Extra Credit] " << _statusMessage << std::endl;
            }
            refresh();
            return;
        }

        if (key == 'c' || key == 'C') {
            _grid.clearSelection();
            _hasFittedEllipse = false;
            _fitResult = EllipseFitResult{};
            _statusIsError = false;
            _statusMessage = "Grid cleared | Click points (>=5) | G: Fit Ellipse | C: Clear";
            std::cout << "[Extra Credit] Grid cleared." << std::endl;
            refresh();
            return;
        }

        GridCanvas::onKeyboard(key, x, y);
    }
}
