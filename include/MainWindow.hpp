#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QGroupBox>
#include "SimulationWidget.hpp"
#include "sim/Simulation.hpp"
#include "ConfigDialog.hpp"
#include "sim/Scenario.hpp"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() = default;

private slots:
    void onConfigClicked();
    void onStartPauseClicked();
    void onResetClicked();
    void onSaveClicked();
    void onLoadClicked();
    void onTimeScaleChanged(int value);
    void onStatsUpdated(int alive, int dead, int evacuated);
    void onModeChanged();
    void onEditModeChangedByKey(EditMode mode);
    void saveScenario();
    void loadScenario();

private:
    void applyDarkTheme();
    void setupUI();
    void setupMenuBar();
    void setupStatusBar();
    void createRightPanel();

    sim::Scenario m_initialScenario;
    bool m_hasInitialScenario{false};

    // Симуляция
    sim::SimulationConfig m_config;
    sim::Simulation m_simulation;
    SimulationWidget* m_simWidget;

    // UI элементы
    QPushButton* m_startPauseBtn;
    QPushButton* m_resetBtn;
    QLabel* m_statsLabel;
    QLabel* m_timeScaleLabel;
    QSlider* m_timeScaleSlider;
    
    QButtonGroup* m_modeGroup;
    QLabel* m_currentModeLabel;

    // Режимы редактирования
    QRadioButton* m_modeWalls;
    QRadioButton* m_modeExits;
    QRadioButton* m_modePanic;
    QRadioButton* m_modeHero;
    QRadioButton* m_modeHelper;
    QRadioButton* m_modeExt;
    QRadioButton* m_modeSpr;
    QRadioButton* m_modeIgnite;
};
