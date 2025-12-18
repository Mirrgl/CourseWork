#include "sim/Extinguishing.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace sim {

void ExtinguishingSystem::addExtinguisher(const FireExtinguisher& ext) {
    m_extinguishers.push_back(ext);
}

void ExtinguishingSystem::addSprinkler(const Sprinkler& sp) {
    m_sprinklers.push_back(sp);
}

void ExtinguishingSystem::removeExtinguisherAt(Vec2i pos) {
    m_extinguishers.erase(
        std::remove_if(m_extinguishers.begin(), m_extinguishers.end(),
            [pos](const FireExtinguisher& e) {
                return e.pos.x == pos.x && e.pos.y == pos.y;
            }),
        m_extinguishers.end()
    );
}

void ExtinguishingSystem::removeSprinklerAt(Vec2i pos) {
    m_sprinklers.erase(
        std::remove_if(m_sprinklers.begin(), m_sprinklers.end(),
            [pos](const Sprinkler& s) {
                return s.pos.x == pos.x && s.pos.y == pos.y;
            }),
        m_sprinklers.end()
    );
}

void ExtinguishingSystem::applyExtinguish(Vec2i center, float radius, float power, float dt) {
    const int w = m_grid.width();
    const int h = m_grid.height();
    const float r2 = radius * radius;

    if (!m_grid.inBounds(center.x, center.y))
        return;

    auto idx = [w](int x, int y) { return y * w + x; };

    std::vector<std::uint8_t> visited(static_cast<size_t>(w * h), 0);
    std::queue<Vec2i> q;

    visited[idx(center.x, center.y)] = 1;
    q.push(center);

    while (!q.empty()) {
        const Vec2i p = q.front();
        q.pop();

        // Тушим в текущей клетке (если там есть огонь)
        Cell& c = m_grid.at(p.x, p.y);
        if (c.fireIntensity > 0.0f) {
            const float reduction = power * dt;
            c.fireIntensity = std::max(0.0f, c.fireIntensity - reduction);
            if (c.fireIntensity < 2.0f) c.fireIntensity = 0.0f;
        }

        // Распространяемся только по проходимым клеткам и в пределах радиуса
        for (const Vec2i nb : m_grid.neighbors4(p.x, p.y)) {
            const int nx = nb.x;
            const int ny = nb.y;

            if (!m_grid.inBounds(nx, ny)) continue;

            const int id = idx(nx, ny);
            if (visited[id]) continue;

            const float dx = float(nx - center.x);
            const float dy = float(ny - center.y);
            if (dx * dx + dy * dy > r2) continue;

            // Стены/мебель полностью блокируют "распространение тушения"
            if (!m_grid.isWalkable(nx, ny)) continue;

            visited[id] = 1;
            q.push({nx, ny});
        }
    }
}

void ExtinguishingSystem::updateSprinklers(float dt) {
    for (auto& sp : m_sprinklers) {
        Cell& c = m_grid.at(sp.pos.x, sp.pos.y);

        // Активация по температуре/интенсивности огня в ячейке
        if (!sp.active && c.fireIntensity >= m_cfg.sprinklerTriggerTemp) {
            sp.active = true;
        }

        if (sp.active) {
            applyExtinguish(sp.pos, m_cfg.sprinklerRadius, m_cfg.sprinklerPower, dt);
        }
    }
}

void ExtinguishingSystem::clear() {
    m_extinguishers.clear();
    m_sprinklers.clear();
}

void ExtinguishingSystem::applyExtinguishingDirect(Vec2i center, float dt) {
    applyExtinguish(center, m_cfg.extinguisherRadius, m_cfg.extinguisherPower, dt);
}

}
