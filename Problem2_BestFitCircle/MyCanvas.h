#ifndef PROBLEM2_MY_CANVAS_H
#define PROBLEM2_MY_CANVAS_H

#include "../Common/GridCanvas.h"
#include "CircleFitter.h"

namespace Articulus
{
    //! Interactive canvas for Problem 2: Best-Fit Circle.
    //! Users click grid points to toggle them between gray and blue,
    //! press 'G' to compute and draw the least-squares best-fit circle,
    //! and press 'C' to reset the grid.
    class Problem2Canvas : public GridCanvas
    {
    public:
        Problem2Canvas();
        virtual ~Problem2Canvas();

        void display() override;
        void onMouseButton(int button, int state, int x, int y) override;
        void onKeyboard(unsigned char key, int x, int y) override;

    private:
        bool _hasFittedCircle;
        CircleFitResult _fitResult;
    };
}

#endif // PROBLEM2_MY_CANVAS_H
