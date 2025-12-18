#include "SimulationWidget.hpp"
#include "sim/Constants.hpp"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMessageBox>

SimulationWidget::SimulationWidget(sim::Simulation& simulation, QWidget* parent)
    : QWidget(parent)
    , m_sim(simulation)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(m_sim.width() * m_cellSize, m_sim.height() * m_cellSize);
    
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(45, 45, 45));  // тёмно-серый
    setPalette(pal);
    
    connect(&m_updateTimer, &QTimer::timeout, this, &SimulationWidget::updateSimulation);
    m_updateTimer.start(16);
    m_elapsedTimer.start();

    m_firePixmapOk = m_firePixmap.load(":/FireA.png");
    m_panicPixmapOk = m_panicPixmap.load(":/Panic.png");
    m_heroPixmapOk  = m_heroPixmap.load(":/Hero.png");
    m_smokePixmapOk = m_smokePixmap.load(":/Smoke.png");
    m_extinguisherPixmapOk = m_extinguisherPixmap.load(":/GunFire.png");
    m_sprinklerPixmapOk = m_sprinklerPixmap.load(":/CeilingPopper.png");
    m_deadBodyPixmapOk = m_deadBodyPixmap.load(":/DeadBody.png");
    m_helperPixmapOk = m_helperPixmap.load(":/Helper.png");

    refreshState();
}

void SimulationWidget::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    
    if (!m_hasCachedState) {
        refreshState();
    }
    const auto& state = m_cachedState;
    
    for (const auto& c : state.cells) {
        QRectF rect(c.x * m_cellSize, c.y * m_cellSize, m_cellSize - 1, m_cellSize - 1);
        QColor col;
        
        if (c.cellType == static_cast<int>(sim::CellType::Wall)) {
            col = QColor(150, 150, 150);
        } 
        else if (c.cellType == static_cast<int>(sim::CellType::Exit)) {
            col = QColor(0, 200, 0);
        } 
        else {
            col = QColor(50, 50, 50);
        }
        
        painter.fillRect(rect, col);
    }

    if (m_firePixmapOk) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        
        for (const auto& c : state.cells) {
            if (c.fireIntensity <= sim::Visual::FIRE_MIN_INTENSITY) continue;
            
            float t = std::clamp(c.fireIntensity / 100.0f, 0.0f, 1.0f);
            float scale = sim::Visual::FIRE_MIN_SCALE + (sim::Visual::FIRE_MAX_SCALE - sim::Visual::FIRE_MIN_SCALE) * t;
            float size = m_cellSize * scale;
            float cx = (c.x + 0.5f) * m_cellSize;
            float cy = (c.y + 0.5f) * m_cellSize;
            QRectF dst(cx - size * 0.5f, cy - size * 0.5f, size, size);
            
            painter.save();
            painter.drawPixmap(dst, m_firePixmap,
                QRectF(0.0, 0.0, m_firePixmap.width(), m_firePixmap.height()));
            painter.setCompositionMode(QPainter::CompositionMode_Multiply);
            painter.fillRect(dst, QColor(120, 120, 120, 100));
            painter.restore();
        }
    }
    
    if (m_smokePixmapOk) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        
        for (const auto& c : state.cells) {
            if (c.smokeDensity <= 1.0f) continue;
            
            float t = std::clamp(c.smokeDensity / 100.0f, 0.0f, 1.0f);
            float scale = sim::Visual::SMOKE_MIN_SCALE + (sim::Visual::SMOKE_MAX_SCALE - sim::Visual::SMOKE_MIN_SCALE) * t;
            float size = m_cellSize * scale;
            float cx = (c.x + 0.5f) * m_cellSize;
            float cy = (c.y + 0.5f) * m_cellSize;
            QRectF dst(cx - size * 0.5f, cy - size * 0.5f, size, size);
            
            painter.save();
            painter.drawPixmap(dst, m_smokePixmap, QRectF(0, 0, m_smokePixmap.width(), m_smokePixmap.height()));
            painter.restore();
        }
    }

    painter.setPen(QPen(QColor(120, 120, 120), 0.5));
    for (int x = 0; x <= state.width; ++x) {
        painter.drawLine(x * m_cellSize, 0, x * m_cellSize, state.height * m_cellSize);
    }
    for (int y = 0; y <= state.height; ++y) {
        painter.drawLine(0, y * m_cellSize, state.width * m_cellSize, y * m_cellSize);
    }
    
    for (const auto& e : state.extinguishers) {
        QPointF center((e.x + 0.5f) * m_cellSize, (e.y + 0.5f) * m_cellSize);

        const float size = m_cellSize * 1.2f;
        QRectF dst(center.x() - size * 0.5f, center.y() - size * 0.5f, size, size);

        painter.save();
        
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.drawPixmap(dst, m_extinguisherPixmap, QRectF(0, 0, m_extinguisherPixmap.width(), m_extinguisherPixmap.height()));
        
        painter.restore();
    }
    
    for (const auto& sp : state.sprinklers) {
        float cx = (sp.x + 0.5f) * m_cellSize;
        float cy = (sp.y + 0.5f) * m_cellSize;

        float size = m_cellSize * 0.55f;

        QRectF dst(cx - size * 0.5f, cy - size * 0.5f, size, size);

        painter.save();
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        painter.setOpacity(sp.active ? 1.0 : 0.55);

        painter.drawPixmap(dst, m_sprinklerPixmap, QRectF(0, 0, m_sprinklerPixmap.width(), m_sprinklerPixmap.height()));
        painter.restore();
    }
    
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& p : state.people) {
        QPointF center((p.x + 0.5f) * m_cellSize, (p.y + 0.5f) * m_cellSize);
        bool drawn = false;

        if (p.state == static_cast<int>(sim::PersonState::Dead) &&
            m_deadBodyPixmapOk && !m_deadBodyPixmap.isNull())
        {
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const float size = m_cellSize * 2.0f;  // Размер тела
            QRectF dst(center.x() - size * 0.5f, center.y() - size * 0.5f, size, size);
            painter.drawPixmap(dst, m_deadBodyPixmap, 
                            QRectF(0, 0, m_deadBodyPixmap.width(), m_deadBodyPixmap.height()));
            drawn = true;
        }

        if (p.state == static_cast<int>(sim::PersonState::Alive) &&
            p.behaviorType == static_cast<int>(sim::BehaviorType::Panic) &&
            m_panicPixmapOk && !m_panicPixmap.isNull())
        {
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const float size = m_cellSize * 1.2f;
            QRectF dst(center.x() - size * 0.5f, center.y() - size * 0.7f, size, size);
            painter.drawPixmap(dst, m_panicPixmap, QRectF(0, 0, m_panicPixmap.width(), m_panicPixmap.height()));
            drawn = true;
        }

        if (!drawn &&
            p.state == static_cast<int>(sim::PersonState::Alive) &&
            p.behaviorType == static_cast<int>(sim::BehaviorType::Hero) &&
            m_heroPixmapOk && !m_heroPixmap.isNull())
        {
            const float size = m_cellSize * 1.2f;
            QRectF dst(center.x() - size * 0.5f, center.y() - size * 0.7f, size, size);
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.drawPixmap(dst, m_heroPixmap, QRectF(0, 0, m_heroPixmap.width(), m_heroPixmap.height()));
            drawn = true;
        }

        if (!drawn &&
            p.state == static_cast<int>(sim::PersonState::Alive) &&
            p.behaviorType == static_cast<int>(sim::BehaviorType::Helper) &&
            m_helperPixmapOk && !m_helperPixmap.isNull())
        {
            const float size = m_cellSize * 1.2f;
            QRectF dst(center.x() - size * 0.5f, center.y() - size * 0.7f, size, size);
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.drawPixmap(dst, m_helperPixmap, 
                            QRectF(0, 0, m_helperPixmap.width(), m_helperPixmap.height()));
            drawn = true;
        }

        if (!drawn) {
            QColor col;

            if (p.state == static_cast<int>(sim::PersonState::Dead)) col = Qt::red;
            else if (p.state == static_cast<int>(sim::PersonState::Evacuated)) col = Qt::blue;
            else {
                switch (sim::BehaviorType(p.behaviorType)) {
                case sim::BehaviorType::Panic: col = Qt::white; break;
                case sim::BehaviorType::Hero: col = Qt::cyan; break;
                case sim::BehaviorType::Helper: col = Qt::yellow; break;
                }
            }

            painter.setBrush(col);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(center, m_cellSize * 0.4f, m_cellSize * 0.4f);
        }

        if (p.state == static_cast<int>(sim::PersonState::Alive)) {
            float healthRatio = p.health / 100.0f;
            
            float barWidth = m_cellSize * 0.8f;
            float barHeight = 4.0f;
            float barX = center.x() - barWidth / 2;
            float barY = center.y() - m_cellSize * 1.2f;
            
            QRectF barBg(barX, barY, barWidth, barHeight);
            painter.fillRect(barBg, QColor(0, 0, 0, 180));
            
            QColor healthColor;
            if (healthRatio > 0.7f) {
                healthColor = Qt::green;
            } else if (healthRatio > 0.4f) {
                healthColor = QColor(255, 165, 0);
            } else {
                healthColor = Qt::red;
            }
            
            QRectF barFill(barX, barY, barWidth * healthRatio, barHeight);
            painter.fillRect(barFill, healthColor);
        }
    }
    
    painter.setRenderHint(QPainter::Antialiasing, true);
    int legendX = width() - 200;
    int legendY = 10;
    int itemHeight = 25;

    QRectF legendBg(legendX - 5, legendY - 5, 195, itemHeight * 9 + 10);
    painter.fillRect(legendBg, QColor(45, 45, 45, 230));

    painter.setPen(QPen(QColor(100, 100, 100), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(legendBg);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(legendX, legendY + 15, "Легенда:");
    legendY += itemHeight;
    painter.setFont(QFont("Arial", 9));

    auto drawLegendItem = [&](const QColor& color, const QString& text, bool isCircle = false) {
        if (isCircle) {
            painter.setBrush(color);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(QPointF(legendX + 8, legendY + 8), 6, 6);
        } else {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(Qt::NoPen);
            painter.fillRect(legendX, legendY + 2, 16, 16, color);
        }
        painter.setBrush(Qt::NoBrush);
        painter.setPen(Qt::white);
        painter.drawText(legendX + 25, legendY + 14, text);
        legendY += itemHeight;
    };

    auto drawLegendPngItem = [&](const QPixmap& pm, bool ok, const QString& text) {
        const int iconSize = 16;
        const int iconX = legendX;
        const int iconY = legendY + 2;

        if (ok && !pm.isNull()) {
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.drawPixmap(QRectF(iconX, iconY, iconSize, iconSize),
                            pm,
                            QRectF(0, 0, pm.width(), pm.height()));
        } else {
            painter.fillRect(QRectF(iconX, iconY, iconSize, iconSize), Qt::white);
        }

        painter.setBrush(Qt::NoBrush);
        painter.setPen(Qt::white);
        painter.drawText(legendX + 25, legendY + 14, text);

        legendY += itemHeight;
    };

    drawLegendItem(QColor(150, 150, 150), "Стена", false);
    drawLegendItem(Qt::green, "Выход", false);
    drawLegendPngItem(m_firePixmap, m_firePixmapOk, "Огонь");
    drawLegendPngItem(m_panicPixmap, m_panicPixmapOk, "Паника");
    drawLegendPngItem(m_heroPixmap, m_heroPixmapOk, "Герой");
    drawLegendPngItem(m_helperPixmap, m_helperPixmapOk, "Помощник");
    drawLegendPngItem(m_extinguisherPixmap, m_extinguisherPixmapOk, "Огнетушитель");
    drawLegendPngItem(m_sprinklerPixmap, m_sprinklerPixmapOk, "Распылитель");
}

void SimulationWidget::updateSimulation() {
    float dt = m_elapsedTimer.restart() / 1000.0f;

    if (m_running) {
        m_sim.step(dt * m_timeScale);
    }

    refreshState();

    int alive = 0, dead = 0, evacuated = 0;
    for (const auto& p : m_cachedState.people) {
        if (p.state == static_cast<int>(sim::PersonState::Alive)) ++alive;
        else if (p.state == static_cast<int>(sim::PersonState::Dead)) ++dead;
        else if (p.state == static_cast<int>(sim::PersonState::Evacuated)) ++evacuated;
    }
    emit statsUpdated(alive, dead, evacuated);

    update();
}

void SimulationWidget::mousePressEvent(QMouseEvent* event) {
    int mx = event->pos().x() / m_cellSize;
    int my = event->pos().y() / m_cellSize;
    
    if (mx < 0 || mx >= m_sim.width() || my < 0 || my >= m_sim.height()) return;
    
    m_isDrawing = true;
    m_drawButton = event->button();
    m_lastDrawnCell = sim::Vec2i{mx, my};

    if (event->button() == Qt::LeftButton) {
        bool needsCheck = (m_editMode != EditMode::Ignite);

        if (needsCheck && m_sim.isCellOccupied(mx, my)) {
            QString reason = QString::fromStdString(m_sim.getOccupancyReason(mx, my));
            QMessageBox::warning(this, "Невозможно установить объект", reason);
            m_isDrawing = false;
            return;
        }

        switch (m_editMode) {
            case EditMode::Walls:
                m_sim.setCellType(mx, my, sim::CellType::Wall);
                break;
            case EditMode::Exits:
                m_sim.setCellType(mx, my, sim::CellType::Exit);
                break;
            case EditMode::PeoplePanic:
                m_sim.addPanicPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            case EditMode::PeopleHero:
                m_sim.addHeroPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            case EditMode::PeopleHelper: {
                m_sim.addHelperPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            }
            case EditMode::Extinguishers:
                m_sim.addExtinguisher(sim::FireExtinguisher{sim::Vec2i{mx, my}, 100.0f});
                break;
            case EditMode::Sprinklers:
                m_sim.addSprinkler(sim::Sprinkler{sim::Vec2i{mx, my}, false});
                break;
            case EditMode::Ignite:
                m_sim.ignite(mx, my, 80.0f);
                break;
        }
        refreshState();
        update();
    } else if (event->button() == Qt::RightButton) {
        switch (m_editMode) {
            case EditMode::Walls:
            case EditMode::Exits:
                m_sim.setCellType(mx, my, sim::CellType::Empty);
                break;
            case EditMode::PeoplePanic:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::PeopleHero:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::PeopleHelper:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::Extinguishers:
                m_sim.removeExtinguisher(mx, my);
                break;
            case EditMode::Sprinklers:
                m_sim.removeSprinkler(mx, my);
                break;
            case EditMode::Ignite:
                m_sim.extinguishCell(mx, my);
                break;
        }
    }

    refreshState();
    update();
}

void SimulationWidget::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_1:
            setEditMode(EditMode::Walls);
            emit editModeChanged(EditMode::Walls);
            break;
        case Qt::Key_2:
            setEditMode(EditMode::Exits);
            emit editModeChanged(EditMode::Exits);
            break;
        case Qt::Key_3:
            setEditMode(EditMode::PeoplePanic);
            emit editModeChanged(EditMode::PeoplePanic);
            break;
        case Qt::Key_4:
            setEditMode(EditMode::PeopleHero);
            emit editModeChanged(EditMode::PeopleHero);
            break;
        case Qt::Key_5:
            setEditMode(EditMode::PeopleHelper);
            emit editModeChanged(EditMode::PeopleHelper);
            break;
        case Qt::Key_6:
            setEditMode(EditMode::Extinguishers);
            emit editModeChanged(EditMode::Extinguishers);
            break;
        case Qt::Key_7:
            setEditMode(EditMode::Sprinklers);
            emit editModeChanged(EditMode::Sprinklers);
            break;
        case Qt::Key_8:
            setEditMode(EditMode::Ignite);
            emit editModeChanged(EditMode::Ignite);
            break;
        case Qt::Key_Space:
            toggleRunning();
            break;
        case Qt::Key_R:
            resetSimulation();
            break;
        case Qt::Key_Plus:
        case Qt::Key_Equal:
            setTimeScale(qMin(m_timeScale * 1.5f, 5.0f));
            break;
        case Qt::Key_Minus:
            setTimeScale(qMax(m_timeScale / 1.5f, 0.1f));
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

void SimulationWidget::toggleRunning() {
    m_running = !m_running;
    
    if (m_running) {
        m_sim.saveInitialState();
    }
}

void SimulationWidget::resetSimulation() {
    m_sim.reset();
    
    m_nextPersonId = 0;
    const auto& state = m_sim.getState();
    for (const auto& p : state.people) {
        if (p.id >= m_nextPersonId) {
            m_nextPersonId = p.id + 1;
        }
    }
}

void SimulationWidget::refreshState() {
    m_cachedState = m_sim.getState();
    m_hasCachedState = true;
}

void SimulationWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!m_isDrawing) {
        return;
    }
    
    int mx = event->pos().x() / m_cellSize;
    int my = event->pos().y() / m_cellSize;
    
    if (mx < 0 || mx >= m_sim.width() || my < 0 || my >= m_sim.height()) {
        return;
    }
    
    if (m_lastDrawnCell.x == mx && m_lastDrawnCell.y == my) {
        return;
    }
    
    m_lastDrawnCell = sim::Vec2i{mx, my};
    
    if (m_drawButton == Qt::LeftButton) {
        bool needsCheck = (m_editMode != EditMode::Ignite);
        
        if (needsCheck && m_sim.isCellOccupied(mx, my)) {
            return;
        }
        
        switch (m_editMode) {
            case EditMode::Walls:
                m_sim.setCellType(mx, my, sim::CellType::Wall);
                break;
            case EditMode::Exits:
                m_sim.setCellType(mx, my, sim::CellType::Exit);
                break;
            case EditMode::PeoplePanic:
                m_sim.addPanicPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            case EditMode::PeopleHero:
                m_sim.addHeroPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            case EditMode::PeopleHelper:
                m_sim.addHelperPerson(m_nextPersonId++, sim::Vec2i{mx, my});
                break;
            case EditMode::Extinguishers:
                m_sim.addExtinguisher(sim::FireExtinguisher{sim::Vec2i{mx, my}, 100.0f});
                break;
            case EditMode::Sprinklers:
                m_sim.addSprinkler(sim::Sprinkler{sim::Vec2i{mx, my}, false});
                break;
            case EditMode::Ignite:
                m_sim.ignite(mx, my, 80.0f);
                break;
        }
        refreshState();
        update();
    }
    else if (m_drawButton == Qt::RightButton) {
        switch (m_editMode) {
            case EditMode::Walls:
            case EditMode::Exits:
                m_sim.setCellType(mx, my, sim::CellType::Empty);
                break;
            case EditMode::PeoplePanic:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::PeopleHero:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::PeopleHelper:
                m_sim.removePerson(mx, my);
                break;
            case EditMode::Extinguishers:
                m_sim.removeExtinguisher(mx, my);
                break;
            case EditMode::Sprinklers:
                m_sim.removeSprinkler(mx, my);
                break;
            case EditMode::Ignite:
                m_sim.extinguishCell(mx, my);
                break;
        }
        refreshState();
        update();
    }
}

void SimulationWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == m_drawButton) {
        m_isDrawing = false;
        m_drawButton = Qt::NoButton;
        m_lastDrawnCell = sim::Vec2i{-1, -1};
    }
}

void SimulationWidget::clearSimulation() {
    m_sim.clear();
    m_nextPersonId = 0;
    update();
}