#pragma once

#include <QDialog>
#include <QDoubleSpinBox>
#include <QSpinBox>

#include "sim/Config.hpp"

class ConfigDialog : public QDialog {
    Q_OBJECT
public:
    explicit ConfigDialog(const sim::SimulationConfig& config, QWidget* parent = nullptr);
    sim::SimulationConfig getConfig() const;

private:
    void setupUI();
    void applyConfigToUi(const sim::SimulationConfig& cfg);

    sim::SimulationConfig m_config;

    // Люди
    QDoubleSpinBox* m_panicSpeed{};
    QDoubleSpinBox* m_heroSpeed{};
    QDoubleSpinBox* m_helperSpeed{};
    QDoubleSpinBox* m_smokeDamageRate{};
    QDoubleSpinBox* m_fireDamageRate{};

    // Огонь
    QDoubleSpinBox* m_fireSpreadRate{};
    QDoubleSpinBox* m_fireDecayRate{};

    // Дым (старые/новые)
    QDoubleSpinBox* m_smokeSpreadRate{};
    QDoubleSpinBox* m_smokeDissipationRate{};

    // Тушение
    QDoubleSpinBox* m_extPower{};
    QDoubleSpinBox* m_extRadius{};
    QDoubleSpinBox* m_sprPower{};
    QDoubleSpinBox* m_sprRadius{};
    QDoubleSpinBox* m_sprTrigger{};
};
