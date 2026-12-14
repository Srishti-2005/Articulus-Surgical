#ifndef EXTRA_CREDIT_MY_CANVAS_H
#define EXTRA_CREDIT_MY_CANVAS_H

#include "../Common/GridCanvas.h"
#include "EllipseFitter.h"

namespace Articulus
{
    //! Interactive canvas for Extra Credit: Best-Fit Ellipse.
    //! Extends Problem 2: users toggle points between gray and blue,
    //! press 'G' to compute and render the best-fit rotated ellipse,
    //! and press 'C' to reset the grid.
    class ExtraCreditCanvas : public GridCanvas
    {
    public:
        ExtraCreditCanvas();
        virtual ~ExtraCreditCanvas();

        void display() override;
        void onMouseButton(int button, int state, int x, int y) override;
        void onKeyboard(unsigned char key, int x, int y) override;

    private:
        bool _hasFittedEllipse;
        EllipseFitResult _fitResult;
    };
}

#endif // EXTRA_CREDIT_MY_CANVAS_H
