#include "ConfigDialog.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QLabel>

#include <QFileDialog>
#include <QMessageBox>

#include "sim/Config.hpp"

ConfigDialog::ConfigDialog(const sim::SimulationConfig& config, QWidget* parent)
    : QDialog(parent)
    , m_config(config)
{
    setupUI();
    setWindowTitle("Настройки симуляции");
    resize(420, 720);
}

void ConfigDialog::applyConfigToUi(const sim::SimulationConfig& cfg) {
    m_panicSpeed->setValue(cfg.panicSpeed);
    m_heroSpeed->setValue(cfg.heroSpeed);
    m_helperSpeed->setValue(cfg.helperSpeed);
    m_smokeDamageRate->setValue(cfg.smokeDamageRate);
    m_fireDamageRate->setValue(cfg.fireDamageRate);

    m_fireSpreadRate->setValue(cfg.fireSpreadRate);
    m_fireDecayRate->setValue(cfg.fireDecayRate);

    m_smokeDissipationRate->setValue(cfg.smokeDissipationRate);

    m_extPower->setValue(cfg.extinguisherPower);
    m_extRadius->setValue(cfg.extinguisherRadius);

    m_sprPower->setValue(cfg.sprinklerPower);
    m_sprRadius->setValue(cfg.sprinklerRadius);
    m_sprTrigger->setValue(cfg.sprinklerTriggerTemp);
}

void ConfigDialog::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // === ЛЮДИ ===
    {
        QGroupBox* peopleGroup = new QGroupBox("Люди");
        QFormLayout* peopleLayout = new QFormLayout(peopleGroup);

        m_panicSpeed = new QDoubleSpinBox();
        m_panicSpeed->setRange(0.1, 10.0);
        m_panicSpeed->setSingleStep(0.1);
        m_panicSpeed->setValue(m_config.panicSpeed);
        peopleLayout->addRow("Скорость паники:", m_panicSpeed);

        m_heroSpeed = new QDoubleSpinBox();
        m_heroSpeed->setRange(0.1, 10.0);
        m_heroSpeed->setSingleStep(0.1);
        m_heroSpeed->setValue(m_config.heroSpeed);
        peopleLayout->addRow("Скорость героя:", m_heroSpeed);

        m_helperSpeed = new QDoubleSpinBox();
        m_helperSpeed->setRange(0.1, 10.0);
        m_helperSpeed->setSingleStep(0.1);
        m_helperSpeed->setValue(m_config.helperSpeed);
        peopleLayout->addRow("Скорость помощника:", m_helperSpeed);

        m_smokeDamageRate = new QDoubleSpinBox();
        m_smokeDamageRate->setRange(0.0, 5.0);
        m_smokeDamageRate->setSingleStep(0.05);
        m_smokeDamageRate->setValue(m_config.smokeDamageRate);
        peopleLayout->addRow("Урон от дыма:", m_smokeDamageRate);

        m_fireDamageRate = new QDoubleSpinBox();
        m_fireDamageRate->setRange(0.0, 10.0);
        m_fireDamageRate->setSingleStep(0.05);
        m_fireDamageRate->setValue(m_config.fireDamageRate);
        peopleLayout->addRow("Урон от огня:", m_fireDamageRate);

        mainLayout->addWidget(peopleGroup);
    }

    // === ОГОНЬ ===
    {
        QGroupBox* fireGroup = new QGroupBox("Огонь");
        QFormLayout* fireLayout = new QFormLayout(fireGroup);

        m_fireSpreadRate = new QDoubleSpinBox();
        m_fireSpreadRate->setRange(0.0, 2.0);
        m_fireSpreadRate->setSingleStep(0.05);
        m_fireSpreadRate->setValue(m_config.fireSpreadRate);
        fireLayout->addRow("Скорость распр.:", m_fireSpreadRate);

        m_fireDecayRate = new QDoubleSpinBox();
        m_fireDecayRate->setRange(0.0, 5.0);
        m_fireDecayRate->setSingleStep(0.1);
        m_fireDecayRate->setValue(m_config.fireDecayRate);
        fireLayout->addRow("Скорость затух.:", m_fireDecayRate);

        mainLayout->addWidget(fireGroup);
    }

    // === ДЫМ ===
    {
        QGroupBox* smokeGroup = new QGroupBox("Дым");
        QFormLayout* smokeLayout = new QFormLayout(smokeGroup);

        m_smokeSpreadRate = new QDoubleSpinBox();
        m_smokeSpreadRate->setRange(0.0, 10.0);
        m_smokeSpreadRate->setSingleStep(0.1);
        m_smokeSpreadRate->setValue(m_config.smokeSpreadRate);
        smokeLayout->addRow("Скорость распр.:", m_smokeSpreadRate);

        m_smokeDissipationRate = new QDoubleSpinBox();
        m_smokeDissipationRate->setRange(0.0, 10.0);
        m_smokeDissipationRate->setSingleStep(0.1);
        m_smokeDissipationRate->setValue(m_config.smokeDissipationRate);
        smokeLayout->addRow("Скорость рассеив.:", m_smokeDissipationRate);

        mainLayout->addWidget(smokeGroup);
    }

    // === ТУШЕНИЕ ===
    {
        QGroupBox* extGroup = new QGroupBox("Системы тушения");
        QFormLayout* extLayout = new QFormLayout(extGroup);

        m_extPower = new QDoubleSpinBox();
        m_extPower->setRange(1.0, 200.0);
        m_extPower->setSingleStep(5.0);
        m_extPower->setValue(m_config.extinguisherPower);
        extLayout->addRow("Мощность огнетуш.:", m_extPower);

        m_extRadius = new QDoubleSpinBox();
        m_extRadius->setRange(0.5, 10.0);
        m_extRadius->setSingleStep(0.5);
        m_extRadius->setValue(m_config.extinguisherRadius);
        extLayout->addRow("Радиус огнетуш.:", m_extRadius);

        m_sprPower = new QDoubleSpinBox();
        m_sprPower->setRange(1.0, 200.0);
        m_sprPower->setSingleStep(5.0);
        m_sprPower->setValue(m_config.sprinklerPower);
        extLayout->addRow("Мощность спринкл.:", m_sprPower);

        m_sprRadius = new QDoubleSpinBox();
        m_sprRadius->setRange(0.5, 10.0);
        m_sprRadius->setSingleStep(0.5);
        m_sprRadius->setValue(m_config.sprinklerRadius);
        extLayout->addRow("Радиус спринкл.:", m_sprRadius);

        m_sprTrigger = new QDoubleSpinBox();
        m_sprTrigger->setRange(0.0, 100.0);
        m_sprTrigger->setSingleStep(1.0);
        m_sprTrigger->setValue(m_config.sprinklerTriggerTemp);
        extLayout->addRow("Порог активации:", m_sprTrigger);

        mainLayout->addWidget(extGroup);
    }

    // === КНОПКИ ===
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    buttonLayout->addStretch();

    QPushButton* openBtn = new QPushButton("Открыть");
    QPushButton* saveBtn = new QPushButton("Сохранить");
    QPushButton* okBtn = new QPushButton("OK");
    QPushButton* cancelBtn = new QPushButton("Отмена");

    connect(openBtn, &QPushButton::clicked, this, [this]() {
        const QString filename = QFileDialog::getOpenFileName(
            this,
            "Открыть конфиг",
            "",
            "Config (*.json);;All Files (*)"
        );
        if (filename.isEmpty()) return;

        try {
            const sim::SimulationConfig cfg = sim::loadConfigFromJsonFile(filename.toStdString());
            applyConfigToUi(cfg);
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка", QString("Не удалось загрузить: %1").arg(e.what()));
        }
    });

    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        const QString filename = QFileDialog::getSaveFileName(
            this,
            "Сохранить конфиг",
            "config.json",
            "Config (*.json);;All Files (*)"
        );
        if (filename.isEmpty()) return;

        try {
            const sim::SimulationConfig cfg = getConfig();
            sim::saveConfigToJsonFile(cfg, filename.toStdString());
            QMessageBox::information(this, "Успех", "Конфиг сохранён.");
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка", QString("Не удалось сохранить: %1").arg(e.what()));
        }
    });

    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    buttonLayout->addWidget(openBtn);
    buttonLayout->addWidget(saveBtn);
    buttonLayout->addWidget(okBtn);
    buttonLayout->addWidget(cancelBtn);

    mainLayout->addLayout(buttonLayout);
}

sim::SimulationConfig ConfigDialog::getConfig() const {
    sim::SimulationConfig cfg;

    cfg.panicSpeed = m_panicSpeed->value();
    cfg.heroSpeed = m_heroSpeed->value();
    cfg.helperSpeed = m_helperSpeed->value();
    cfg.smokeDamageRate = m_smokeDamageRate->value();
    cfg.fireDamageRate = m_fireDamageRate->value();

    cfg.fireSpreadRate = m_fireSpreadRate->value();
    cfg.fireDecayRate = m_fireDecayRate->value();

    cfg.smokeSpreadRate = m_smokeSpreadRate->value();
    cfg.smokeDissipationRate = m_smokeDissipationRate->value();

    cfg.extinguisherPower = m_extPower->value();
    cfg.extinguisherRadius = m_extRadius->value();
    cfg.sprinklerPower = m_sprPower->value();
    cfg.sprinklerRadius = m_sprRadius->value();
    cfg.sprinklerTriggerTemp = m_sprTrigger->value();

    return cfg;
}
