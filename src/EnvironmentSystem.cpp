#include "sim/EnvironmentSystem.hpp"

namespace sim {

EnvironmentSystem::EnvironmentSystem(Grid& grid, const SimulationConfig& cfg)
    : m_fire(grid, cfg)
    , m_smoke(grid, cfg)
    , m_ext(grid, cfg)
{}

void EnvironmentSystem::clear() {
    m_ext.clear();
}

void EnvironmentSystem::update(float dt) {
    m_fire.update(dt);
    m_smoke.update(dt);
    m_ext.updateSprinklers(dt);
}

}
