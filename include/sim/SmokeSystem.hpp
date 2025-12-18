#pragma once

#include "sim/Grid.hpp"
#include "sim/Config.hpp"

namespace sim {

class SmokeSystem {
public:
    SmokeSystem(Grid& grid, const SimulationConfig& cfg)
        : m_grid(grid), m_cfg(cfg) {}

    void update(float dt);

private:
    Grid& m_grid;
    const SimulationConfig& m_cfg;
};

}
