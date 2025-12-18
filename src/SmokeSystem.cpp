#include "sim/SmokeSystem.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace sim {

namespace {

inline bool blocksSmoke(CellType t) {
    return t == CellType::Wall || t == CellType::Furniture;
}

bool hasFireWithinRadiusManhattan(const Grid& grid, int x, int y, int radius, float burningThreshold) {
    const int w = grid.width();
    const int h = grid.height();

    const int minX = std::max(0, x - radius);
    const int maxX = std::min(w - 1, x + radius);
    const int minY = std::max(0, y - radius);
    const int maxY = std::min(h - 1, y + radius);

    for (int yy = minY; yy <= maxY; ++yy) {
        const int dy = std::abs(yy - y);
        for (int xx = minX; xx <= maxX; ++xx) {
            const int dx = std::abs(xx - x);
            if (dx + dy > radius) continue;

            const Cell& c = grid.at(xx, yy);
            if (blocksSmoke(c.type)) continue;

            if (c.fireIntensity > burningThreshold) return true;
        }
    }
    return false;
}

}

void SmokeSystem::update(float dt) {
    if (dt <= 0.0f) return;

    const int w = m_grid.width();
    const int h = m_grid.height();

    const float SMOKE_MAX = m_cfg.smokeMax;
    const float smokeGenK = m_cfg.smokeGenerationRate;
    const float EPS = m_cfg.smokeOverflowEps;
    const int dissipationRadius = m_cfg.smokeDissipationRadius;
    const float clearThreshold = m_cfg.smokeClearThreshold;
    const float burningThreshold = m_cfg.smokeBurningThreshold;

    auto idx = [w](int x, int y) -> std::size_t {
        return static_cast<std::size_t>(y * w + x);
    };

    // 1) Считываем поле дыма + добавляем генерацию от огня
    std::vector<float> smoke(static_cast<std::size_t>(w * h), 0.0f);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Cell& c = m_grid.at(x, y);

            if (blocksSmoke(c.type)) {
                smoke[idx(x, y)] = 0.0f;
                continue;
            }

            float s = c.smokeDensity;
            if (c.fireIntensity > burningThreshold) {
                s += c.fireIntensity * smokeGenK * dt;
            }

            smoke[idx(x, y)] = s;
        }
    }

    // 2) Перелив: если клетка переполнена, избыток уходит в соседа с минимальным дымом.
    std::queue<Vec2i> q;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (smoke[idx(x, y)] > SMOKE_MAX + EPS) {
                q.push(Vec2i{x, y});
            }
        }
    }

    while (!q.empty()) {
        const Vec2i p = q.front();
        q.pop();

        const std::size_t i = idx(p.x, p.y);
        const float s = smoke[i];

        if (s <= SMOKE_MAX + EPS) continue;

        const float overflow = s - SMOKE_MAX;
        smoke[i] = SMOKE_MAX;

        bool found = false;
        Vec2i best{-1, -1};
        float bestSmoke = 0.0f;

        for (const auto n : m_grid.neighbors4(p.x, p.y)) {
            const Cell& nc = m_grid.at(n.x, n.y);
            if (blocksSmoke(nc.type)) continue;

            const float ns = smoke[idx(n.x, n.y)];
            if (!found || ns < bestSmoke) {
                found = true;
                best = n;
                bestSmoke = ns;
            }
        }

        // Некуда переливать (или вокруг уже почти максимум) — избыток "теряется".
        if (!found || bestSmoke >= SMOKE_MAX - EPS) {
            continue;
        }

        const std::size_t bi = idx(best.x, best.y);
        smoke[bi] += overflow;

        if (smoke[bi] > SMOKE_MAX + EPS) {
            q.push(best);
        }
    }

    // 3) Рассеивание вдали от огня
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Cell& c = m_grid.at(x, y);
            if (blocksSmoke(c.type)) continue;

            const std::size_t i = idx(x, y);
            if (smoke[i] <= 0.0f) continue;

            const bool nearFire = hasFireWithinRadiusManhattan(m_grid, x, y, dissipationRadius, burningThreshold);
            if (nearFire) continue;

            smoke[i] = std::max(0.0f, smoke[i] - m_cfg.smokeDissipationRate * dt);
            if (smoke[i] < clearThreshold) smoke[i] = 0.0f;
        }
    }

    // 4) Записываем обратно в grid
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            Cell& c = m_grid.at(x, y);

            if (blocksSmoke(c.type)) {
                c.smokeDensity = 0.0f;
                continue;
            }

            c.smokeDensity = std::clamp(smoke[idx(x, y)], 0.0f, SMOKE_MAX);
        }
    }
}

}
