#pragma once

#include <vector>
#include "sim/Types.hpp"
#include "sim/Grid.hpp"
#include "sim/Config.hpp"

namespace sim {

struct FireExtinguisher {
    Vec2i pos;
    float remainingCharge; // 0..100

    bool isDepleted() const noexcept { return remainingCharge <= 0.0f; }
};

struct Sprinkler {
    Vec2i pos;
    bool active{false};
};

class ExtinguishingSystem {
public:
    ExtinguishingSystem(Grid& grid, const SimulationConfig& cfg)
        : m_grid(grid)
        , m_cfg(cfg) {}

    void addExtinguisher(const FireExtinguisher& ext);
    void addSprinkler(const Sprinkler& sp);

    void applyExtinguishingDirect(Vec2i center, float dt);
    void updateSprinklers(float dt);

    const std::vector<FireExtinguisher>& extinguishers() const noexcept { return m_extinguishers; }
    const std::vector<Sprinkler>&        sprinklers()   const noexcept { return m_sprinklers; }

    void removeExtinguisherAt(Vec2i pos);
    void removeSprinklerAt(Vec2i pos);

    void clear();

private:
    Grid& m_grid;
    const SimulationConfig& m_cfg;

    std::vector<FireExtinguisher> m_extinguishers;
    std::vector<Sprinkler>        m_sprinklers;

    void applyExtinguish(Vec2i center, float radius, float power, float dt);
};

}
