#ifndef PROBLEM1_MY_CANVAS_H
#define PROBLEM1_MY_CANVAS_H

#include "../Common/GridCanvas.h"
#include "CircleRasterizer.h"

namespace Articulus
{
    //! Interactive canvas for Problem 1: Circle Rasterization.
    //! Left-mouse click-and-drag defines an arbitrary (un-snapped) circle center and radius;
    //! releasing the mouse rasterizes the circle onto the 20x20 grid and draws the original
    //! circle (thick blue) along with inner and outer bounding circles (thin red).
    class Problem1Canvas : public GridCanvas
    {
    public:
        Problem1Canvas();
        virtual ~Problem1Canvas();

        void display() override;
        void onMouseButton(int button, int state, int x, int y) override;
        void onMouseMotion(int x, int y) override;
        void onKeyboard(unsigned char key, int x, int y) override;

    private:
        void resetState();

        bool _isDragging;
        bool _hasFinalResult;
        Circle2D _activeCircleGrid;
        RasterizationResult _result;
    };
}

#endif // PROBLEM1_MY_CANVAS_H
