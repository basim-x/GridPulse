#include "ControlsPanel.h"
#include <QComboBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>

ControlsPanel::ControlsPanel(QWidget* parent) : QWidget(parent) {
    auto* h = new QHBoxLayout(this);
    h->setContentsMargins(0, 0, 0, 0);
    h->addWidget(new QLabel("Scenario:"));
    h->addWidget(m_scenario = new QComboBox, 1);
    h->addWidget(m_step = new QPushButton("Step"));
    h->addWidget(m_run = new QPushButton("Run"));
    m_run->setCheckable(true);
    h->addWidget(m_reset = new QPushButton("Reset"));
    h->addWidget(new QLabel("Speed:"));
    h->addWidget(m_speed = new QSlider(Qt::Horizontal));
    m_speed->setRange(1, 20); m_speed->setValue(8); m_speed->setFixedWidth(110);

    connect(m_scenario, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        emit scenarioChosen(m_scenario->currentData().toString()); });
    connect(m_step,  &QPushButton::clicked, this, &ControlsPanel::stepRequested);
    connect(m_run,   &QPushButton::toggled, this, &ControlsPanel::runToggled);
    connect(m_reset, &QPushButton::clicked, this, &ControlsPanel::resetRequested);
    connect(m_speed, &QSlider::valueChanged, this, [this](int) { emit speedChanged(intervalMs()); });
}

void ControlsPanel::setScenarios(const QStringList& paths) {
    m_scenario->clear();
    for (const QString& p : paths) m_scenario->addItem(QFileInfo(p).completeBaseName(), p);
}

void ControlsPanel::selectScenario(const QString& path) {
    const QString want = QFileInfo(path).canonicalFilePath();
    for (int i = 0; i < m_scenario->count(); ++i)
        if (QFileInfo(m_scenario->itemData(i).toString()).canonicalFilePath() == want) { m_scenario->setCurrentIndex(i); return; }
}

void ControlsPanel::setRunning(bool running) {
    m_run->blockSignals(true);
    m_run->setChecked(running);
    m_run->blockSignals(false);
    m_run->setText(running ? "Pause" : "Run");
}

int ControlsPanel::intervalMs() const { return 2100 - m_speed->value() * 100; }   // slider 1..20 -> 2000..100 ms
