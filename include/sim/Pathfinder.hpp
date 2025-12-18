#pragma once

#include <vector>
#include <optional>
#include <unordered_map>

#include "sim/Grid.hpp"
#include "sim/Config.hpp"

namespace sim {

class Pathfinder {
public:
    explicit Pathfinder(const Grid& grid, const SimulationConfig& cfg)
        : m_grid(grid), m_cfg(cfg) {}

    std::optional<std::vector<Vec2i>> findPathToNearestExit(Vec2i start) const;
    std::optional<std::vector<Vec2i>> findPath(Vec2i start, Vec2i target) const;

private:
    const Grid& m_grid;
    const SimulationConfig& m_cfg;
    
    float getCellCost(int x, int y) const;
    bool isCellPassable(int x, int y) const;
};

}
