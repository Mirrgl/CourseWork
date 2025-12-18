#pragma once

#include <cstdint>
#include <vector>
#include <string>

namespace sim {

struct Vec2i {
    int x{0};
    int y{0};
};

enum class CellType : std::uint8_t {
    Empty,
    Wall,
    Furniture,
    Exit
};

struct CellState {
    int x;
    int y;
    float fireIntensity;
    float smokeDensity;
    int cellType;
};

enum class PersonState { Alive, Evacuated, Dead };
enum class BehaviorType { Panic, Hero, Helper };

struct PersonDto {
    int id;
    int x;
    int y;
    int state;
    int behaviorType;
    float health;
    float oxygen;
};

struct ExtinguisherState {
    int x;
    int y;
    float remaining;
};

struct SprinklerState {
    int x;
    int y;
    bool active;
};

struct SimulationState {
    int width;
    int height;

    std::vector<CellState> cells;
    std::vector<PersonDto> people;
    std::vector<ExtinguisherState> extinguishers;
    std::vector<SprinklerState> sprinklers;
};

}
