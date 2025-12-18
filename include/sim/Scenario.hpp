#pragma once

#include <string>
#include "sim/Types.hpp"
#include "sim/Behavior.hpp"
#include "sim/Person.hpp"

namespace sim {

// Данные о клетке в сценарии
struct ScenarioCellData {
    int x, y;
    CellType type;
    float fireIntensity{0.0f};   
    float smokeDensity{0.0f};   
};

// Данные о человеке в сценарии
struct ScenarioPersonData {
    int x, y;
    BehaviorType behavior;
    float health{100.0f};        
};

// Данные об огнетушителе
struct ScenarioExtinguisherData {
    int x, y;
    float remainingCharge{100.0f};
};

// Данные о спринклере
struct ScenarioSprinklerData {
    int x, y;
    bool active{false};
};

struct Scenario {
    int width, height;
    std::vector<ScenarioCellData> cells;
    std::vector<ScenarioPersonData> people;
    std::vector<ScenarioExtinguisherData> extinguishers;
    std::vector<ScenarioSprinklerData> sprinklers;
    std::string name;
    std::string description;
};

}
