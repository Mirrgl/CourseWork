#include "sim/Config.hpp"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

namespace sim {

static std::string joinKeys(const std::set<std::string>& keys) {
    std::ostringstream oss;
    bool first = true;
    for (const auto& k : keys) {
        if (!first) oss << ", ";
        first = false;
        oss << k;
    }
    return oss.str();
}

static void ensureNoUnknownKeys(
    const nlohmann::json& obj,
    const std::set<std::string>& allowed,
    const std::string& where
) {
    if (!obj.is_object()) {
        throw std::runtime_error("Ожидался объект JSON в '" + where + "'");
    }

    std::set<std::string> unknown;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        const std::string key = it.key();
        if (allowed.find(key) == allowed.end()) {
            unknown.insert(key);
        }
    }

    if (!unknown.empty()) {
        throw std::runtime_error(
            "В конфиге обнаружены неизвестные поля в '" + where + "': " + joinKeys(unknown)
        );
    }
}

static void validateConfigOrThrow(const SimulationConfig& cfg) {
    auto fail = [](const std::string& msg) {
        throw std::runtime_error("Некорректный конфиг: " + msg);
    };

    if (cfg.panicSpeed <= 0)  fail("panicSpeed должен быть > 0");
    if (cfg.heroSpeed <= 0)   fail("heroSpeed должен быть > 0");
    if (cfg.helperSpeed <= 0) fail("helperSpeed должен быть > 0");

    if (cfg.maxHealth <= 0) fail("maxHealth должен быть > 0");

    if (cfg.smokeDamageRate < 0) fail("smokeDamageRate должен быть >= 0");
    if (cfg.fireDamageRate < 0)  fail("fireDamageRate должен быть >= 0");
    if (cfg.smokeSpreadRate < 0) fail("smokeSpreadRate должен быть >= 0");
    if (cfg.smokeDissipationRate < 0) fail("smokeDissipationRate должен быть >= 0");

    const auto& ft = cfg.fireThresholds;
    if (!(ft.weak <= ft.moderate && ft.moderate <= ft.strong &&
          ft.strong <= ft.extreme && ft.extreme <= ft.deadly)) {
        fail("fireThresholds должны быть упорядочены: weak <= moderate <= strong <= extreme <= deadly");
    }

    const auto& st = cfg.smokeThresholds;
    if (!(st.light <= st.moderate && st.moderate <= st.heavy && st.heavy <= st.extreme)) {
        fail("smokeThresholds должны быть упорядочены: light <= moderate <= heavy <= extreme");
    }

    if (cfg.heroBehavior.searchRadius <= 0) fail("heroBehavior.searchRadius должен быть > 0");
    if (cfg.heroBehavior.retargetIntervalSec <= 0) fail("heroBehavior.retargetIntervalSec должен быть > 0");
    if (cfg.heroBehavior.workingRange <= 0) fail("heroBehavior.workingRange должен быть > 0");
    if (cfg.heroBehavior.extinguisherChargeRate <= 0) fail("heroBehavior.extinguisherChargeRate должен быть > 0");
    if (cfg.heroBehavior.blockedFiresResetThreshold <= 0) fail("heroBehavior.blockedFiresResetThreshold должен быть > 0");

    if (cfg.helperBehavior.retargetIntervalSec <= 0) fail("helperBehavior.retargetIntervalSec должен быть > 0");
    if (cfg.helperBehavior.assistDistanceMin < 0) fail("helperBehavior.assistDistanceMin должен быть >= 0");
    if (cfg.helperBehavior.assistDistanceMax <= 0) fail("helperBehavior.assistDistanceMax должен быть > 0");
    if (cfg.helperBehavior.assistDistanceMin > cfg.helperBehavior.assistDistanceMax)
        fail("helperBehavior.assistDistanceMin не может быть больше assistDistanceMax");

    if (cfg.helperBehavior.damageReduction < 0 || cfg.helperBehavior.damageReduction > 1)
        fail("helperBehavior.damageReduction должен быть в диапазоне [0..1]");

    if (cfg.extinguisherPower < 0)  fail("extinguisherPower должен быть >= 0");
    if (cfg.extinguisherRadius < 0) fail("extinguisherRadius должен быть >= 0");
    if (cfg.sprinklerPower < 0)     fail("sprinklerPower должен быть >= 0");
    if (cfg.sprinklerRadius < 0)    fail("sprinklerRadius должен быть >= 0");

    if (cfg.pathFirePenalty < 0)  fail("pathFirePenalty должен быть >= 0");
    if (cfg.pathSmokePenalty < 0) fail("pathSmokePenalty должен быть >= 0");
}

void saveConfigToJsonFile(const SimulationConfig& cfg, const std::string& path) {
    json j;
    
    j["panicSpeed"] = cfg.panicSpeed;
    j["heroSpeed"] = cfg.heroSpeed;
    j["helperSpeed"] = cfg.helperSpeed;
    
    j["maxHealth"] = cfg.maxHealth;
    j["smokeDamageRate"] = cfg.smokeDamageRate;
    j["fireDamageRate"] = cfg.fireDamageRate;

    j["fireThresholds"]["weak"] = cfg.fireThresholds.weak;
    j["fireThresholds"]["moderate"] = cfg.fireThresholds.moderate;
    j["fireThresholds"]["strong"] = cfg.fireThresholds.strong;
    j["fireThresholds"]["extreme"] = cfg.fireThresholds.extreme;
    j["fireThresholds"]["deadly"] = cfg.fireThresholds.deadly;
    j["fireSpeedPenaltyDivisor"] = cfg.fireSpeedPenaltyDivisor;
    j["fireMinSpeedFactor"] = cfg.fireMinSpeedFactor;
    
    j["smokeThresholds"]["light"] = cfg.smokeThresholds.light;
    j["smokeThresholds"]["moderate"] = cfg.smokeThresholds.moderate;
    j["smokeThresholds"]["heavy"] = cfg.smokeThresholds.heavy;
    j["smokeThresholds"]["extreme"] = cfg.smokeThresholds.extreme;
    j["smokeSpreadRate"] = cfg.smokeSpreadRate;
    j["smokeDissipationRate"] = cfg.smokeDissipationRate;
    j["smokeSpeedPenaltyDivisor"] = cfg.smokeSpeedPenaltyDivisor;
    j["smokeMinSpeedFactor"] = cfg.smokeMinSpeedFactor;
    
    j["fireSpreadRate"] = cfg.fireSpreadRate;
    j["fireDecayRate"] = cfg.fireDecayRate;
    j["fireMax"] = cfg.fireMax;
    j["fireEps"] = cfg.fireEps;
    
    j["smokeMax"] = cfg.smokeMax;
    j["smokeGenerationRate"] = cfg.smokeGenerationRate;
    j["smokeDissipationRadius"] = cfg.smokeDissipationRadius;
    j["smokeOverflowEps"] = cfg.smokeOverflowEps;
    j["smokeClearThreshold"] = cfg.smokeClearThreshold;
    j["smokeBurningThreshold"] = cfg.smokeBurningThreshold;
    
    j["heroBehavior"]["searchRadius"] = cfg.heroBehavior.searchRadius;
    j["heroBehavior"]["retargetIntervalSec"] = cfg.heroBehavior.retargetIntervalSec;
    j["heroBehavior"]["blockedFiresResetThreshold"] = cfg.heroBehavior.blockedFiresResetThreshold;
    j["heroBehavior"]["workingRange"] = cfg.heroBehavior.workingRange;
    j["heroBehavior"]["extinguisherChargeRate"] = cfg.heroBehavior.extinguisherChargeRate;
    j["heroBehavior"]["workingRangeTolerance"] = cfg.heroBehavior.workingRangeTolerance;
    
    j["helperBehavior"]["retargetIntervalSec"] = cfg.helperBehavior.retargetIntervalSec;
    j["helperBehavior"]["assistDistanceMin"] = cfg.helperBehavior.assistDistanceMin;
    j["helperBehavior"]["assistDistanceMax"] = cfg.helperBehavior.assistDistanceMax;
    j["helperBehavior"]["damageReduction"] = cfg.helperBehavior.damageReduction;
    j["helperBehavior"]["tooCloseThreshold"] = cfg.helperBehavior.tooCloseThreshold;
    j["helperBehavior"]["priorities"]["inFire"] = cfg.helperBehavior.priorities.inFire;
    j["helperBehavior"]["priorities"]["nearStrongFire"] = cfg.helperBehavior.priorities.nearStrongFire;
    j["helperBehavior"]["priorities"]["nearFire"] = cfg.helperBehavior.priorities.nearFire;
    j["helperBehavior"]["priorities"]["inSmoke"] = cfg.helperBehavior.priorities.inSmoke;
    j["helperBehavior"]["priorities"]["lowDanger"] = cfg.helperBehavior.priorities.lowDanger;
    j["helperBehavior"]["distancePenaltyCritical"] = cfg.helperBehavior.distancePenaltyCritical;
    j["helperBehavior"]["distancePenaltyNormal"] = cfg.helperBehavior.distancePenaltyNormal;
    
    j["extinguisherPower"] = cfg.extinguisherPower;
    j["extinguisherRadius"] = cfg.extinguisherRadius;
    j["sprinklerPower"] = cfg.sprinklerPower;
    j["sprinklerRadius"] = cfg.sprinklerRadius;
    j["sprinklerTriggerTemp"] = cfg.sprinklerTriggerTemp;
    
    j["pathFirePenalty"] = cfg.pathFirePenalty;
    j["pathSmokePenalty"] = cfg.pathSmokePenalty;
    j["pathMaxFireIntensity"] = cfg.pathMaxFireIntensity;
    j["pathMaxSmokeDensity"] = cfg.pathMaxSmokeDensity;
    
    std::ofstream file(path);
    if (file.is_open()) {
        file << j.dump(4);
    } else {
        std::cerr << "Не удалось сохранить конфиг: " << path << std::endl;
    }
}

SimulationConfig loadConfigFromJsonFile(const std::string& path) {
    SimulationConfig cfg;

    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть конфиг: " + path);
    }

    json j;
    try {
        file >> j;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("Не удалось прочитать JSON: ") + e.what());
    }

    static const std::set<std::string> allowedRoot = {
        // speeds
        "panicSpeed", "heroSpeed", "helperSpeed",

        // health / damage / movement
        "maxHealth",
        "smokeDamageRate", "fireDamageRate",

        // thresholds & movement penalties
        "fireThresholds", "smokeThresholds",
        "fireSpeedPenaltyDivisor", "fireMinSpeedFactor",
        "smokeSpeedPenaltyDivisor", "smokeMinSpeedFactor",

        // smoke transport
        "smokeSpreadRate", "smokeDissipationRate",

        // fire physics
        "fireSpreadRate", "fireDecayRate",
        "fireMax", "fireEps",

        // smoke physics
        "smokeMax", "smokeGenerationRate",
        "smokeDissipationRadius",
        "smokeOverflowEps", "smokeClearThreshold", "smokeBurningThreshold",

        // behaviors
        "heroBehavior", "helperBehavior",

        // extinguishing systems
        "extinguisherPower", "extinguisherRadius",
        "sprinklerPower", "sprinklerRadius", "sprinklerTriggerTemp",

        // pathfinding
        "pathFirePenalty", "pathSmokePenalty",
        "pathMaxFireIntensity", "pathMaxSmokeDensity"
    };

    ensureNoUnknownKeys(j, allowedRoot, "root");

    #define LOAD_IF_EXISTS(field, key) \
        if (j.contains(key)) cfg.field = j.at(key).get<decltype(cfg.field)>()

    LOAD_IF_EXISTS(fireSpreadRate, "fireSpreadRate");
    LOAD_IF_EXISTS(fireDecayRate, "fireDecayRate");
    LOAD_IF_EXISTS(fireMax, "fireMax");
    LOAD_IF_EXISTS(fireEps, "fireEps");

    LOAD_IF_EXISTS(smokeMax, "smokeMax");
    LOAD_IF_EXISTS(smokeGenerationRate, "smokeGenerationRate");
    LOAD_IF_EXISTS(smokeDissipationRadius, "smokeDissipationRadius");
    LOAD_IF_EXISTS(smokeOverflowEps, "smokeOverflowEps");
    LOAD_IF_EXISTS(smokeClearThreshold, "smokeClearThreshold");
    LOAD_IF_EXISTS(smokeBurningThreshold, "smokeBurningThreshold");
    if (j.contains("fireThresholds")) {
        static const std::set<std::string> allowedFire = {
            "weak", "moderate", "strong", "extreme", "deadly"
        };
        ensureNoUnknownKeys(j.at("fireThresholds"), allowedFire, "fireThresholds");
    }

    // smokeThresholds
    if (j.contains("smokeThresholds")) {
        static const std::set<std::string> allowedSmoke = {
            "light", "moderate", "heavy", "extreme"
        };
        ensureNoUnknownKeys(j.at("smokeThresholds"), allowedSmoke, "smokeThresholds");
    }

    // heroBehavior
    if (j.contains("heroBehavior")) {
        static const std::set<std::string> allowedHero = {
            "searchRadius", "retargetIntervalSec", "blockedFiresResetThreshold",
            "workingRange", "workingRangeTolerance",
            "extinguisherChargeRate", "extinguisherSafetyRadius", "minHealthMargin"
        };
        ensureNoUnknownKeys(j.at("heroBehavior"), allowedHero, "heroBehavior");
    }

    // helperBehavior
    if (j.contains("helperBehavior")) {
        static const std::set<std::string> allowedHelper = {
            "retargetIntervalSec", "assistDistanceMin", "assistDistanceMax",
            "tooCloseThreshold", "damageReduction",
            "priorities", "distancePenaltyCritical", "distancePenaltyNormal"
        };
        ensureNoUnknownKeys(j.at("helperBehavior"), allowedHelper, "helperBehavior");

        // helperBehavior.priorities
        const auto& hlp = j.at("helperBehavior");
        if (hlp.contains("priorities")) {
            static const std::set<std::string> allowedPr = {
                "inFire", "nearStrongFire", "nearFire", "inSmoke", "lowDanger"
            };
            ensureNoUnknownKeys(hlp.at("priorities"), allowedPr, "helperBehavior.priorities");
        }
    }

    LOAD_IF_EXISTS(panicSpeed, "panicSpeed");
    LOAD_IF_EXISTS(heroSpeed, "heroSpeed");
    LOAD_IF_EXISTS(helperSpeed, "helperSpeed");

    LOAD_IF_EXISTS(maxHealth, "maxHealth");
    LOAD_IF_EXISTS(smokeDamageRate, "smokeDamageRate");
    LOAD_IF_EXISTS(fireDamageRate, "fireDamageRate");
    LOAD_IF_EXISTS(smokeDissipationRate, "smokeDissipationRate");
    LOAD_IF_EXISTS(fireSpeedPenaltyDivisor, "fireSpeedPenaltyDivisor");
    LOAD_IF_EXISTS(fireMinSpeedFactor, "fireMinSpeedFactor");
    LOAD_IF_EXISTS(smokeSpreadRate, "smokeSpreadRate");
    LOAD_IF_EXISTS(smokeSpeedPenaltyDivisor, "smokeSpeedPenaltyDivisor");
    LOAD_IF_EXISTS(smokeMinSpeedFactor, "smokeMinSpeedFactor");

    if (j.contains("fireThresholds")) {
        auto& ft = j["fireThresholds"];
        if (ft.contains("weak")) cfg.fireThresholds.weak = ft.at("weak").get<decltype(cfg.fireThresholds.weak)>();
        if (ft.contains("moderate")) cfg.fireThresholds.moderate = ft.at("moderate").get<decltype(cfg.fireThresholds.moderate)>();
        if (ft.contains("strong")) cfg.fireThresholds.strong = ft.at("strong").get<decltype(cfg.fireThresholds.strong)>();
        if (ft.contains("extreme")) cfg.fireThresholds.extreme = ft.at("extreme").get<decltype(cfg.fireThresholds.extreme)>();
        if (ft.contains("deadly")) cfg.fireThresholds.deadly = ft.at("deadly").get<decltype(cfg.fireThresholds.deadly)>();
    }

    if (j.contains("smokeThresholds")) {
        auto& st = j["smokeThresholds"];
        if (st.contains("light")) cfg.smokeThresholds.light = st.at("light").get<decltype(cfg.smokeThresholds.light)>();
        if (st.contains("moderate")) cfg.smokeThresholds.moderate = st.at("moderate").get<decltype(cfg.smokeThresholds.moderate)>();
        if (st.contains("heavy")) cfg.smokeThresholds.heavy = st.at("heavy").get<decltype(cfg.smokeThresholds.heavy)>();
        if (st.contains("extreme")) cfg.smokeThresholds.extreme = st.at("extreme").get<decltype(cfg.smokeThresholds.extreme)>();
    }

    if (j.contains("heroBehavior")) {
        auto& hb = j["heroBehavior"];
        if (hb.contains("searchRadius")) cfg.heroBehavior.searchRadius = hb.at("searchRadius").get<decltype(cfg.heroBehavior.searchRadius)>();
        if (hb.contains("retargetIntervalSec")) cfg.heroBehavior.retargetIntervalSec = hb.at("retargetIntervalSec").get<decltype(cfg.heroBehavior.retargetIntervalSec)>();
        if (hb.contains("blockedFiresResetThreshold")) cfg.heroBehavior.blockedFiresResetThreshold = hb.at("blockedFiresResetThreshold").get<decltype(cfg.heroBehavior.blockedFiresResetThreshold)>();
        if (hb.contains("workingRange")) cfg.heroBehavior.workingRange = hb.at("workingRange").get<decltype(cfg.heroBehavior.workingRange)>();
        if (hb.contains("extinguisherChargeRate")) cfg.heroBehavior.extinguisherChargeRate = hb.at("extinguisherChargeRate").get<decltype(cfg.heroBehavior.extinguisherChargeRate)>();
        if (hb.contains("workingRangeTolerance")) cfg.heroBehavior.workingRangeTolerance = hb.at("workingRangeTolerance").get<decltype(cfg.heroBehavior.workingRangeTolerance)>();
    }

    if (j.contains("helperBehavior")) {
        auto& hlp = j["helperBehavior"];
        if (hlp.contains("retargetIntervalSec")) cfg.helperBehavior.retargetIntervalSec = hlp.at("retargetIntervalSec").get<decltype(cfg.helperBehavior.retargetIntervalSec)>();
        if (hlp.contains("assistDistanceMin")) cfg.helperBehavior.assistDistanceMin = hlp.at("assistDistanceMin").get<decltype(cfg.helperBehavior.assistDistanceMin)>();
        if (hlp.contains("assistDistanceMax")) cfg.helperBehavior.assistDistanceMax = hlp.at("assistDistanceMax").get<decltype(cfg.helperBehavior.assistDistanceMax)>();
        if (hlp.contains("damageReduction")) cfg.helperBehavior.damageReduction = hlp.at("damageReduction").get<decltype(cfg.helperBehavior.damageReduction)>();
        if (hlp.contains("tooCloseThreshold")) cfg.helperBehavior.tooCloseThreshold = hlp.at("tooCloseThreshold").get<decltype(cfg.helperBehavior.tooCloseThreshold)>();
        if (hlp.contains("distancePenaltyCritical")) cfg.helperBehavior.distancePenaltyCritical = hlp.at("distancePenaltyCritical").get<decltype(cfg.helperBehavior.distancePenaltyCritical)>();
        if (hlp.contains("distancePenaltyNormal")) cfg.helperBehavior.distancePenaltyNormal = hlp.at("distancePenaltyNormal").get<decltype(cfg.helperBehavior.distancePenaltyNormal)>();

        if (hlp.contains("priorities")) {
            auto& pr = hlp["priorities"];
            if (pr.contains("inFire")) cfg.helperBehavior.priorities.inFire = pr.at("inFire").get<decltype(cfg.helperBehavior.priorities.inFire)>();
            if (pr.contains("nearStrongFire")) cfg.helperBehavior.priorities.nearStrongFire = pr.at("nearStrongFire").get<decltype(cfg.helperBehavior.priorities.nearStrongFire)>();
            if (pr.contains("nearFire")) cfg.helperBehavior.priorities.nearFire = pr.at("nearFire").get<decltype(cfg.helperBehavior.priorities.nearFire)>();
            if (pr.contains("inSmoke")) cfg.helperBehavior.priorities.inSmoke = pr.at("inSmoke").get<decltype(cfg.helperBehavior.priorities.inSmoke)>();
            if (pr.contains("lowDanger")) cfg.helperBehavior.priorities.lowDanger = pr.at("lowDanger").get<decltype(cfg.helperBehavior.priorities.lowDanger)>();
        }
    }

    LOAD_IF_EXISTS(extinguisherPower, "extinguisherPower");
    LOAD_IF_EXISTS(extinguisherRadius, "extinguisherRadius");
    LOAD_IF_EXISTS(sprinklerPower, "sprinklerPower");
    LOAD_IF_EXISTS(sprinklerRadius, "sprinklerRadius");
    LOAD_IF_EXISTS(sprinklerTriggerTemp, "sprinklerTriggerTemp");

    LOAD_IF_EXISTS(pathFirePenalty, "pathFirePenalty");
    LOAD_IF_EXISTS(pathSmokePenalty, "pathSmokePenalty");
    LOAD_IF_EXISTS(pathMaxFireIntensity, "pathMaxFireIntensity");
    LOAD_IF_EXISTS(pathMaxSmokeDensity, "pathMaxSmokeDensity");

    #undef LOAD_IF_EXISTS

    validateConfigOrThrow(cfg);

    return cfg;
}

}
