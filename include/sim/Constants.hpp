#pragma once

#include <cstddef>

namespace sim {

namespace Physics {
    constexpr float DIAGONAL_DISTANCE = 1.414213562f; // √2
    constexpr float MIN_SPEED_MULTIPLIER = 0.1f;
}

namespace Visual {
    constexpr float FIRE_MIN_SCALE = 0.45f;
    constexpr float FIRE_MAX_SCALE = 1.15f;
    constexpr float FIRE_MIN_INTENSITY = 0.5f;
    
    constexpr float SMOKE_MIN_SCALE = 0.40f;
    constexpr float SMOKE_MAX_SCALE = 1.10f;
    constexpr float SMOKE_OPACITY_MULTIPLIER = 0.6f;
    constexpr float SMOKE_OPACITY_MIN = 0.1f;
    constexpr float SMOKE_OPACITY_MAX = 0.7f;
    
    constexpr float PERSON_SIZE_MULTIPLIER = 1.2f;
    constexpr float PERSON_VERTICAL_OFFSET = 0.7f;
    constexpr float HEALTH_BAR_WIDTH = 0.8f;
    constexpr float HEALTH_BAR_HEIGHT = 4.0f;
}

namespace Limits {
    constexpr int MAX_SCENARIO_WIDTH = 1000;
    constexpr int MAX_SCENARIO_HEIGHT = 1000;
    constexpr std::size_t MAX_SCENARIO_CELLS = 1'000'000;
}

}
