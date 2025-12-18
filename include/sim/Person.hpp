#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>

#include "sim/Types.hpp"
#include "sim/Behavior.hpp"
#include "sim/Config.hpp"

namespace sim {

class Grid;
class Pathfinder;

class Person {
public:
    Person(int id, Vec2i pos, BehaviorType behavior, const SimulationConfig& cfg);

    int id() const noexcept { return m_id; }
    Vec2i position() const noexcept { return m_pos; }
    PersonState state() const noexcept { return m_state; }
    BehaviorType behavior() const noexcept { return m_behavior; }

    float health() const noexcept { return m_health; }
    float oxygen() const noexcept { return m_oxygen; }

    float maxHealth() const { return m_cfg.get().maxHealth; }

    void setHelper(bool has) { m_hasHelper = has; }
    void setHelperId(int id) { m_helperId = id; }

    void applyFireDamage(float intensity, float dt);
    void applySmokeDamage(float density, float dt);

    void update(const Grid& grid, const Pathfinder& pf, float dt,
               const std::vector<Person>& allPeople);
    void moveTo(Vec2i newPos, const Grid& grid);

    void requestMove(Vec2i pos);
    std::optional<Vec2i> desiredMove() const;
    void clearDesiredMove();

    bool canMakeStep() const { return m_moveAccumulator >= m_moveDelay; }
    void consumeStep() { m_moveAccumulator = 0.0f; }

    void setBehavior(BehaviorPtr behavior) { m_behaviorImpl = std::move(behavior); }
    void evacuate() noexcept { m_state = PersonState::Evacuated; }

private:
    float getBaseSpeed() const;

    std::optional<Vec2i> m_desiredMove;

    int m_id{};
    Vec2i m_pos{};
    PersonState m_state{PersonState::Alive};
    BehaviorType m_behavior{BehaviorType::Panic};
    BehaviorPtr m_behaviorImpl{};

    float m_health{100.0f};
    float m_oxygen{100.0f};

    float m_speedCellsPerSec{1.0f};
    float m_moveAccumulator{0.0f};
    float m_moveDelay{0.0f};

    bool m_hasHelper{false};   
    int m_helperId{-1};        

    std::reference_wrapper<const SimulationConfig> m_cfg;
};

}