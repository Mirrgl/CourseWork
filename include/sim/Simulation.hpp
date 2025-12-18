#pragma once

#include <vector>
#include "sim/Grid.hpp"
#include "sim/Person.hpp"
#include "sim/Pathfinder.hpp"
#include "sim/Config.hpp"
#include "sim/Behavior.hpp"
#include "sim/EnvironmentSystem.hpp"

namespace sim {

class Simulation {
public:
    Simulation(int width, int height, const SimulationConfig& cfg);

    int width() const { return m_grid.width(); }
    int height() const { return m_grid.height(); }

    void setConfig(const SimulationConfig& cfg);

    const ExtinguishingSystem& extinguishingSystem() const { return m_env.extinguishing(); }
    Grid& gridMutable() { return m_grid; }

    void addPanicPerson(int id, Vec2i pos);
    void addHeroPerson(int id, Vec2i pos);
    void addHelperPerson(int id, Vec2i pos);

    void addExtinguisher(const FireExtinguisher& ext);
    void addSprinkler(const Sprinkler& sp);

    void setCellType(int x, int y, CellType type);

    void ignite(int x, int y, float intensity);
    void extinguishCell(int x, int y);
    void removeExtinguisher(int x, int y);
    void removeSprinkler(int x, int y);
    void removePerson(int x, int y);

    void step(float dt);
    void reset();
    void clear();

    const Grid& grid() const noexcept { return m_grid; }
    const std::vector<Person>& people() const noexcept { return m_people; }
    const std::vector<FireExtinguisher>& extinguishers() const noexcept { return m_env.extinguishing().extinguishers(); }
    const std::vector<Sprinkler>& sprinklers() const noexcept { return m_env.extinguishing().sprinklers(); }

    bool isCellOccupied(int x, int y) const;
    std::string getOccupancyReason(int x, int y) const;

    void saveInitialState();
    void restoreInitialState();

    SimulationState getState() const;

private:
    Grid m_grid;
    std::vector<Person> m_people;
    SimulationConfig m_cfg;

    EnvironmentSystem m_env;
    Pathfinder m_pathfinder;

    int m_stepCounter{0};

    struct PersonSnapshot {
        int id;
        Vec2i position;
        BehaviorType behavior;
    };
    
    struct InitialState {
        std::vector<Cell> cells;
        std::vector<PersonSnapshot> people; 
        std::vector<FireExtinguisher> extinguishers;
        std::vector<Sprinkler> sprinklers;
        bool saved{false};
    };
    InitialState m_initialState;
};

}
