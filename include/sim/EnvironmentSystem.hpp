#pragma once

#include "sim/FireSystem.hpp"
#include "sim/SmokeSystem.hpp"
#include "sim/Extinguishing.hpp"
#include "sim/Config.hpp"
#include "sim/Grid.hpp"

namespace sim {

class EnvironmentSystem {
public:
    EnvironmentSystem(Grid& grid, const SimulationConfig& cfg);

    void clear();          
    void update(float dt);

    FireSystem& fire() noexcept { return m_fire; }
    SmokeSystem& smoke() noexcept { return m_smoke; }
    ExtinguishingSystem& extinguishing() noexcept { return m_ext; }

    const FireSystem& fire() const noexcept { return m_fire; }
    const SmokeSystem& smoke() const noexcept { return m_smoke; }
    const ExtinguishingSystem& extinguishing() const noexcept { return m_ext; }

private:
    FireSystem m_fire;
    SmokeSystem m_smoke;
    ExtinguishingSystem m_ext;
};

}
