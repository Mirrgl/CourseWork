#include "sim/Behavior.hpp"
#include "sim/Person.hpp"
#include "sim/Grid.hpp"
#include "sim/Pathfinder.hpp"
#include "sim/Extinguishing.hpp"
#include "sim/Constants.hpp"
#include <random>


namespace sim {

static bool isOccupiedByOther(
    const std::vector<Person>& people,
    Vec2i pos,
    int selfId
) {
    for (const auto& p : people) {
        if (p.id() == selfId) continue;
        if (p.state() != PersonState::Alive) continue;
        if (p.position().x == pos.x && p.position().y == pos.y)
            return true;
    }
    return false;
}

void PanicBehavior::update(Person& self, const BehaviorContext& ctx) {
    if (self.state() != PersonState::Alive) return;
    
    Vec2i pos = self.position();
     const Grid& grid = ctx.grid;
     const Pathfinder& pf = ctx.pf;

    if (grid.at(pos.x, pos.y).type == CellType::Exit) {
         self.evacuate();
         return;
    }

    if (!self.canMakeStep()) return;

    auto pathOpt = pf.findPathToNearestExit(pos);
    if (!pathOpt || pathOpt->size() < 2) return;
     
    Vec2i next = (*pathOpt)[1];

    if (isOccupiedByOther(ctx.allPeople, next, self.id())) return;
    self.requestMove(next);
}

void HeroBehavior::update(Person& self, const BehaviorContext& ctx) {
    Vec2i pos = self.position();
    const Grid& grid = ctx.grid;
    const Pathfinder& pf = ctx.pf;
    float dt = ctx.dt;

    if (!m_retreating) {
        const float hp = self.health();
        const float maxHp = self.maxHealth();
        if (maxHp > 0.0f && hp <= 0.5f * maxHp) {
            m_retreating = true;
        }
    }

    const Cell& cur = grid.at(pos.x, pos.y);
    if (cur.fireIntensity > m_cfg.fireThresholds.strong ||
        cur.smokeDensity  > m_cfg.smokeThresholds.extreme) {
        m_retreating = true;
    }

    if (m_retreating) {
        Vec2i pos = self.position();

        if (grid.at(pos.x, pos.y).type == CellType::Exit) {
            self.evacuate();
            return;
        }

        if (!self.canMakeStep()) return;

        auto pathOpt = pf.findPathToNearestExit(pos);
        if (!pathOpt || pathOpt->size() < 2) {
            m_failedAttempts++;
            if (m_failedAttempts >= 30) {
                m_phase = Phase::Evacuate;
                PanicBehavior asPanic(m_cfg);
                asPanic.update(self, ctx);
                m_failedAttempts = 0;
            }
            return;
        }

        Vec2i next = (*pathOpt)[1];
        self.requestMove(next);

        m_failedAttempts = 0;
        return;
    }

    if (m_phase == Phase::Evacuate) {
        PanicBehavior asPanic(m_cfg);
        asPanic.update(self, ctx);
        return;
    }

    if (m_phase == Phase::ToExtinguisher && !m_hasExtinguisher) {
        Vec2i targetExt{-1, -1};
        
        if (m_candidateExtinguisher.x != -1 && m_candidateExtinguisher.y != -1) {
            targetExt = m_candidateExtinguisher;
            
            bool stillExists = false;
            for (const auto& ext : m_extSys.extinguishers()) {
                if (ext.pos.x == targetExt.x && ext.pos.y == targetExt.y && !ext.isDepleted()) {
                    stillExists = true;
                    break;
                }
            }
            
            if (!stillExists) {
                m_candidateExtinguisher = Vec2i{-1, -1};
                targetExt = Vec2i{-1, -1};
            }
        }
        
        if (targetExt.x == -1) {
            const auto& exts = m_extSys.extinguishers();
            int bestIdx = -1;
            int bestDist = 1e9;
            
            for (std::size_t i = 0; i < exts.size(); ++i) {
                if (exts[i].isDepleted()) continue;
                int d = std::abs(exts[i].pos.x - pos.x) + std::abs(exts[i].pos.y - pos.y);
                if (d < bestDist) {
                    bestDist = d;
                    bestIdx = static_cast<int>(i);
                }
            }
            
            if (bestIdx < 0) {
                m_phase = Phase::Evacuate;
                return;
            }
            
            targetExt = exts[bestIdx].pos;
        }
        
        if (pos.x == targetExt.x && pos.y == targetExt.y) {
            for (const auto& ext : m_extSys.extinguishers()) {
                if (ext.pos.x == targetExt.x && ext.pos.y == targetExt.y) {
                    m_extinguisherCharge = ext.remainingCharge;
                    break;
                }
            }
            
            m_extSys.removeExtinguisherAt(targetExt);
            m_hasExtinguisher = true;
            m_candidateExtinguisher = Vec2i{-1, -1};
            m_phase = Phase::ToFire;
        } else {
            auto pathOpt = pf.findPath(pos, targetExt);
            if (!pathOpt || pathOpt->size() < 2) {
                m_phase = Phase::ToFire;
            } else {
                if (!self.canMakeStep()) {
                    return;
                }
                Vec2i next = (*pathOpt)[1];
                if (!isOccupiedByOther(ctx.allPeople, next, self.id())) {
                    self.requestMove(next);
                }
                return;
            }
        }
    }

    if (m_phase == Phase::ToFire) {
        float closestDistance = 1e9f;
        Vec2i bestFire{-1, -1};
        m_retargetCounter++;
        
        if (m_retargetCounter >= m_cfg.getHeroRetargetFrames()) {
            m_retargetCounter = 0;
            m_hasFireTarget = false;
        }
        
        if (!m_hasFireTarget) {
            
            if (m_failedAttempts > m_cfg.heroBehavior.blockedFiresResetThreshold) {
                m_blockedFires.clear();
                m_failedAttempts = 0;
            }
            
            const int radius = m_cfg.heroBehavior.searchRadius;

            for (int dy = -radius; dy <= radius; ++dy) {
                for (int dx = -radius; dx <= radius; ++dx) {
                    int x = pos.x + dx;
                    int y = pos.y + dy;
                    if (!grid.inBounds(x, y)) continue;
                    
                    const Cell& c = grid.at(x, y);
                    if (c.fireIntensity > m_cfg.fireThresholds.moderate) {
                        Vec2i firePos{x, y};
                        
                        bool isBlocked = false;
                        for (const auto& blocked : m_blockedFires) {
                            if (blocked.x == firePos.x && blocked.y == firePos.y) {
                                isBlocked = true;
                                break;
                            }
                        }
                        if (isBlocked) continue;
                        
                        float dist = std::abs(dx) + std::abs(dy);
                        if (dist < closestDistance) {
                            closestDistance = dist;
                            bestFire = firePos;
                        }
                    }
                }
            }
            
            if (bestFire.x == -1) {
                m_phase = Phase::Evacuate;
                PanicBehavior asPanic(m_cfg);
                asPanic.update(self, ctx);
                return;
            }
            
            const Cell& targetCell = grid.at(bestFire.x, bestFire.y);
            if (targetCell.fireIntensity > m_cfg.fireThresholds.deadly) {
                m_phase = Phase::Evacuate;
                PanicBehavior asPanic(m_cfg);
                asPanic.update(self, ctx);
                return;
            }
            
            m_targetFire = bestFire;
            m_hasFireTarget = true;
        }
    }

    if (m_phase == Phase::ToFire && m_hasFireTarget) {
        
        int dx = m_targetFire.x - pos.x;
        int dy = m_targetFire.y - pos.y;
        float distance = std::sqrt(dx*dx + dy*dy);
                
        if (distance <= m_cfg.heroBehavior.workingRange - m_cfg.heroBehavior.workingRangeTolerance) {
            m_phase = Phase::Fighting;
            m_failedAttempts = 0;
            return;
        }
        
        if (!grid.inBounds(m_targetFire.x, m_targetFire.y)) {
            m_hasFireTarget = false;
            m_targetFire = Vec2i{-1, -1};
            m_retargetCounter = m_cfg.getHeroRetargetFrames();
            return;
        }
        
        const Cell& targetCell = grid.at(m_targetFire.x, m_targetFire.y);
        if (targetCell.fireIntensity < m_cfg.fireThresholds.weak) {
            m_hasFireTarget = false;
            m_targetFire = Vec2i{-1, -1};
            m_retargetCounter = m_cfg.getHeroRetargetFrames();
            return;
        }
        
        Vec2i targetPos = m_targetFire;
        bool foundSafeTarget = false;
        float bestDist = 1e9f;
        
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                if (dx == 0 && dy == 0) continue;
                
                int nx = m_targetFire.x + dx;
                int ny = m_targetFire.y + dy;
                
                if (!grid.inBounds(nx, ny)) continue;
                if (!grid.isWalkable(nx, ny)) continue;
                
                const Cell& c = grid.at(nx, ny);
                if (c.fireIntensity > m_cfg.fireThresholds.strong || c.smokeDensity > m_cfg.smokeThresholds.extreme) continue;
                
                int distX = nx - pos.x;
                int distY = ny - pos.y;
                float dist = std::sqrt(distX*distX + distY*distY);
                
                if (dist < bestDist) {
                    bestDist = dist;
                    targetPos = Vec2i{nx, ny};
                    foundSafeTarget = true;
                }
            }
        }
        
        if (!foundSafeTarget) {
            m_blockedFires.push_back(m_targetFire);
            m_failedAttempts++;
            
            m_hasFireTarget = false;
            m_targetFire = Vec2i{-1, -1};
            m_retargetCounter = m_cfg.getHeroRetargetFrames();
            return;
        }
                
        auto pathOpt = pf.findPath(pos, targetPos);
        if (!pathOpt || pathOpt->size() < 2) {
            m_blockedFires.push_back(m_targetFire);
            m_failedAttempts++;
            if (m_failedAttempts >= 10) {
                m_retreating = true;
                m_failedAttempts = 0;
            }
            
            m_hasFireTarget = false;
            m_targetFire = Vec2i{-1, -1};
            m_retargetCounter = m_cfg.getHeroRetargetFrames();
            return;
        }
        
        if (!self.canMakeStep()) {
            return;
        }
        
        Vec2i next = (*pathOpt)[1];
        if (!isOccupiedByOther(ctx.allPeople, next, self.id())) {
            self.requestMove(next);
        }
        m_failedAttempts = 0;
        return;
    }

    if (m_phase == Phase::Fighting) {

        Vec2i currentPos = self.position();
        
        if (!m_hasFireTarget || !grid.inBounds(m_targetFire.x, m_targetFire.y)) {
            m_hasFireTarget = false;
            m_phase = Phase::ToFire;
            return;
        }
        
        const Cell& targetCell = grid.at(m_targetFire.x, m_targetFire.y);
        
        int dx = m_targetFire.x - currentPos.x;
        int dy = m_targetFire.y - currentPos.y;
        float distance = std::sqrt(dx*dx + dy*dy);
        
        if (distance > m_cfg.heroBehavior.workingRange + m_cfg.heroBehavior.workingRangeTolerance) {
            m_phase = Phase::ToFire;
            return;
        }
        
        if (targetCell.fireIntensity > m_cfg.fireThresholds.weak) {
            if (m_hasExtinguisher && m_extinguisherCharge > 0.0f) {
                m_extSys.applyExtinguishingDirect(m_targetFire, dt);
                m_extinguisherCharge -= m_cfg.heroBehavior.extinguisherChargeRate * dt;
                
                if (m_extinguisherCharge <= 0.0f) {
                    m_hasExtinguisher = false;
                    
                    if (tryFindSafeExtinguisher(self, grid)) {
                        m_phase = Phase::ToExtinguisher;
                        m_hasFireTarget = false;
                    } else {
                        m_phase = Phase::Evacuate;
                        PanicBehavior asPanic(m_cfg);
                        asPanic.update(self, ctx);
                    }
                    return;
                }
            } else {
                m_phase = Phase::Evacuate;
                PanicBehavior asPanic(m_cfg);
                asPanic.update(self, ctx);
            }
            return;
        } else {
            m_hasFireTarget = false;
            m_targetFire = Vec2i{-1, -1};
            m_phase = Phase::ToFire;
        }
    }
}

void HelperBehavior::update(Person& self, const BehaviorContext& ctx) {
    Vec2i pos = self.position();
    const Grid& grid = ctx.grid;
    const Pathfinder& pf = ctx.pf;
    const std::vector<Person>& allPeople = ctx.allPeople;
        
    m_retargetCounter++;
    
    if (m_retargetCounter >= m_cfg.getHelperRetargetFrames() || !m_hasTarget) {
        m_retargetCounter = 0;
        m_hasTarget = false;
        
        float bestScore = -1e9f;
        int bestPersonId = -1;
        
        for (const auto& person : allPeople) {
            if (person.id() == self.id()) continue;
            if (person.state() != PersonState::Alive) continue;
            if (person.behavior() != BehaviorType::Panic) continue;
            
            Vec2i personPos = person.position();
            if (!grid.inBounds(personPos.x, personPos.y)) continue;
            
            const Cell& c = grid.at(personPos.x, personPos.y);
            
            float dangerScore = 0.0f;
            
            if (c.fireIntensity >= m_cfg.fireThresholds.weak && c.fireIntensity <= m_cfg.fireThresholds.extreme) {
                dangerScore = m_cfg.helperBehavior.priorities.inFire;
            }
            else if (c.fireIntensity > m_cfg.fireThresholds.extreme) {
                dangerScore = m_cfg.helperBehavior.priorities.lowDanger;
            }
            else {
                float nearbyFire = 0.0f;
                float nearbySmoke = 0.0f;
                
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx == 0 && dy == 0) continue;
                        
                        int nx = personPos.x + dx;
                        int ny = personPos.y + dy;
                        if (!grid.inBounds(nx, ny)) continue;
                        
                        const Cell& nc = grid.at(nx, ny);
                        nearbyFire = std::max(nearbyFire, nc.fireIntensity);
                        nearbySmoke = std::max(nearbySmoke, nc.smokeDensity);
                    }
                }
                
                if (nearbyFire > m_cfg.fireThresholds.strong) {
                    dangerScore = m_cfg.helperBehavior.priorities.nearStrongFire;
                }
                else if (nearbyFire > m_cfg.fireThresholds.moderate) {
                    dangerScore = m_cfg.helperBehavior.priorities.nearFire;
                }
                else if (c.smokeDensity > m_cfg.smokeThresholds.heavy || nearbySmoke > m_cfg.smokeThresholds.extreme) {
                    dangerScore = m_cfg.helperBehavior.priorities.inSmoke;
                }
            }
            
            if (dangerScore < m_cfg.helperBehavior.priorities.lowDanger) continue;
            
            int dx = personPos.x - pos.x;
            int dy = personPos.y - pos.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            
            float distPenalty = (dangerScore >= m_cfg.helperBehavior.priorities.inFire) ? dist * m_cfg.helperBehavior.distancePenaltyCritical : dist * m_cfg.helperBehavior.distancePenaltyNormal;
            float score = dangerScore - distPenalty;
            
            if (score > bestScore) {
                bestScore = score;
                bestPersonId = person.id();
            }
        }
        
        if (bestPersonId != -1) {
            m_targetPersonId = bestPersonId;
            m_hasTarget = true;
        } else {
            m_hasTarget = false;
        }
    }    
    
    if (m_hasTarget) {
        const Person* targetPerson = nullptr;
        for (const auto& person : allPeople) {
            if (person.id() == m_targetPersonId) {
                targetPerson = &person;
                break;
            }
        }
        
        if (!targetPerson || targetPerson->state() != PersonState::Alive) {
            m_hasTarget = false;
            return;
        }
        
        Vec2i targetPos = targetPerson->position();
        int dx = targetPos.x - pos.x;
        int dy = targetPos.y - pos.y;
        float dist = std::sqrt(dx*dx + dy*dy);
                
        if (dist >= m_cfg.helperBehavior.assistDistanceMin && dist <= m_cfg.helperBehavior.assistDistanceMax) {
            return;
        }
        
        if (dist < m_cfg.helperBehavior.tooCloseThreshold) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    
                    int nx = pos.x + dx;
                    int ny = pos.y + dy;
                    if (!grid.inBounds(nx, ny)) continue;
                    if (!grid.isWalkable(nx, ny)) continue;
                    
                    Vec2i newPos{nx, ny};
                    int ndx = newPos.x - targetPos.x;
                    int ndy = newPos.y - targetPos.y;
                    if (std::abs(ndx) + std::abs(ndy) == 1) {
                        if (self.canMakeStep()) {
                            if (!isOccupiedByOther(ctx.allPeople, newPos, self.id())) {
                                self.moveTo(newPos, grid);
                            }
                        }
                        return;
                    }
                }
            }
            return;
        }
        
        if (dist > m_cfg.helperBehavior.assistDistanceMax) {
            Vec2i bestAdjacentPos{-1, -1};
            float bestAdjDist = 1e9f;
            
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    
                    int nx = targetPos.x + dx;
                    int ny = targetPos.y + dy;
                    if (!grid.inBounds(nx, ny)) continue;
                    if (!grid.isWalkable(nx, ny)) continue;
                    
                    const Cell& nc = grid.at(nx, ny);
                    if (nc.fireIntensity > m_cfg.fireThresholds.extreme) continue;
                    
                    int ddx = nx - pos.x;
                    int ddy = ny - pos.y;
                    float adjDist = std::sqrt(ddx*ddx + ddy*ddy);
                    
                    if (adjDist < bestAdjDist) {
                        bestAdjDist = adjDist;
                        bestAdjacentPos = Vec2i{nx, ny};
                    }
                }
            }
            
            if (bestAdjacentPos.x != -1) {
                auto pathOpt = pf.findPath(pos, bestAdjacentPos);
                if (pathOpt && pathOpt->size() >= 2) {
                    if (self.canMakeStep()) {
                        self.moveTo((*pathOpt)[1], grid);
                    }
                    return;
                }
            }
            
            auto pathOpt = pf.findPath(pos, targetPos);
            if (pathOpt && pathOpt->size() >= 2) {
                if (self.canMakeStep()) {
                    Vec2i next = (*pathOpt)[1];
                    if (!isOccupiedByOther(ctx.allPeople, next, self.id())) {
                        self.requestMove(next);
                    }
                }
            }
            return;
        }
    }
    
    PanicBehavior evacuate(m_cfg);
    evacuate.update(self, ctx);
}

bool HeroBehavior::tryFindSafeExtinguisher(const Person& self, const Grid& grid) {
    const auto& exts = m_extSys.extinguishers();
    Vec2i pos = self.position();
    
    int bestIdx = -1;
    float bestScore = -1e9f;
    
    for (std::size_t i = 0; i < exts.size(); ++i) {
        if (exts[i].isDepleted()) continue;
        
        Vec2i extPos = exts[i].pos;
        
        if (!grid.inBounds(extPos.x, extPos.y)) continue;
        const Cell& extCell = grid.at(extPos.x, extPos.y);
        if (extCell.fireIntensity > 5.0f) {
            continue;
        }
        
        int dist = std::abs(extPos.x - pos.x) + std::abs(extPos.y - pos.y);
        
        float dangerScore = 0.0f;
        const int checkRadius = 3;
        for (int dy = -checkRadius; dy <= checkRadius; ++dy) {
            for (int dx = -checkRadius; dx <= checkRadius; ++dx) {
                int cx = extPos.x + dx;
                int cy = extPos.y + dy;
                if (!grid.inBounds(cx, cy)) continue;
                
                const Cell& c = grid.at(cx, cy);
                dangerScore += c.fireIntensity * 0.1f;
                dangerScore += c.smokeDensity * 0.05f;
            }
        }
        
        float healthMargin = self.health() - (dist * 2.0f + dangerScore);
        
        if (healthMargin < 20.0f) {
            continue;
        }
        
        float score = healthMargin - dist * 5.0f;
        
        if (score > bestScore) {
            bestScore = score;
            bestIdx = static_cast<int>(i);
        }
    }
    
    if (bestIdx >= 0) {
        m_candidateExtinguisher = exts[bestIdx].pos;
        return true;
    }
    
    return false;
}

}
