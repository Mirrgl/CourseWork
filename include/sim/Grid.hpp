#pragma once

#include <vector>
#include <queue>
#include "sim/Types.hpp"

namespace sim {

struct Cell {
    CellType type{CellType::Empty};
    float fireIntensity{0.0f};   // 0..100
    float smokeDensity{0.0f};    // 0..100
};

class Grid {
public:
    Grid(int width, int height);

    int width()  const noexcept { return m_width; }
    int height() const noexcept { return m_height; }

    bool inBounds(int x, int y) const noexcept;

    Cell& at(int x, int y);
    const Cell& at(int x, int y) const;

    std::vector<Vec2i> neighbors4(int x, int y) const;
    std::vector<Vec2i> neighbors8(int x, int y) const;

    void setCellType(int x, int y, CellType type);
    CellType cellType(int x, int y) const;

    bool isWalkable(int x, int y) const;

private:
    int m_width;
    int m_height;
    std::vector<Cell> m_cells;

    int index(int x, int y) const noexcept { return y * m_width + x; }
};

}
