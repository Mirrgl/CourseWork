#include "sim/Pathfinder.hpp"

#include <queue>
#include <algorithm>
#include <cmath>

namespace sim {

float Pathfinder::getCellCost(int x, int y) const {
    if (!m_grid.inBounds(x, y)) return 1e9f;
    
    const Cell& cell = m_grid.at(x, y);
    
    // Базовая стоимость прохода
    float cost = 1.0f;
    
    // Добавляем штраф за огонь
    if (cell.fireIntensity > 0.0f) {
        cost += cell.fireIntensity * m_cfg.pathFirePenalty;
    }
    
    // Добавляем штраф за дым
    if (cell.smokeDensity > 0.0f) {
        cost += cell.smokeDensity * m_cfg.pathSmokePenalty;
    }
    
    return cost;
}

bool Pathfinder::isCellPassable(int x, int y) const {
    if (!m_grid.inBounds(x, y)) return false;
    if (!m_grid.isWalkable(x, y)) return false;
    
    const Cell& cell = m_grid.at(x, y);
    
    // Проверяем критические уровни огня и дыма
    if (cell.fireIntensity > m_cfg.pathMaxFireIntensity) return false;
    if (cell.smokeDensity > m_cfg.pathMaxSmokeDensity) return false;
    
    return true;
}

std::optional<std::vector<Vec2i>> Pathfinder::findPathToNearestExit(Vec2i start) const {
    if (!isCellPassable(start.x, start.y)) {
        return std::nullopt;
    }

    int w = m_grid.width();
    int h = m_grid.height();
    
    struct Node {
        Vec2i pos;
        float cost;
        bool operator>(const Node& other) const { return cost > other.cost; }
    };
    
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;
    std::unordered_map<int, float> bestCost;
    std::unordered_map<int, Vec2i> parent;
    
    auto encode = [w](int x, int y) { return y * w + x; };
    
    pq.push({start, 0.0f});
    bestCost[encode(start.x, start.y)] = 0.0f;
    
    Vec2i foundExit{-1, -1};
    
    while (!pq.empty()) {
        Node current = pq.top();
        pq.pop();
        
        int currentKey = encode(current.pos.x, current.pos.y);
        
        if (bestCost.count(currentKey) && current.cost > bestCost[currentKey]) {
            continue;
        }
        
        if (m_grid.cellType(current.pos.x, current.pos.y) == CellType::Exit) {
            foundExit = current.pos;
            break;
        }
        
        for (const auto& neighbor : m_grid.neighbors4(current.pos.x, current.pos.y)) {
            if (!isCellPassable(neighbor.x, neighbor.y)) continue;
            
            float edgeCost = getCellCost(neighbor.x, neighbor.y);
            float newCost = current.cost + edgeCost;
            
            int neighborKey = encode(neighbor.x, neighbor.y);
            
            if (!bestCost.count(neighborKey) || newCost < bestCost[neighborKey]) {
                bestCost[neighborKey] = newCost;
                parent[neighborKey] = current.pos;
                pq.push({neighbor, newCost});
            }
        }
    }
    
    if (foundExit.x == -1) {
        return std::nullopt;
    }
    
    std::vector<Vec2i> path;
    Vec2i cur = foundExit;
    
    while (!(cur.x == start.x && cur.y == start.y)) {
        path.push_back(cur);
        int key = encode(cur.x, cur.y);
        if (!parent.count(key)) break;
        cur = parent[key];
    }
    
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    
    return path;
}

std::optional<std::vector<Vec2i>> Pathfinder::findPath(Vec2i start, Vec2i goal) const {
    if (!m_grid.inBounds(start.x, start.y) || !m_grid.inBounds(goal.x, goal.y))
        return std::nullopt;
    if (!isCellPassable(start.x, start.y))
        return std::nullopt;
    if (!isCellPassable(goal.x, goal.y))
        return std::nullopt;

    struct Node {
        Vec2i pos;
        float g; // стоимость от старта
        float h; // эвристика до цели
        float f() const { return g + h; }
    };

    auto heuristic = [](Vec2i a, Vec2i b) -> float {
        int dx = std::abs(a.x - b.x);
        int dy = std::abs(a.y - b.y);
        // Octile distance
        return (dx + dy) + (1.414f - 2.0f) * std::min(dx, dy);
    };

    std::vector<Node> open;
    std::unordered_map<int, float> gScore;
    std::unordered_map<int, Vec2i> cameFrom;
    
    auto encode = [this](Vec2i p) { return p.y * m_grid.width() + p.x; };

    open.push_back({start, 0.0f, heuristic(start, goal)});
    gScore[encode(start)] = 0.0f;

    while (!open.empty()) {
        // Найти узел с минимальным f
        auto minIt = std::min_element(open.begin(), open.end(),
            [](const Node& a, const Node& b) { return a.f() < b.f(); });
        
        Node current = *minIt;
        open.erase(minIt);

        if (current.pos.x == goal.x && current.pos.y == goal.y) {
            // Восстановить путь
            std::vector<Vec2i> path;
            Vec2i p = goal;
            while (p.x != start.x || p.y != start.y) {
                path.push_back(p);
                p = cameFrom[encode(p)];
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }

        auto neighbors = m_grid.neighbors8(current.pos.x, current.pos.y);
        for (const Vec2i& neighbor : neighbors) {
            if (!isCellPassable(neighbor.x, neighbor.y)) continue;
            
            // Стоимость шага (базовая геометрическая)
            int dx = std::abs(neighbor.x - current.pos.x);
            int dy = std::abs(neighbor.y - current.pos.y);
            float geometricCost = (dx + dy == 2) ? 1.414f : 1.0f;
            
            // Добавляем стоимость клетки (огонь/дым)
            float cellCost = getCellCost(neighbor.x, neighbor.y);
            
            float tentativeG = current.g + geometricCost * cellCost;

            int neighborKey = encode(neighbor);
            auto it = gScore.find(neighborKey);
            
            if (it == gScore.end() || tentativeG < it->second) {
                cameFrom[neighborKey] = current.pos;
                gScore[neighborKey] = tentativeG;
                float h = heuristic(neighbor, goal);
                open.push_back({neighbor, tentativeG, h});
            }
        }
    }

    return std::nullopt;
}

}
