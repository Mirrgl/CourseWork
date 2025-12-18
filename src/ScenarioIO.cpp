#include "ScenarioIO.hpp"
#include "sim/Simulation.hpp"
#include "sim/Grid.hpp"
#include "sim/Person.hpp"
#include "sim/Constants.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <unordered_set>
#include <limits>

using json = nlohmann::json;

namespace sim::scenario_io {

namespace {

int requireInt(const json& o, const char* key) {
    if (!o.contains(key) || !o[key].is_number_integer()) {
        throw std::runtime_error(std::string("Неверный сценарий: отсутствует или некорректное поле '") + key + "'");
    }
    return o[key].get<int>();
}

void requireSchema(const json& j) {
    if (!j.is_object()) {
        throw std::runtime_error("Неверный сценарий: корневой JSON должен быть объектом");
    }
    if (!j.contains("schema") || !j["schema"].is_string() ||
        j["schema"].get<std::string>() != "FireEvacuationSimScenario") {
        throw std::runtime_error("Этот файл не является сценарием (несовпадение схемы)");
    }
    if (!j.contains("version") || !j["version"].is_number_integer()) {
        throw std::runtime_error("Неверный сценарий: отсутствует или некорректное поле 'version'");
    }
    const int ver = j["version"].get<int>();
    if (ver != 1) {
        throw std::runtime_error("Неподдерживаемая версия сценария: " + std::to_string(ver));
    }
}

void validateInBounds(int x, int y, int w, int h, const char* what) {
    if (x < 0 || y < 0 || x >= w || y >= h) {
        throw std::runtime_error(std::string("Неверный сценарий: ") + what + " вне границ карты");
    }
}

CellType parseCellTypeStrict(const json& o) {
    const int t = requireInt(o, "type");
    if (t < static_cast<int>(CellType::Empty) || t > static_cast<int>(CellType::Exit)) {
        throw std::runtime_error("Неверный сценарий: поле 'type' у клетки вне диапазона");
    }
    return static_cast<CellType>(t);
}

BehaviorType parseBehaviorStrict(const json& o) {
    const int b = requireInt(o, "behavior");
    if (b < static_cast<int>(BehaviorType::Panic) || b > static_cast<int>(BehaviorType::Helper)) {
        throw std::runtime_error("Неверный сценарий: поле 'behavior' у человека вне диапазона");
    }
    return static_cast<BehaviorType>(b);
}

}

bool saveScenario(const Scenario& scenario, const std::string& filepath) {
    try {
        json j;
        
        j["schema"]  = "FireEvacuationSimScenario";
        j["version"] = 1;

        j["name"] = scenario.name;
        j["description"] = scenario.description;
        j["width"] = scenario.width;
        j["height"] = scenario.height;
        
        json cellsArray = json::array();
        for (const auto& cell : scenario.cells) {
            if (cell.type != CellType::Empty || 
                cell.fireIntensity > 0.0f || 
                cell.smokeDensity > 0.0f) {
                
                json cellObj;
                cellObj["x"] = cell.x;
                cellObj["y"] = cell.y;
                cellObj["type"] = static_cast<int>(cell.type);
                
                if (cell.fireIntensity > 0.0f) {
                    cellObj["fire"] = cell.fireIntensity;
                }
                if (cell.smokeDensity > 0.0f) {
                    cellObj["smoke"] = cell.smokeDensity;
                }
                
                cellsArray.push_back(cellObj);
            }
        }
        j["cells"] = cellsArray;
        
        json peopleArray = json::array();
        for (const auto& person : scenario.people) {
            json personObj;
            personObj["x"] = person.x;
            personObj["y"] = person.y;
            personObj["behavior"] = static_cast<int>(person.behavior);
            personObj["health"] = person.health;
            peopleArray.push_back(personObj);
        }
        j["people"] = peopleArray;
        
        json extArray = json::array();
        for (const auto& ext : scenario.extinguishers) {
            json extObj;
            extObj["x"] = ext.x;
            extObj["y"] = ext.y;
            extObj["charge"] = ext.remainingCharge;
            extArray.push_back(extObj);
        }
        j["extinguishers"] = extArray;
        
        json sprArray = json::array();
        for (const auto& spr : scenario.sprinklers) {
            json sprObj;
            sprObj["x"] = spr.x;
            sprObj["y"] = spr.y;
            sprObj["active"] = spr.active;
            sprArray.push_back(sprObj);
        }
        j["sprinklers"] = sprArray;
        
        std::ofstream file(filepath);
        if (!file.is_open()) {
            std::cerr << "Не удалось записать сценарий в файл: " << filepath << std::endl;
            return false;
        }
        
        file << j.dump(4);
        file.close();
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Ошибка сохранения сценария: " << e.what() << std::endl;
        return false;
    }
}

Scenario loadScenario(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл сценария: " + filepath);
    }

    json j;
    try {
        file >> j;
    } catch (...) {
        throw std::runtime_error("Файл сценария повреждён или не является JSON: " + filepath);
    }

    requireSchema(j);

    const int w = requireInt(j, "width");
    const int h = requireInt(j, "height");
    if (w <= 0 || h <= 0 || w > Limits::MAX_SCENARIO_WIDTH || h > Limits::MAX_SCENARIO_HEIGHT) {
        throw std::runtime_error("Неверный сценарий: недопустимые значения width/height");
    }

    const std::size_t cellCount = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    if (cellCount == 0 || cellCount > Limits::MAX_SCENARIO_CELLS) {
        throw std::runtime_error("Неверный сценарий: сетка слишком большая");
    }

    Scenario scenario;
    scenario.width = w;
    scenario.height = h;

    if (j.contains("name")) {
        if (!j["name"].is_string()) throw std::runtime_error("Неверный сценарий: 'name' должно быть строкой");
        scenario.name = j["name"].get<std::string>();
    } else {
        scenario.name = "Unnamed";
    }

    if (j.contains("description")) {
        if (!j["description"].is_string()) throw std::runtime_error("Неверный сценарий: 'description' должно быть строкой");
        scenario.description = j["description"].get<std::string>();
    } else {
        scenario.description = "";
    }

    // Базовое заполнение клеток (как у тебя сейчас)
    scenario.cells.reserve(cellCount);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            ScenarioCellData cell;
            cell.x = x;
            cell.y = y;
            cell.type = CellType::Empty;
            cell.fireIntensity = 0.0f;
            cell.smokeDensity = 0.0f;
            scenario.cells.push_back(cell);
        }
    }

    // cells
    if (j.contains("cells")) {
        if (!j["cells"].is_array()) throw std::runtime_error("Неверный сценарий: поле 'cells' должно быть массивом");
        std::unordered_set<int> used;
        for (const auto& cellObj : j["cells"]) {
            if (!cellObj.is_object()) throw std::runtime_error("Неверный сценарий: элемент массива 'cells' должен быть объектом");
            const int x = requireInt(cellObj, "x");
            const int y = requireInt(cellObj, "y");
            validateInBounds(x, y, w, h, "cell");
            const int idx = y * w + x;
            if (!used.insert(idx).second) {
                throw std::runtime_error("Неверный сценарий: дубликат записи клетки");
            }

            scenario.cells[idx].type = parseCellTypeStrict(cellObj);

            if (cellObj.contains("fire")) {
                if (!cellObj["fire"].is_number()) throw std::runtime_error("Неверный сценарий: 'fire' должно быть числом");
                const float f = cellObj["fire"].get<float>();
                if (f < 0.0f || f > 100.0f) throw std::runtime_error("Неверный сценарий: значение 'fire' должно быть в диапазоне 0..100");
                scenario.cells[idx].fireIntensity = f;
            }
            if (cellObj.contains("smoke")) {
                if (!cellObj["smoke"].is_number()) throw std::runtime_error("Неверный сценарий: 'smoke' должно быть числом");
                const float s = cellObj["smoke"].get<float>();
                if (s < 0.0f || s > 100.0f) throw std::runtime_error("Неверный сценарий: значение 'smoke' должно быть в диапазоне 0..100");
                scenario.cells[idx].smokeDensity = s;
            }
        }
    }

    // people
    if (j.contains("people")) {
        if (!j["people"].is_array()) throw std::runtime_error("Неверный сценарий: поле 'people' должно быть массивом");
        std::unordered_set<int> occupied;
        for (const auto& personObj : j["people"]) {
            if (!personObj.is_object()) throw std::runtime_error("Неверный сценарий: элемент массива 'people' должен быть объектом");
            const int x = requireInt(personObj, "x");
            const int y = requireInt(personObj, "y");
            validateInBounds(x, y, w, h, "person");
            const int idx = y * w + x;
            if (!occupied.insert(idx).second) {
                throw std::runtime_error("Неверный сценарий: несколько людей в одной клетке");
            }

            ScenarioPersonData p;
            p.x = x;
            p.y = y;
            p.behavior = parseBehaviorStrict(personObj);

            if (personObj.contains("health")) {
                if (!personObj["health"].is_number()) throw std::runtime_error("Неверный сценарий: 'health' должно быть числом");
                p.health = personObj["health"].get<float>();
                if (p.health < 0.0f || p.health > 100.0f) throw std::runtime_error("Неверный сценарий: значение 'health' должно быть в диапазоне 0..100");
            } else {
                p.health = 100.0f;
            }

            scenario.people.push_back(p);
        }
    }

    // extinguishers
    if (j.contains("extinguishers")) {
        if (!j["extinguishers"].is_array()) throw std::runtime_error("Неверный сценарий: поле 'extinguishers' должно быть массивом");
        std::unordered_set<int> used;
        for (const auto& extObj : j["extinguishers"]) {
            if (!extObj.is_object()) throw std::runtime_error("Неверный сценарий: элемент массива 'extinguishers' должен быть объектом");
            const int x = requireInt(extObj, "x");
            const int y = requireInt(extObj, "y");
            validateInBounds(x, y, w, h, "extinguisher");
            const int idx = y * w + x;
            if (!used.insert(idx).second) throw std::runtime_error("Неверный сценарий: дубликат огнетушителя");

            ScenarioExtinguisherData e;
            e.x = x;
            e.y = y;

            if (extObj.contains("charge")) {
                if (!extObj["charge"].is_number()) throw std::runtime_error("Неверный сценарий: 'charge' должно быть числом");
                e.remainingCharge = extObj["charge"].get<float>();
                if (e.remainingCharge < 0.0f || e.remainingCharge > 100.0f) {
                    throw std::runtime_error("Неверный сценарий: значение 'charge' должно быть в диапазоне 0..100");
                }
            } else {
                e.remainingCharge = 100.0f;
            }

            scenario.extinguishers.push_back(e);
        }
    }

    // sprinklers
    if (j.contains("sprinklers")) {
        if (!j["sprinklers"].is_array()) throw std::runtime_error("Неверный сценарий: поле 'sprinklers' должно быть массивом");
        std::unordered_set<int> used;
        for (const auto& sprObj : j["sprinklers"]) {
            if (!sprObj.is_object()) throw std::runtime_error("Неверный сценарий: элемент массива 'sprinklers' должен быть объектом");
            const int x = requireInt(sprObj, "x");
            const int y = requireInt(sprObj, "y");
            validateInBounds(x, y, w, h, "sprinkler");
            const int idx = y * w + x;
            if (!used.insert(idx).second) throw std::runtime_error("Неверный сценарий: дубликат спринклера");

            ScenarioSprinklerData s;
            s.x = x;
            s.y = y;

            if (sprObj.contains("active")) {
                if (!sprObj["active"].is_boolean()) throw std::runtime_error("Неверный сценарий: 'active' должно быть булевым числом");
                s.active = sprObj["active"].get<bool>();
            } else {
                s.active = false;
            }

            scenario.sprinklers.push_back(s);
        }
    }

    return scenario;
}

Scenario exportFromSimulation(const Simulation& sim) {
    Scenario scenario;
    
    scenario.width = sim.width();
    scenario.height = sim.height();
    scenario.name = "Exported Scenario";
    scenario.description = "Exported from running simulation";
    
    const Grid& grid = sim.grid();
    for (int y = 0; y < scenario.height; ++y) {
        for (int x = 0; x < scenario.width; ++x) {
            const Cell& cell = grid.at(x, y);
            
            ScenarioCellData cellData;
            cellData.x = x;
            cellData.y = y;
            cellData.type = cell.type;
            cellData.fireIntensity = cell.fireIntensity;
            cellData.smokeDensity = cell.smokeDensity;
            
            scenario.cells.push_back(cellData);
        }
    }
    
    for (const auto& person : sim.people()) {
        if (person.state() == PersonState::Alive) {
            ScenarioPersonData personData;
            personData.x = person.position().x;
            personData.y = person.position().y;
            personData.behavior = person.behavior();
            personData.health = person.health();
            scenario.people.push_back(personData);
        }
    }
    
    const auto& extSys = sim.extinguishingSystem();
    for (const auto& ext : extSys.extinguishers()) {
        ScenarioExtinguisherData extData;
        extData.x = ext.pos.x;
        extData.y = ext.pos.y;
        extData.remainingCharge = ext.remainingCharge;
        scenario.extinguishers.push_back(extData);
    }
    
    for (const auto& spr : extSys.sprinklers()) {
        ScenarioSprinklerData sprData;
        sprData.x = spr.pos.x;
        sprData.y = spr.pos.y;
        sprData.active = spr.active;
        scenario.sprinklers.push_back(sprData);
    }
    
    return scenario;
}

void applyToSimulation(const Scenario& scenario, Simulation& sim) {
    sim.clear();
    int nextId = 0;
    
    Grid& grid = sim.gridMutable();
    for (const auto& cellData : scenario.cells) {
        if (cellData.x >= 0 && cellData.x < sim.width() &&
            cellData.y >= 0 && cellData.y < sim.height()) {
            
            Cell& cell = grid.at(cellData.x, cellData.y);
            cell.type = cellData.type;
            cell.fireIntensity = cellData.fireIntensity;
            cell.smokeDensity = cellData.smokeDensity;
        }
    }
    
    for (const auto& personData : scenario.people) {
        Vec2i pos{personData.x, personData.y};
        
        switch (personData.behavior) {
            case BehaviorType::Panic:
                sim.addPanicPerson(nextId++, pos);  // ID
                break;
            case BehaviorType::Hero:
                sim.addHeroPerson(nextId++, pos);
                break;
            case BehaviorType::Helper:
                sim.addHelperPerson(nextId++, pos);
                break;
        }
    }
    
    for (const auto& extData : scenario.extinguishers) {
        FireExtinguisher ext;
        ext.pos = Vec2i{extData.x, extData.y};
        ext.remainingCharge = extData.remainingCharge;
        sim.addExtinguisher(ext);
    }
    
    for (const auto& sprData : scenario.sprinklers) {
        Sprinkler spr;
        spr.pos = Vec2i{sprData.x, sprData.y};
        spr.active = sprData.active;
        sim.addSprinkler(spr);
    }
}

}
