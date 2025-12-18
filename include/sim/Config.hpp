#pragma once

#include <string>

namespace sim {

struct SimulationConfig {
    float panicSpeed{1.0f};
    float heroSpeed{1.2f};
    float helperSpeed{2.0f};

    float maxHealth{100.0f};
    float smokeDamageRate{0.05f};
    float fireDamageRate{0.15f};

    struct FireThresholds {
        float weak{5.0f};          // Слабый огонь (начинает влиять на скорость)
        float moderate{15.0f};     // Умеренный (герои начинают тушить)
        float strong{50.0f};       // Сильный (высокий приоритет)
        float extreme{80.0f};      // Критический (герои избегают)
        float deadly{100.0f};      // Смертельный (полная эвакуация)
    } fireThresholds;

    float fireSpeedPenaltyDivisor{100.0f};  // Делитель для замедления от огня
    float fireMinSpeedFactor{0.5f};

    struct SmokeThresholds {
        float light{1.0f};         // Лёгкий дым (не отображается)
        float moderate{20.0f};     // Умеренный (начинает замедлять)
        float heavy{40.0f};        // Тяжёлый (сильное замедление)
        float extreme{70.0f};      // Критический (опасная зона)
    } smokeThresholds;

    float smokeSpeedPenaltyDivisor{200.0f};
    float smokeMinSpeedFactor{0.3f};

    float fireSpreadRate{0.2f};
    float fireDecayRate{1.0f};
    float fireMax{100.0f};
    float fireEps{0.01f};

    float smokeMax{100.0f};
    float smokeGenerationRate{0.30f};
    float smokeSpreadRate{4.0f};
    float smokeOverflowEps{1e-3f};
    int smokeDissipationRadius{15};
    float smokeClearThreshold{0.01f};
    float smokeDissipationRate{5.0f};
    float smokeBurningThreshold{0.5f};

    struct HeroBehavior {
        int searchRadius{20};                    // Радиус поиска огня (клеток)
        float retargetIntervalSec{2.0f};        // Переход к новой цели (секунды)
        int blockedFiresResetThreshold{10};     // Порог для очистки чёрного списка
        float workingRange{2.5f};               // Дистанция тушения
        float workingRangeTolerance{0.5f};      // Допуск дистанции
        float extinguisherChargeRate{20.0f};    // Расход огнетушителя/сек
    } heroBehavior;

    struct HelperBehavior {
        float retargetIntervalSec{1.0f};        // Переключение целей (секунды)
        float assistDistanceMin{0.9f};          // Минимальная дистанция помощи
        float assistDistanceMax{1.5f};          // Максимальная дистанция помощи
        float tooCloseThreshold{0.5f};          // Порог "слишком близко"
        float damageReduction{0.5f};            // Уменьшение урона (50%)
        
        // Приоритеты опасности
        struct Priorities {
            float inFire{200.0f};               // Человек В огне
            float nearStrongFire{100.0f};       // Рядом сильный огонь
            float nearFire{70.0f};              // Рядом умеренный огонь
            float inSmoke{40.0f};               // В дыму
            float lowDanger{20.0f};             // Минимальная опасность
        } priorities;
        
        float distancePenaltyCritical{2.0f};    // Штраф за расстояние (критические)
        float distancePenaltyNormal{5.0f};      // Штраф за расстояние (обычные)
    } helperBehavior;

    float extinguisherPower{70.0f};
    float extinguisherRadius{3.0f};
    float sprinklerPower{40.0f};
    float sprinklerRadius{4.0f};
    float sprinklerTriggerTemp{40.0f};

    float pathFirePenalty{10.0f};
    float pathSmokePenalty{5.0f};
    float pathMaxFireIntensity{80.0f};
    float pathMaxSmokeDensity{90.0f};
    
    // Конвертация секунд в кадры (при 60 FPS)
    int secondsToFrames(float seconds) const {
        return static_cast<int>(seconds * 60.0f);
    }
    
    // Получить интервал переключения цели героя (в кадрах)
    int getHeroRetargetFrames() const {
        return secondsToFrames(heroBehavior.retargetIntervalSec);
    }
    
    // Получить интервал переключения цели помощника (в кадрах)
    int getHelperRetargetFrames() const {
        return secondsToFrames(helperBehavior.retargetIntervalSec);
    }
};

void saveConfigToJsonFile(const SimulationConfig& cfg, const std::string& path);
SimulationConfig loadConfigFromJsonFile(const std::string& path);

}
