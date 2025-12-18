#pragma once

#include "sim/Scenario.hpp"
#include <string>

class Simulation;

namespace sim::scenario_io {

    // Сохранить сценарий в JSON
    bool saveScenario(const Scenario& scenario, const std::string& filepath);
    
    // Загрузить сценарий из JSON
    Scenario loadScenario(const std::string& filepath);
    
    // Экспорт текущего состояния симуляции в сценарий
    Scenario exportFromSimulation(const Simulation& sim);
    
    // Применить сценарий к симуляции
    void applyToSimulation(const Scenario& scenario, Simulation& sim);
};