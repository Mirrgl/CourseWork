#include "sim/FireSystem.hpp"
#include <algorithm>
#include <iostream>

namespace sim {

void FireSystem::igniteCell(int x, int y, float intensity) {
    if (!m_grid.inBounds(x, y)) return;
    Cell& c = m_grid.at(x, y);
    c.fireIntensity = std::clamp(c.fireIntensity + intensity, 0.0f, 100.0f);
}

void FireSystem::update(float dt)
{
    if (dt <= 0.0f) {
        return;
    }

    const int w = m_grid.width();
    const int h = m_grid.height();

    auto idx = [w](int x, int y) -> std::size_t {
        return static_cast<std::size_t>(y * w + x);
    };

    // Снимок состояния (чтобы не зависеть от порядка обхода)
    std::vector<float> oldFire(static_cast<std::size_t>(w * h), 0.0f);
    std::vector<CellType> type(static_cast<std::size_t>(w * h), CellType::Empty);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Cell& c = m_grid.at(x, y);
            oldFire[idx(x, y)] = c.fireIntensity;
            type[idx(x, y)] = c.type;
        }
    }

    std::vector<float> newFire = oldFire;

    // 1) Распространение: только от "сильного" огня >= 80
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::size_t i = idx(x, y);

            if (type[i] == CellType::Wall) continue;
            if (oldFire[i] < m_cfg.fireThresholds.extreme) continue;

            const float spreadAmount = oldFire[i] * m_cfg.fireSpreadRate * dt;

            for (const auto n : m_grid.neighbors4(x, y)) {
                const std::size_t ni = idx(n.x, n.y);

                if (type[ni] == CellType::Wall) continue;
                if (type[ni] == CellType::Exit) continue; // как и раньше, выход не поджигаем

                newFire[ni] = std::min(m_cfg.fireMax, newFire[ni] + spreadAmount);
            }
        }
    }

    // 2) Затухание: если рядом нет "сильного" огня, любая ненулевая интенсивность убывает
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::size_t i = idx(x, y);

            if (type[i] == CellType::Wall) {
                newFire[i] = 0.0f;
                continue;
            }

            if (newFire[i] <= 0.0f) {
                newFire[i] = 0.0f;
                continue;
            }

            if (newFire[i] >= m_cfg.fireThresholds.extreme) {
                continue;
            }

            bool hasStrongNeighbor = false;
            for (const auto n : m_grid.neighbors4(x, y)) {
                const std::size_t ni = idx(n.x, n.y);
                if (type[ni] == CellType::Wall) continue;

                if (oldFire[ni] >= m_cfg.fireThresholds.extreme) {
                    hasStrongNeighbor = true;
                    break;
                }
            }

            if (!hasStrongNeighbor) {
                newFire[i] = std::max(0.0f, newFire[i] - m_cfg.fireDecayRate * dt);
            }

            if (newFire[i] < m_cfg.fireEps) newFire[i] = 0.0f;
        }
    }

    // 3) Запись результата в grid
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            Cell& c = m_grid.at(x, y);
            if (c.type == CellType::Wall) {
                c.fireIntensity = 0.0f;
            } else {
                c.fireIntensity = std::clamp(newFire[idx(x, y)], 0.0f, m_cfg.fireMax);
            }
        }
    }
}

}
