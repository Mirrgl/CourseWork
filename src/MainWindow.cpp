#include "MainWindow.hpp"
#include "ScenarioIO.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QGroupBox>
#include <QInputDialog>    
#include <QLineEdit>        

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_simulation(50, 30, m_config)
{
    setupUI();
    setupMenuBar();
    setupStatusBar();
    
    applyDarkTheme();
    
    setWindowTitle("Fire Evacuation Simulator");
    resize(1400, 800);
}

void MainWindow::applyDarkTheme() {
    QPalette darkPalette;
    
    QColor darkGray(45, 45, 45);
    QColor mediumGray(60, 60, 60);
    QColor lightGray(180, 180, 180);
    QColor highlightBlue(42, 130, 218);
    
    darkPalette.setColor(QPalette::Window, darkGray);
    darkPalette.setColor(QPalette::WindowText, lightGray);
    darkPalette.setColor(QPalette::Base, mediumGray);
    darkPalette.setColor(QPalette::AlternateBase, darkGray);
    darkPalette.setColor(QPalette::ToolTipBase, darkGray);
    darkPalette.setColor(QPalette::ToolTipText, lightGray);
    darkPalette.setColor(QPalette::Text, lightGray);
    darkPalette.setColor(QPalette::Button, mediumGray);
    darkPalette.setColor(QPalette::ButtonText, lightGray);
    darkPalette.setColor(QPalette::BrightText, Qt::white);
    darkPalette.setColor(QPalette::Link, highlightBlue);
    darkPalette.setColor(QPalette::Highlight, highlightBlue);
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(100, 100, 100));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(100, 100, 100));
    
    setPalette(darkPalette);
    
    setStyleSheet(R"(
        QMainWindow {
            background-color: #2d2d2d;
        }
        
        QMenuBar {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border-bottom: 1px solid #1e1e1e;
        }
        
        QMenuBar::item:selected {
            background-color: #2a82da;
        }
        
        QMenu {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #1e1e1e;
        }
        
        QMenu::item:selected {
            background-color: #2a82da;
        }
        
        QToolBar {
            background-color: #3c3c3c;
            border: none;
            spacing: 3px;
        }
        
        QStatusBar {
            background-color: #3c3c3c;
            color: #b4b4b4;
        }
        
        QDockWidget {
            background-color: #2d2d2d;
            color: #b4b4b4;
            titlebar-close-icon: url(close.png);
            titlebar-normal-icon: url(float.png);
        }
        
        QDockWidget::title {
            background-color: #3c3c3c;
            padding: 6px;
        }
        
        QGroupBox {
            border: 1px solid #555;
            border-radius: 5px;
            margin-top: 10px;
            font-weight: bold;
            color: #b4b4b4;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px;
        }
        
        QPushButton {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 6px 12px;
            min-width: 80px;
        }
        
        QPushButton:hover {
            background-color: #4a4a4a;
            border: 1px solid #2a82da;
        }
        
        QPushButton:pressed {
            background-color: #2a82da;
        }
        
        QRadioButton {
            color: #b4b4b4;
            spacing: 8px;
        }
        
        QRadioButton::indicator {
            width: 18px;
            height: 18px;
        }
        
        QRadioButton::indicator:unchecked {
            border: 2px solid #555;
            border-radius: 9px;
            background-color: #2d2d2d;
        }
        
        QRadioButton::indicator:checked {
            border: 2px solid #2a82da;
            border-radius: 9px;
            background-color: #2a82da;
        }
        
        QLabel {
            color: #b4b4b4;
        }
        
        QSlider::groove:horizontal {
            border: 1px solid #555;
            height: 6px;
            background: #2d2d2d;
            border-radius: 3px;
        }
        
        QSlider::handle:horizontal {
            background: #2a82da;
            border: 1px solid #1e1e1e;
            width: 14px;
            margin: -5px 0;
            border-radius: 7px;
        }
        
        QSlider::handle:horizontal:hover {
            background: #3a92ea;
        }

        QDialog {
            background-color: #2d2d2d;
            color: #b4b4b4;
        }
        
        QMessageBox {
            background-color: #2d2d2d;
        }
        
        QMessageBox QLabel {
            color: #b4b4b4;
        }
        
        QInputDialog {
            background-color: #2d2d2d;
        }
        
        QInputDialog QLabel {
            color: #b4b4b4;
        }
        
        QInputDialog QLineEdit {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 3px;
            padding: 4px;
        }
        
        QFileDialog {
            background-color: #2d2d2d;
            color: #b4b4b4;
        }
        
        QFileDialog QLabel {
            color: #b4b4b4;
        }
        
        QFileDialog QPushButton {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 6px 12px;
        }
        
        QFileDialog QPushButton:hover {
            background-color: #4a4a4a;
            border: 1px solid #2a82da;
        }
        
        QFileDialog QListView, QFileDialog QTreeView {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
        }
        
        QFileDialog QLineEdit {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 3px;
            padding: 4px;
        }
        
        /* Кнопки в диалогах */
        QDialogButtonBox QPushButton {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 6px 16px;
            min-width: 70px;
        }
        
        QDialogButtonBox QPushButton:hover {
            background-color: #4a4a4a;
            border: 1px solid #2a82da;
        }
        
        QDialogButtonBox QPushButton:pressed {
            background-color: #2a82da;
        }
        
        /* Комбо-боксы и спинбоксы */
        QComboBox, QSpinBox, QDoubleSpinBox {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            border-radius: 3px;
            padding: 4px;
        }
        
        QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover {
            border: 1px solid #2a82da;
        }
        
        QComboBox::drop-down {
            border: none;
            background-color: #3c3c3c;
        }
        
        QComboBox QAbstractItemView {
            background-color: #3c3c3c;
            color: #b4b4b4;
            selection-background-color: #2a82da;
            border: 1px solid #555;
        }
        
        /* Таблицы и списки */
        QTableView, QListView, QTreeView {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            gridline-color: #555;
        }
        
        QTableView::item:selected, QListView::item:selected, QTreeView::item:selected {
            background-color: #2a82da;
            color: white;
        }
        
        QHeaderView::section {
            background-color: #3c3c3c;
            color: #b4b4b4;
            border: 1px solid #555;
            padding: 4px;
        }
    )");
}

void MainWindow::setupUI() {
    m_simWidget = new SimulationWidget(m_simulation, this);
    setCentralWidget(m_simWidget);
    
    connect(m_simWidget, &SimulationWidget::statsUpdated,
            this, &MainWindow::onStatsUpdated);
    
    connect(m_simWidget, &SimulationWidget::editModeChanged,
            this, &MainWindow::onEditModeChangedByKey);
    
    createRightPanel();
}

void MainWindow::createRightPanel() {
    QDockWidget* dock = new QDockWidget("Управление", this);
    dock->setAllowedAreas(Qt::RightDockWidgetArea);
    
    QWidget* dockContent = new QWidget(dock);
    QVBoxLayout* layout = new QVBoxLayout(dockContent);
    
    QGroupBox* simGroup = new QGroupBox("Симуляция");
    QVBoxLayout* simLayout = new QVBoxLayout(simGroup);
    
    m_startPauseBtn = new QPushButton("Старт");
    connect(m_startPauseBtn, &QPushButton::clicked, this, &MainWindow::onStartPauseClicked);
    simLayout->addWidget(m_startPauseBtn);

    m_resetBtn = new QPushButton("Сброс");
    connect(m_resetBtn, &QPushButton::clicked, this, &MainWindow::onResetClicked);
    simLayout->addWidget(m_resetBtn);
    
    QPushButton* clearBtn = new QPushButton("Очистить");
    connect(clearBtn, &QPushButton::clicked, [this]() {
        m_simWidget->clearSimulation();
        
        if (m_hasInitialScenario) {
            statusBar()->showMessage("Сцена очищена (нажмите Сброс для восстановления)");
        } else {
            statusBar()->showMessage("Сцена очищена");
        }
    });
    simLayout->addWidget(clearBtn);
    
    QHBoxLayout* scaleLayout = new QHBoxLayout();
    scaleLayout->addWidget(new QLabel("Скорость:"));
    m_timeScaleLabel = new QLabel("1.0x");
    scaleLayout->addWidget(m_timeScaleLabel);
    simLayout->addLayout(scaleLayout);
    
    m_timeScaleSlider = new QSlider(Qt::Horizontal);
    m_timeScaleSlider->setRange(10, 300);  // 0.1x до 3.0x
    m_timeScaleSlider->setValue(100);  // 1.0x
    connect(m_timeScaleSlider, &QSlider::valueChanged, this, &MainWindow::onTimeScaleChanged);
    simLayout->addWidget(m_timeScaleSlider);
    
    layout->addWidget(simGroup);
    
    QGroupBox* modeGroup = new QGroupBox("Режим рисования");
    QVBoxLayout* modeLayout = new QVBoxLayout(modeGroup);
    
    m_modeWalls = new QRadioButton("Стены (1)");
    m_modeWalls->setChecked(true);
    modeLayout->addWidget(m_modeWalls);
    
    m_modeExits = new QRadioButton("Выходы (2)");
    modeLayout->addWidget(m_modeExits);
    
    m_modePanic = new QRadioButton("Паника (3)");
    modeLayout->addWidget(m_modePanic);
    
    m_modeHero = new QRadioButton("Герои (4)");
    modeLayout->addWidget(m_modeHero);

    m_modeHelper = new QRadioButton("Помощники (5)");
    modeLayout->addWidget(m_modeHelper);
    
    m_modeExt = new QRadioButton("Огнетушители (6)");
    modeLayout->addWidget(m_modeExt);
    
    m_modeSpr = new QRadioButton("Распылители (7)");
    modeLayout->addWidget(m_modeSpr);
    
    m_modeIgnite = new QRadioButton("Огонь (8)");
    modeLayout->addWidget(m_modeIgnite);
    
    connect(m_modeWalls, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeExits, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modePanic, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeHero, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeHelper, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeExt, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeSpr, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    connect(m_modeIgnite, &QRadioButton::clicked, this, &MainWindow::onModeChanged);
    
    layout->addWidget(modeGroup);
    
    QGroupBox* statsGroup = new QGroupBox("Статистика");
    QVBoxLayout* statsLayout = new QVBoxLayout(statsGroup);
    
    m_statsLabel = new QLabel("Живые: 0\nМёртвые: 0\nЭвакуированные: 0");
    m_statsLabel->setStyleSheet("font-size: 12pt;");
    statsLayout->addWidget(m_statsLabel);
    
    layout->addWidget(statsGroup);
    
    QGroupBox* helpGroup = new QGroupBox("Управление");
    QVBoxLayout* helpLayout = new QVBoxLayout(helpGroup);
    
    QLabel* helpLabel = new QLabel(
        "ЛКМ - добавить объект\n"
        "ПКМ - удалить объект\n"
        "1-8 - сменить режим\n"
        "Space - старт/пауза\n"
        "R - сброс"
    );
    helpLabel->setWordWrap(true);
    helpLayout->addWidget(helpLabel);
    
    layout->addWidget(helpGroup);
    
    layout->addStretch();
    
    dockContent->setLayout(layout);
    dock->setWidget(dockContent);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::setupMenuBar() {
    QMenuBar* menuBar = this->menuBar();
    
    QMenu* fileMenu = menuBar->addMenu("&Сценарий");
    
    QAction* saveAction = fileMenu->addAction("&Сохранить сценарий");
    saveAction->setShortcut(QKeySequence::Save);  // Ctrl+S
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveScenario);
    
    QAction* loadAction = fileMenu->addAction("&Загрузить сценарий");
    loadAction->setShortcut(QKeySequence::Open);  // Ctrl+O
    connect(loadAction, &QAction::triggered, this, &MainWindow::loadScenario);
    
    fileMenu->addSeparator();
    
    QAction* exitAction = fileMenu->addAction("В&ыход");
    exitAction->setShortcut(QKeySequence::Quit);  // Ctrl+Q
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    
    QMenu* simMenu = menuBar->addMenu("&Симуляция");
    
    QAction* playPauseAction = simMenu->addAction("&Пуск/Пауза");
    playPauseAction->setShortcut(Qt::Key_Space);
    connect(playPauseAction, &QAction::triggered, this, &MainWindow::onStartPauseClicked);

    QAction* resetAction = simMenu->addAction("&Сброс");
    resetAction->setShortcut(Qt::Key_R);
    connect(resetAction, &QAction::triggered, this, &MainWindow::onResetClicked);

    QAction* configAction = simMenu->addAction("&Настройки");
    configAction->setShortcut(Qt::Key_C);
    connect(configAction, &QAction::triggered, this, &MainWindow::onConfigClicked); 
}

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("Готов к работе");
}

void MainWindow::onStartPauseClicked() {
    m_simWidget->toggleRunning();
    
    if (m_simWidget->isRunning()) {
        m_startPauseBtn->setText("⏸ Пауза");
        statusBar()->showMessage("Симуляция запущена");
    } else {
        m_startPauseBtn->setText("▶ Старт");
        statusBar()->showMessage("Симуляция на паузе");
    }
}

void MainWindow::onResetClicked() {
    if (m_hasInitialScenario) {
        sim::scenario_io::applyToSimulation(m_initialScenario, m_simulation);
        m_simWidget->update();
        statusBar()->showMessage("Сценарий перезапущен");
    } else {
        m_simWidget->resetSimulation();
        statusBar()->showMessage("Симуляция сброшена");
    }
    
    if (m_simWidget->isRunning()) {
        m_simWidget->toggleRunning();
        m_startPauseBtn->setText("▶ Старт");
    }
}

void MainWindow::onSaveClicked() {
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить сценарий",
        "scenario.json",
        "JSON Files (*.json)"
    );
    if (fileName.isEmpty()) return;
    
    try {
        sim::Scenario scenario = sim::scenario_io::exportFromSimulation(m_simulation);
        
        bool ok;
        QString name = QInputDialog::getText(
            this, "Название сценария", "Введите название:",
            QLineEdit::Normal, "Мой сценарий", &ok
        );
        if (ok && !name.isEmpty()) {
            scenario.name = name.toStdString();
        }
        
        if (sim::scenario_io::saveScenario(scenario, fileName.toStdString())) {
            statusBar()->showMessage("Сценарий сохранён: " + fileName);
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось сохранить сценарий");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка",
            QString("Не удалось сохранить: %1").arg(e.what()));
    }
}

void MainWindow::onLoadClicked() {
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Загрузить сценарий",
        "",
        "JSON Files (*.json)"
    );
    if (fileName.isEmpty()) return;
    
    try {
        sim::Scenario scenario = sim::scenario_io::loadScenario(fileName.toStdString());
        
        if (scenario.width == 0 || scenario.height == 0) {
            QMessageBox::critical(this, "Ошибка", "Не удалось загрузить сценарий");
            return;
        }
        
        sim::scenario_io::applyToSimulation(scenario, m_simulation);
        
        m_initialScenario = scenario;
        m_hasInitialScenario = true;
        
        m_simWidget->update();
        
        statusBar()->showMessage("Сценарий загружен: " + fileName);
        QMessageBox::information(this, "Успех",
            QString("Сценарий '%1' загружен!").arg(QString::fromStdString(scenario.name)));
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка",
            QString("Не удалось загрузить: %1").arg(e.what()));
    }
}

void MainWindow::onTimeScaleChanged(int value) {
    float scale = value / 100.0f;
    m_simWidget->setTimeScale(scale);
    m_timeScaleLabel->setText(QString::number(scale, 'f', 1) + "x");
}

void MainWindow::onStatsUpdated(int alive, int dead, int evacuated) {
    m_statsLabel->setText(
        QString("Живые: %1\nМёртвые: %2\nЭвакуированные: %3")
        .arg(alive).arg(dead).arg(evacuated)
    );
}

void MainWindow::onModeChanged() {
    EditMode mode;
    QString modeName;
    
    if (m_modeWalls->isChecked()) {
        mode = EditMode::Walls;
        modeName = "🧱 Режим: Стены";
    } else if (m_modeExits->isChecked()) {
        mode = EditMode::Exits;
        modeName = "🚪 Режим: Выходы";
    } else if (m_modePanic->isChecked()) {
        mode = EditMode::PeoplePanic;
        modeName = "👤 Режим: Паника";
    } else if (m_modeHero->isChecked()) {
        mode = EditMode::PeopleHero;
        modeName = "🦸 Режим: Герои";
    } else if (m_modeHelper->isChecked()) {
        mode = EditMode::PeopleHelper;
        modeName = "🦸 Режим: Помощники";
    } else if (m_modeExt->isChecked()) {
        mode = EditMode::Extinguishers;
        modeName = "🧯 Режим: Огнетушители";
    } else if (m_modeSpr->isChecked()) {
        mode = EditMode::Sprinklers;
        modeName = "💦 Режим: Спринклеры";
    } else if (m_modeIgnite->isChecked()) {
        mode = EditMode::Ignite;
        modeName = "🔥 Режим: Огонь";
    }
    
    m_simWidget->setEditMode(mode);
    statusBar()->showMessage(modeName);
}

void MainWindow::onConfigClicked() {
    ConfigDialog dialog(m_config, this);

    if (dialog.exec() == QDialog::Accepted) {
        m_config = dialog.getConfig();
        m_simulation.setConfig(m_config);

        QMessageBox::information(this, "Настройки",
            "Новая конфигурация применена. Уже идущая симуляция продолжит работу с новыми параметрами.");
    }
}

void MainWindow::onEditModeChangedByKey(EditMode mode) {
    m_modeWalls->blockSignals(true);
    m_modeExits->blockSignals(true);
    m_modePanic->blockSignals(true);
    m_modeHero->blockSignals(true);
    m_modeHelper->blockSignals(true);
    m_modeExt->blockSignals(true);
    m_modeSpr->blockSignals(true);
    m_modeIgnite->blockSignals(true);
    
    switch (mode) {
        case EditMode::Walls:
            m_modeWalls->setChecked(true);
            statusBar()->showMessage("🧱 Режим: Стены");
            break;
        case EditMode::Exits:
            m_modeExits->setChecked(true);
            statusBar()->showMessage("🚪 Режим: Выходы");
            break;
        case EditMode::PeoplePanic:
            m_modePanic->setChecked(true);
            statusBar()->showMessage("👤 Режим: Паника");
            break;
        case EditMode::PeopleHero:
            m_modeHero->setChecked(true);
            statusBar()->showMessage("🦸 Режим: Герои");
            break;
        case EditMode::PeopleHelper:
            m_modeHelper->setChecked(true);
            statusBar()->showMessage("🦸 Режим: Помощники");
            break;
        case EditMode::Extinguishers:
            m_modeExt->setChecked(true);
            statusBar()->showMessage("🧯 Режим: Огнетушители");
            break;
        case EditMode::Sprinklers:
            m_modeSpr->setChecked(true);
            statusBar()->showMessage("💦 Режим: Спринклеры");
            break;
        case EditMode::Ignite:
            m_modeIgnite->setChecked(true);
            statusBar()->showMessage("🔥 Режим: Огонь");
            break;
    }
    
    m_modeWalls->blockSignals(false);
    m_modeExits->blockSignals(false);
    m_modePanic->blockSignals(false);
    m_modeHero->blockSignals(false);
    m_modeHelper->blockSignals(false);
    m_modeExt->blockSignals(false);
    m_modeSpr->blockSignals(false);
    m_modeIgnite->blockSignals(false);
}

void MainWindow::saveScenario() {
    QString filepath = QFileDialog::getSaveFileName(
        this,
        "Сохранить сценарий",
        "",
        "Scenario Files (*.json);;All Files (*)"
    );
    
    if (filepath.isEmpty()) return;
    
    sim::Scenario scenario = sim::scenario_io::exportFromSimulation(m_simulation);
    
    bool ok;
    QString name = QInputDialog::getText(
        this, "Название сценария", "Введите название:", 
        QLineEdit::Normal, "Мой сценарий", &ok
    );
    if (ok && !name.isEmpty()) {
        scenario.name = name.toStdString();
    }
    
    if (sim::scenario_io::saveScenario(scenario, filepath.toStdString())) {
        QMessageBox::information(this, "Успех", "Сценарий сохранён!");
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить сценарий");
    }
}

void MainWindow::loadScenario() {
    QString filepath = QFileDialog::getOpenFileName(
        this,
        "Загрузить сценарий",
        "",
        "Scenario Files (*.json);;All Files (*)"
    );
    if (filepath.isEmpty()) return;

    try {
        sim::Scenario scenario = sim::scenario_io::loadScenario(filepath.toStdString());
        sim::scenario_io::applyToSimulation(scenario, m_simulation);

        m_initialScenario = scenario;
        m_hasInitialScenario = true;
        QMessageBox::information(this, "Успех",
                        QString("Сценарий '%1' загружен!").arg(QString::fromStdString(scenario.name)));
        
        m_simWidget->update();
    }
    catch (...) {
        QMessageBox::critical(
            this,
            tr("Ошибка загрузки сценария"),
            tr("Не удалось загрузить сценарий.")
        );
    }
}
