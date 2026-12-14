#include "GridCanvas.h"

#include <cmath>
#include <cstdlib>

namespace Articulus
{
    namespace
    {
        constexpr GLubyte kGrayR = 127;
        constexpr GLubyte kGrayG = 127;
        constexpr GLubyte kGrayB = 127;

        constexpr GLubyte kBluePointR = 0;
        constexpr GLubyte kBluePointG = 80;
        constexpr GLubyte kBluePointB = 240;

        constexpr GLubyte kStatusNormalR = 70;
        constexpr GLubyte kStatusNormalG = 70;
        constexpr GLubyte kStatusNormalB = 70;

        constexpr GLubyte kStatusErrorR = 200;
        constexpr GLubyte kStatusErrorG = 30;
        constexpr GLubyte kStatusErrorB = 30;
    }

    GridCanvas::GridCanvas(int rows, int cols)
        : _grid(rows, cols)
        , _mapper(rows, cols)
        , _statusIsError(false)
    {
    }

    GridCanvas::~GridCanvas()
    {
    }

    void GridCanvas::onResize(GLuint width, GLuint height)
    {
        _mapper.setCanvasSize(static_cast<int>(width), static_cast<int>(height));
    }

    void GridCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
    {
        if (key == 27) { // ESC
            std::exit(0);
        }
    }

    void GridCanvas::renderGridPoints()
    {
        for (int r = 0; r < _grid.rows(); ++r) {
            for (int c = 0; c < _grid.cols(); ++c) {
                const Point2D pos = _mapper.gridIndexToCanvas(r, c);
                const GLint px = static_cast<GLint>(std::llround(pos.x));
                const GLint py = static_cast<GLint>(std::llround(pos.y));
                if (_grid.isSelected(r, c)) {
                    drawPoint(px, py, kBluePointR, kBluePointG, kBluePointB);
                } else {
                    drawPoint(px, py, kGrayR, kGrayG, kGrayB);
                }
            }
        }
    }

    void GridCanvas::renderStatusText(const std::string& text, bool isError)
    {
        if (text.empty() || _height < 24) {
            return;
        }
        if (isError) {
            drawText(12, static_cast<GLint>(_height) - 10, text, kStatusErrorR, kStatusErrorG, kStatusErrorB);
        } else {
            drawText(12, static_cast<GLint>(_height) - 10, text, kStatusNormalR, kStatusNormalG, kStatusNormalB);
        }
    }
}
