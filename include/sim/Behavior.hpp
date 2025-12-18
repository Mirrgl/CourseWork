#pragma once

#include <memory>
#include <vector>
#include <cmath>
#include "sim/Types.hpp"
#include "sim/Config.hpp"

namespace sim {

class Grid;
class Person;
class Pathfinder;

struct BehaviorContext {
    const Grid& grid;
    const Pathfinder& pf;
    const std::vector<Person>& allPeople;
    float dt;
};

class IBehavior {
public:
    virtual ~IBehavior() = default;

    virtual void update(Person& self, const BehaviorContext& ctx) = 0;
};

using BehaviorPtr = std::unique_ptr<IBehavior>;

class PanicBehavior : public IBehavior {
public:
    explicit PanicBehavior(const SimulationConfig& cfg) : m_cfg(cfg) {}
    void update(Person& self, const BehaviorContext& ctx) override;
private:
    const SimulationConfig& m_cfg;
};

class ExtinguishingSystem;

class HeroBehavior : public IBehavior {
public:
    explicit HeroBehavior(ExtinguishingSystem& extSys, const SimulationConfig& cfg)
        : m_extSys(extSys), m_cfg(cfg) {}

    void update(Person& self, const BehaviorContext& ctx) override;

private:
    ExtinguishingSystem& m_extSys;
    
    enum class Phase {
        ToExtinguisher,
        ToFire,
        Fighting,
        Evacuate
    };

    Phase m_phase{Phase::ToExtinguisher};
    bool  m_hasExtinguisher{false};
    float m_extinguisherCharge{0.0f};

    const SimulationConfig& m_cfg;

    Vec2i m_targetFire{-1, -1};
    bool  m_hasFireTarget{false};

    int m_retargetCounter{0};
    
    bool tryFindSafeExtinguisher(const Person& self, const Grid& grid);
    Vec2i m_candidateExtinguisher{-1, -1};

    std::vector<Vec2i> m_blockedFires;
    int m_failedAttempts{0};          

    bool m_retreating = false;
};

class HelperBehavior : public IBehavior {
public:
    explicit HelperBehavior(const SimulationConfig& cfg)
        : m_cfg(cfg) {}

    void update(Person& self, const BehaviorContext& ctx) override;

private:
    const SimulationConfig& m_cfg;
    
    int m_targetPersonId{-1};
    bool m_hasTarget{false};
    int m_retargetCounter{0};
};

}
