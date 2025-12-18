#pragma once

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QPixmap>
#include <unordered_map>
#include "sim/Constants.hpp"
#include "sim/Simulation.hpp"
#include "sim/Types.hpp"
#include "sim/Config.hpp"

enum class EditMode {
    Walls,
    Exits,
    PeoplePanic,
    PeopleHero,
    PeopleHelper,
    Extinguishers,
    Sprinklers,
    Ignite
};  

class SimulationWidget : public QWidget {
    Q_OBJECT

public:
    SimulationWidget(sim::Simulation& simulation, QWidget* parent = nullptr);

    void setEditMode(EditMode mode) { m_editMode = mode; }
    EditMode editMode() const { return m_editMode; }

    void toggleRunning();
    bool isRunning() const { return m_running; }

    void setTimeScale(float scale) { m_timeScale = scale; }
    float timeScale() const { return m_timeScale; }

    void resetSimulation();
    void clearSimulation();

signals:
    void statsUpdated(int alive, int dead, int evacuated);
    void editModeChanged(EditMode mode);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void updateSimulation();

private:
    QPixmap m_firePixmap;
    bool m_firePixmapOk = false;

    QPixmap m_panicPixmap;
    bool m_panicPixmapOk = false;

    QPixmap m_heroPixmap;
    bool m_heroPixmapOk = false;

    QPixmap m_helperPixmap;
    bool m_helperPixmapOk = false;

    QPixmap m_smokePixmap;
    bool m_smokePixmapOk = false;

    QPixmap m_extinguisherPixmap;
    bool m_extinguisherPixmapOk = false;

    QPixmap m_sprinklerPixmap;
    bool m_sprinklerPixmapOk = false;

    QPixmap m_deadBodyPixmap;
    bool m_deadBodyPixmapOk{false};

    sim::Simulation& m_sim;
    
    QTimer m_updateTimer;
    QElapsedTimer m_elapsedTimer;
    
    EditMode m_editMode{EditMode::Walls};
    bool m_running{false};
    float m_timeScale{1.0f};
    int m_nextPersonId{0};
    
    const int m_cellSize{20};

    std::unordered_map<int, sim::Vec2i> m_prevPositions;

    sim::SimulationState m_cachedState{};
    bool m_hasCachedState{false};

    void refreshState(); // helper

    bool m_isDrawing{false};              // Флаг: идёт ли рисование
    Qt::MouseButton m_drawButton{Qt::NoButton};  // Какая кнопка зажата
    sim::Vec2i m_lastDrawnCell{-1, -1};   // Последняя обработанная клетка
};
