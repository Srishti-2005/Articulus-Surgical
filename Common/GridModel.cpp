#include "GridModel.h"

#include <algorithm>

namespace Articulus
{
    GridModel::GridModel(int rows, int cols)
        : _rows((std::max)(1, rows))
        , _cols((std::max)(1, cols))
        , _selected(static_cast<std::size_t>(_rows) * static_cast<std::size_t>(_cols), false)
    {
    }

    bool GridModel::isValidIndex(int row, int col) const
    {
        return row >= 0 && row < _rows && col >= 0 && col < _cols;
    }

    bool GridModel::isSelected(int row, int col) const
    {
        if (!isValidIndex(row, col)) {
            return false;
        }
        return _selected[static_cast<std::size_t>(row) * static_cast<std::size_t>(_cols) + static_cast<std::size_t>(col)];
    }

    void GridModel::setSelected(int row, int col, bool selected)
    {
        if (!isValidIndex(row, col)) {
            return;
        }
        _selected[static_cast<std::size_t>(row) * static_cast<std::size_t>(_cols) + static_cast<std::size_t>(col)] = selected;
    }

    bool GridModel::toggleSelected(int row, int col)
    {
        if (!isValidIndex(row, col)) {
            return false;
        }
        const std::size_t idx = static_cast<std::size_t>(row) * static_cast<std::size_t>(_cols) + static_cast<std::size_t>(col);
        _selected[idx] = !_selected[idx];
        return _selected[idx];
    }

    void GridModel::clearSelection()
    {
        std::fill(_selected.begin(), _selected.end(), false);
    }

    int GridModel::selectedCount() const
    {
        int count = 0;
        for (bool flag : _selected) {
            if (flag) {
                ++count;
            }
        }
        return count;
    }

    std::vector<Point2D> GridModel::getSelectedGridPoints() const
    {
        std::vector<Point2D> result;
        for (int r = 0; r < _rows; ++r) {
            for (int c = 0; c < _cols; ++c) {
                if (isSelected(r, c)) {
                    result.push_back({ static_cast<double>(c), static_cast<double>(r) });
                }
            }
        }
        return result;
    }
}
