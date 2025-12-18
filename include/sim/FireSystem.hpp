#pragma once

#include "sim/Grid.hpp"
#include "sim/Config.hpp"

namespace sim {

class FireSystem {
public:
    FireSystem(Grid& grid, const SimulationConfig& cfg)
        : m_grid(grid), m_cfg(cfg) {}

    void igniteCell(int x, int y, float intensity);
    void update(float dt);

private:
    Grid& m_grid;
    const SimulationConfig& m_cfg;
};

}
