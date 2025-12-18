#include "sim/Person.hpp"
#include "sim/Grid.hpp"
#include "sim/Constants.hpp"

namespace sim {

Person::Person(int id, Vec2i pos, BehaviorType behavior, const SimulationConfig& cfg)
    : m_id(id)
    , m_pos(pos)
    , m_behavior(behavior)
    , m_cfg(cfg)
{
    const auto& c = m_cfg.get();

    switch (behavior) {
    case BehaviorType::Panic:
        m_speedCellsPerSec = c.panicSpeed;
        m_behaviorImpl = std::make_unique<PanicBehavior>(c);
        break;
    case BehaviorType::Hero:
        m_speedCellsPerSec = c.heroSpeed;
        break;
    case BehaviorType::Helper:
        m_speedCellsPerSec = c.helperSpeed;
        m_behaviorImpl = std::make_unique<HelperBehavior>(c);
        break;
    }
}

void Person::applyFireDamage(float intensity, float dt) {
    if (intensity <= 0.0f || m_state != PersonState::Alive) return;

    const auto& c = m_cfg.get();
    float damageRate = c.fireDamageRate;
    
    if (m_hasHelper) {
        damageRate *= (1.0f - c.helperBehavior.damageReduction);
    }

    float d = intensity * damageRate * dt;
    m_health -= d;
    if (m_health <= 0.0f) {
        m_health = 0.0f;
        m_state = PersonState::Dead;
    }
}

void Person::applySmokeDamage(float density, float dt) {
    if (density <= 0.0f || m_state != PersonState::Alive) return;
    
    const auto& c = m_cfg.get();
    float damageRate = c.smokeDamageRate;
    
    if (m_hasHelper) {
        damageRate *= (1.0f - c.helperBehavior.damageReduction);
    }
    
    float dO2 = density * damageRate * dt;
    m_oxygen -= dO2;
    if (m_oxygen <= 0.0f) {
        m_oxygen = 0.0f;
        m_state = PersonState::Dead;
    }
}

void Person::update(const Grid& grid, const Pathfinder& pf, float dt, 
                   const std::vector<Person>& allPeople) {
    if (m_state != PersonState::Alive) return;
    
    const Cell& cell = grid.at(m_pos.x, m_pos.y);
    applyFireDamage(cell.fireIntensity, dt);
    applySmokeDamage(cell.smokeDensity, dt);
    
    if (m_state != PersonState::Alive) return;
    
    m_moveAccumulator += dt;
    
    if (m_behaviorImpl) {
        BehaviorContext ctx{grid, pf, allPeople, dt};
        m_behaviorImpl->update(*this, ctx);
    }
}


void Person::moveTo(Vec2i newPos, const Grid& grid) {
    int dx = std::abs(newPos.x - m_pos.x);
    int dy = std::abs(newPos.y - m_pos.y);
    if (dx > 1 || dy > 1 || (dx == 0 && dy == 0)) return;
    if (!canMakeStep()) return;
    if (!grid.inBounds(newPos.x, newPos.y) || !grid.isWalkable(newPos.x, newPos.y)) return;

    bool isDiagonal = (dx == 1 && dy == 1);
    float speed = getBaseSpeed();

    if (grid.inBounds(m_pos.x, m_pos.y)) {
        const Cell& currentCell = grid.at(m_pos.x, m_pos.y);
        
        if (currentCell.smokeDensity > m_cfg.get().smokeThresholds.moderate) {
            float smokeFactor = 1.0f - (currentCell.smokeDensity / m_cfg.get().smokeSpeedPenaltyDivisor);
            smokeFactor = std::max(m_cfg.get().smokeMinSpeedFactor, smokeFactor);
            speed *= smokeFactor;
        }

        if (currentCell.fireIntensity > m_cfg.get().fireThresholds.weak) {
            float fireFactor = 1.0f - (currentCell.fireIntensity / m_cfg.get().fireSpeedPenaltyDivisor);
            fireFactor = std::max(m_cfg.get().fireMinSpeedFactor, fireFactor);
            speed *= fireFactor;
        }
    }

    if (grid.inBounds(newPos.x, newPos.y)) {
        const Cell& targetCell = grid.at(newPos.x, newPos.y);
        
        if (targetCell.smokeDensity > m_cfg.get().smokeThresholds.moderate) {
            float smokeFactor = 1.0f - (targetCell.smokeDensity / m_cfg.get().smokeSpeedPenaltyDivisor);
            smokeFactor = std::max(m_cfg.get().smokeMinSpeedFactor, smokeFactor);
            speed *= smokeFactor;
        }

        if (targetCell.fireIntensity > m_cfg.get().fireThresholds.weak) {
            float fireFactor = 1.0f - (targetCell.fireIntensity / m_cfg.get().fireSpeedPenaltyDivisor);
            fireFactor = std::max(m_cfg.get().fireMinSpeedFactor, fireFactor);
            speed *= fireFactor;
        }
    }

    speed = std::max( Physics::MIN_SPEED_MULTIPLIER, speed);
    float distance = isDiagonal ? Physics::DIAGONAL_DISTANCE : 1.0f;
    m_moveDelay = distance / speed;
    m_pos = newPos;
    consumeStep();
}

float Person::getBaseSpeed() const {
    const auto& c = m_cfg.get();

    float speed = 1.0f;
    switch (m_behavior) {
    case BehaviorType::Panic: {
        speed = c.panicSpeed;
        if (m_hasHelper) {
                speed = c.helperSpeed;
        }
        break;
    }
    case BehaviorType::Hero:     speed = c.heroSpeed; break;
    case BehaviorType::Helper:   speed = c.helperSpeed; break;
    }

    float healthFactor = 0.5f + (m_health / 200.0f);
    speed *= healthFactor;
    return speed;
}

void Person::requestMove(Vec2i pos) {
    m_desiredMove = pos;
}

std::optional<Vec2i> Person::desiredMove() const {
    return m_desiredMove;
}

void Person::clearDesiredMove() {
    m_desiredMove.reset();
}

}
