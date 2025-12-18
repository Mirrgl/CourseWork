#include "sim/Simulation.hpp"
#include <algorithm>
#include <iostream>
#include <cmath>
#include <vector>
#include <random>

namespace sim {

Simulation::Simulation(int width, int height, const SimulationConfig& cfg)
    : m_grid(width, height)
    , m_cfg(cfg)
    , m_pathfinder(m_grid, m_cfg)
    , m_env(m_grid, m_cfg)
{}

void Simulation::addPanicPerson(int id, Vec2i pos) {
    if (isCellOccupied(pos.x, pos.y)) return;
    Person p(id, pos, BehaviorType::Panic, m_cfg);
    p.setBehavior(std::make_unique<PanicBehavior>(m_cfg));
    m_people.push_back(std::move(p));
}

void Simulation::addHeroPerson(int id, Vec2i pos) {
    if (isCellOccupied(pos.x, pos.y)) return;
    Person p{id, pos, BehaviorType::Hero, m_cfg};
    p.setBehavior(std::make_unique<HeroBehavior>(m_env.extinguishing(), m_cfg));
    m_people.push_back(std::move(p));
}

void Simulation::addHelperPerson(int id, Vec2i pos) {
    if (isCellOccupied(pos.x, pos.y)) return;
    Person p{id, pos, BehaviorType::Helper, m_cfg};
    p.setBehavior(std::make_unique<HelperBehavior>(m_cfg));
    m_people.push_back(std::move(p));
}

void Simulation::addExtinguisher(const FireExtinguisher& ext) {
    if (isCellOccupied(ext.pos.x, ext.pos.y)) return;
    m_env.extinguishing().addExtinguisher(ext);
}

void Simulation::addSprinkler(const Sprinkler& sp) {
    if (isCellOccupied(sp.pos.x, sp.pos.y)) return;
    m_env.extinguishing().addSprinkler(sp);
}

void Simulation::extinguishCell(int x, int y) {
    if (x < 0 || x >= m_grid.width() || y < 0 || y >= m_grid.height()) return;
    
    Cell& c = m_grid.at(x, y);
    c.fireIntensity = 0.0f;
    c.smokeDensity = 0.0f;
}

void Simulation::removeExtinguisher(int x, int y) {
    m_env.extinguishing().removeExtinguisherAt(Vec2i{x, y});
}

void Simulation::removeSprinkler(int x, int y) {
    m_env.extinguishing().removeSprinklerAt(Vec2i{x, y});
}

void Simulation::removePerson(int x, int y) {
    m_people.erase(
        std::remove_if(m_people.begin(), m_people.end(),
            [x, y](const Person& p) {
                Vec2i pos = p.position();
                return pos.x == x && pos.y == y;
            }),
        m_people.end()
    );
}

void Simulation::ignite(int x, int y, float intensity) {
    if (isCellOccupied(x, y)) return;
    m_env.fire().igniteCell(x, y, intensity);
}

void Simulation::setCellType(int x, int y, CellType type) { 
    if (type != CellType::Empty && isCellOccupied(x, y)) return;
    m_grid.setCellType(x, y, type);
}

void Simulation::step(float dt) {
    m_stepCounter++;

    m_env.update(dt);

    for (auto& person : m_people) {
        person.setHelper(false);
        person.setHelperId(-1);
    }

    const int w = m_grid.width();
    const int h = m_grid.height();

    std::vector<int> panicAt(w * h, -1);
    for (int i = 0; i < (int)m_people.size(); ++i) {
        const auto& p = m_people[i];
        if (p.state() != PersonState::Alive) continue;
        if (p.behavior() != BehaviorType::Panic) continue;
        Vec2i pos = p.position();
        if (pos.x < 0 || pos.x >= w || pos.y < 0 || pos.y >= h) continue;
        panicAt[pos.y * w + pos.x] = i;
    }

    for (const auto& helper : m_people) {
        if (helper.behavior() != BehaviorType::Helper) continue;
        if (helper.state() != PersonState::Alive) continue;

        Vec2i hp = helper.position();
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) continue;
                int nx = hp.x + dx;
                int ny = hp.y + dy;
                if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;

                int idx = panicAt[ny * w + nx];
                if (idx < 0) continue;

                m_people[idx].setHelper(true);
                m_people[idx].setHelperId(helper.id());
            }
        }
    }

    for (auto& p : m_people) {
        p.clearDesiredMove();
    }

    static std::mt19937 rng(12345);
    std::vector<int> order;
    order.reserve((int)m_people.size());
    for (int i = 0; i < (int)m_people.size(); ++i) {
        if (m_people[i].state() == PersonState::Alive)
            order.push_back(i);
    }
    std::shuffle(order.begin(), order.end(), rng);

    for (int idx : order) {
        m_people[idx].update(m_grid, m_pathfinder, dt, m_people);
    }

    std::vector<int> reserved(w * h, -1);

    std::vector<int> occupied(w * h, -1);
    for (int i = 0; i < (int)m_people.size(); ++i) {
        const auto& p = m_people[i];
        if (p.state() != PersonState::Alive) continue;
        Vec2i pos = p.position();
        if (pos.x < 0 || pos.x >= w || pos.y < 0 || pos.y >= h) continue;
        occupied[pos.y * w + pos.x] = i;
    }

    std::shuffle(order.begin(), order.end(), rng);

    for (int idx : order) {
        auto& p = m_people[idx];

        if (!p.canMakeStep()) continue;
        auto dm = p.desiredMove();
        if (!dm) continue;

        Vec2i to = *dm;
        if (!m_grid.inBounds(to.x, to.y)) continue;
        if (!m_grid.isWalkable(to.x, to.y)) continue;

        int cell = to.y * w + to.x;

        if (occupied[cell] != -1) continue;
        if (reserved[cell] != -1) continue;

        reserved[cell] = idx;
    }

    for (int cell = 0; cell < (int)reserved.size(); ++cell) {
        int idx = reserved[cell];
        if (idx < 0) continue;

        Vec2i to{cell % w, cell / w};
        m_people[idx].moveTo(to, m_grid);
    }
}

void Simulation::reset() {
    if (m_initialState.saved) {
        restoreInitialState();
    } else {
        for (int y = 0; y < m_grid.height(); ++y) {
            for (int x = 0; x < m_grid.width(); ++x) {
                Cell& c = m_grid.at(x, y);
                c.fireIntensity = 0.f;
                c.smokeDensity = 0.f;
                c.type = CellType::Empty;
            }
        }
        m_people.clear();
        m_env.clear();
    }
    
    m_stepCounter = 0;
}

void Simulation::clear() {
    for (int y = 0; y < m_grid.height(); ++y) {
        for (int x = 0; x < m_grid.width(); ++x) {
            Cell& c = m_grid.at(x, y);
            c.fireIntensity = 0.f;
            c.smokeDensity = 0.f;
            c.type = CellType::Empty;
        }
    }
    
    m_people.clear();
    m_env.clear();
    
    m_initialState.saved = false;
    m_initialState.cells.clear();
    m_initialState.people.clear();
    m_initialState.extinguishers.clear();
    m_initialState.sprinklers.clear();
    
    m_stepCounter = 0;
}

void Simulation::setConfig(const SimulationConfig& cfg) {
    m_cfg = cfg;
}

bool Simulation::isCellOccupied(int x, int y) const {
    if (x < 0 || x >= m_grid.width() || y < 0 || y >= m_grid.height()) return true;

    if (m_grid.cellType(x, y) != CellType::Empty) return true;

    for (const auto& p : m_people) {
        const auto pos = p.position();
        if (pos.x == x && pos.y == y) return true;
    }

    for (const auto& e : m_env.extinguishing().extinguishers()) {
        if (e.pos.x == x && e.pos.y == y) return true;
    }

    for (const auto& s : m_env.extinguishing().sprinklers()) {
        if (s.pos.x == x && s.pos.y == y) return true;
    }

    return false;
}

std::string Simulation::getOccupancyReason(int x, int y) const {
    if (x < 0 || x >= m_grid.width() || y < 0 || y >= m_grid.height()) {
        return "Клетка вне границ карты";
    }

    CellType cellType = m_grid.cellType(x, y);
    if (cellType == CellType::Wall) {
        return "В клетке уже есть стена";
    } else if (cellType == CellType::Exit) {
        return "В клетке уже есть выход";
    } else if (cellType == CellType::Furniture) {
        return "В клетке есть мебель";
    }

    for (const auto& p : m_people) {
        Vec2i pos = p.position();
        if (pos.x == x && pos.y == y) {
            return "В клетке уже находится человек";
        }
    }

    for (const auto& e : m_env.extinguishing().extinguishers()) {
        if (e.pos.x == x && e.pos.y == y) {
            return "В клетке уже есть огнетушитель";
        }
    }

    for (const auto& s : m_env.extinguishing().sprinklers()) {
        if (s.pos.x == x && s.pos.y == y) {
            return "В клетке уже установлен спринклер";
        }
    }

    return "Клетка свободна";
}

void Simulation::saveInitialState() {
    m_initialState.cells.clear();
    m_initialState.people.clear();
    m_initialState.extinguishers.clear();
    m_initialState.sprinklers.clear();
    
    for (int y = 0; y < m_grid.height(); ++y) {
        for (int x = 0; x < m_grid.width(); ++x) {
            Cell cellCopy = m_grid.at(x, y);
            m_initialState.cells.push_back(cellCopy);
        }
    }
    
    for (const auto& person : m_people) {
        PersonSnapshot snap;
        snap.id = person.id();
        snap.position = person.position();
        snap.behavior = person.behavior();
        m_initialState.people.push_back(snap);
    }
    
    for (const auto& ext : m_env.extinguishing().extinguishers()) {
        m_initialState.extinguishers.push_back(ext);
    }
    
    for (const auto& spr : m_env.extinguishing().sprinklers()) {
        m_initialState.sprinklers.push_back(spr);
    }
    
    m_initialState.saved = true;
    std::cout << "Начальное состояние сохранено: " 
              << m_initialState.people.size() << " люди, "
              << m_initialState.extinguishers.size() << " огнетушители, "
              << m_initialState.sprinklers.size() << " распылители" << std::endl;
}

void Simulation::restoreInitialState() {
    if (!m_initialState.saved) {
        std::cout << "Нет начального состояния!" << std::endl;
        return;
    }
    
    int idx = 0;
    for (int y = 0; y < m_grid.height(); ++y) {
        for (int x = 0; x < m_grid.width(); ++x) {
            Cell& c = m_grid.at(x, y);
            c = m_initialState.cells[idx++];
        }
    }
    
    m_people.clear();
    for (const auto& snap : m_initialState.people) {
        switch (snap.behavior) {
            case BehaviorType::Panic:
                addPanicPerson(snap.id, snap.position);
                break;
            case BehaviorType::Hero:
                addHeroPerson(snap.id, snap.position);
                break;
            case BehaviorType::Helper:
                addHelperPerson(snap.id, snap.position);
                break;
        }
    }
    
    m_env.clear();
    for (const auto& ext : m_initialState.extinguishers) {
        m_env.extinguishing().addExtinguisher(ext);
    }
    
    for (const auto& spr : m_initialState.sprinklers) {
        m_env.extinguishing().addSprinkler(spr);
    }
    
    m_stepCounter = 0;
    
    std::cout << "Начальное состояние восстановлено!" << std::endl;
}

SimulationState Simulation::getState() const {
    SimulationState s{};
    s.width  = m_grid.width();
    s.height = m_grid.height();
    
    s.cells.reserve(m_grid.width() * m_grid.height());
    s.people.reserve(m_people.size());
    s.extinguishers.reserve(m_env.extinguishing().extinguishers().size());
    s.sprinklers.reserve(m_env.extinguishing().sprinklers().size());

    for (int y = 0; y < m_grid.height(); ++y) {
        for (int x = 0; x < m_grid.width(); ++x) {
            const Cell& c = m_grid.at(x, y);
            CellState cs;
            cs.x = x;
            cs.y = y;
            cs.fireIntensity = c.fireIntensity;
            cs.smokeDensity  = c.smokeDensity;
            cs.cellType = static_cast<int>(c.type);
            s.cells.push_back(cs);
        }
    }

    for (const auto& p : m_people) {
        PersonDto ps;
        ps.id = p.id();
        ps.x = p.position().x;
        ps.y = p.position().y;
        ps.state = static_cast<int>(p.state());
        ps.behaviorType = static_cast<int>(p.behavior());
        ps.health = p.health();
        ps.oxygen = p.oxygen();
        s.people.push_back(ps);
    }

    for (const auto& e : m_env.extinguishing().extinguishers()) {
        ExtinguisherState es;
        es.x = e.pos.x;
        es.y = e.pos.y;
        es.remaining = e.remainingCharge;
        s.extinguishers.push_back(es);
    }

    for (const auto& sp : m_env.extinguishing().sprinklers()) {
        SprinklerState ss;
        ss.x = sp.pos.x;
        ss.y = sp.pos.y;
        ss.active = sp.active;
        s.sprinklers.push_back(ss);
    }

    return s;
}

}

