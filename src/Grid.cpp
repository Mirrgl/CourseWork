#include "sim/Grid.hpp"
#include <stdexcept>
#include <cstdlib>

namespace sim {

Grid::Grid(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_cells(static_cast<std::size_t>(width * height))
{
}

bool Grid::inBounds(int x, int y) const noexcept {
    return x >= 0 && x < m_width && y >= 0 && y < m_height;
}

Cell& Grid::at(int x, int y)
{
    if (!inBounds(x, y)) throw std::out_of_range("Grid::at out of range");
    return m_cells[static_cast<std::size_t>(index(x, y))];
}

const Cell& Grid::at(int x, int y) const
{
    if (!inBounds(x, y)) throw std::out_of_range("Grid::at out of range");
    return m_cells[static_cast<std::size_t>(index(x, y))];
}

std::vector<Vec2i> Grid::neighbors4(int x, int y) const {
    std::vector<Vec2i> result;
    result.reserve(4);

    const Vec2i dirs[4]{{1,0},{-1,0},{0,1},{0,-1}};
    for (const auto& d : dirs) {
        int nx = x + d.x;
        int ny = y + d.y;
        if (inBounds(nx, ny)) {
            result.push_back({nx, ny});
        }
    }
    return result;
}

std::vector<Vec2i> Grid::neighbors8(int x, int y) const {
    std::vector<Vec2i> result;
    result.reserve(8);
    
    // 8 направлений: 4 прямых + 4 диагональных
    const int dx[8] = {-1, 1,  0, 0, -1, -1,  1,  1};
    const int dy[8] = { 0, 0, -1, 1, -1,  1, -1,  1};
    
    for (int i = 0; i < 8; ++i) {
        int nx = x + dx[i];
        int ny = y + dy[i];
        
        if (!inBounds(nx, ny)) continue;
        if (!isWalkable(nx, ny)) continue;
        
        // Для диагонального движения (i >= 4) проверяем что нет стен по бокам
        if (i >= 4) {
            // Диагональное движение возможно только если обе соседние клетки проходимы
            int checkX1 = x + dx[i];
            int checkY1 = y;
            int checkX2 = x;
            int checkY2 = y + dy[i];
            
            // Если хотя бы одна из соседних клеток непроходима - диагональ заблокирована
            if (!isWalkable(checkX1, checkY1) || !isWalkable(checkX2, checkY2)) {
                continue;
            }
        }
        
        result.push_back(Vec2i{nx, ny});
    }
    
    return result;
}

void Grid::setCellType(int x, int y, CellType type) {
    at(x, y).type = type;
}

CellType Grid::cellType(int x, int y) const {
    return at(x, y).type;
}

bool Grid::isWalkable(int x, int y) const {
    if (!inBounds(x, y)) return false;
    CellType t = at(x, y).type;
    return t != CellType::Wall && t != CellType::Furniture;
}

}