#ifndef GRID_MODEL_H
#define GRID_MODEL_H

#include "GeometryUtils.h"
#include <vector>

namespace Articulus
{
    //! Default logical dimensions for the 20 x 20 point grid.
    constexpr int kDefaultGridRows = 20;
    constexpr int kDefaultGridCols = 20;

    //! Logical representation of the 2D grid of selectable points.
    //! Stores only logical grid indices (row, col) and selection state,
    //! keeping grid state independent of canvas pixel dimensions.
    class GridModel
    {
    public:
        //! Construct a grid with all points initially unselected.
        explicit GridModel(int rows = kDefaultGridRows, int cols = kDefaultGridCols);

        //! Number of grid rows.
        int rows() const { return _rows; }

        //! Number of grid columns.
        int cols() const { return _cols; }

        //! Total number of grid points (rows * cols).
        int totalPoints() const { return _rows * _cols; }

        //! Check whether (row, col) lies within valid grid bounds.
        bool isValidIndex(int row, int col) const;

        //! Return true if the grid point at (row, col) is currently selected (blue).
        bool isSelected(int row, int col) const;

        //! Set selection state for grid point (row, col).
        void setSelected(int row, int col, bool selected);

        //! Toggle selection state for grid point (row, col) and return the new state.
        bool toggleSelected(int row, int col);

        //! Reset all grid points to unselected (gray).
        void clearSelection();

        //! Count the number of currently selected points.
        int selectedCount() const;

        //! Return logical coordinates (col, row) of all currently selected points.
        std::vector<Point2D> getSelectedGridPoints() const;

    private:
        int _rows;
        int _cols;
        std::vector<bool> _selected;
    };
}

#endif // GRID_MODEL_H
