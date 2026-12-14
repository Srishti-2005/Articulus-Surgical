#ifndef GRID_CANVAS_H
#define GRID_CANVAS_H

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include <string>

namespace Articulus
{
    //! Shared base canvas managing the 20x20 logical GridModel, CoordinateMapper,
    //! grid rendering, resize synchronization, and common status/exit handling.
    class GridCanvas : public Canvas
    {
    public:
        explicit GridCanvas(int rows = kDefaultGridRows, int cols = kDefaultGridCols);
        virtual ~GridCanvas();

        void onResize(GLuint width, GLuint height) override;
        void onKeyboard(unsigned char key, int x, int y) override;

    protected:
        //! Render all grid points using gray for unselected and blue for selected points.
        void renderGridPoints();

        //! Render the bottom status bar text.
        void renderStatusText(const std::string& text, bool isError = false);

        GridModel _grid;
        CoordinateMapper _mapper;
        std::string _statusMessage;
        bool _statusIsError;
    };
}

#endif // GRID_CANVAS_H
