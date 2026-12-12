#include "MainWindow.h"
#include <QAction>
#include <QDir>
#include <QFileDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QLabel>
#include <QVBoxLayout>
#include "Theme.h"
#include "ControlsPanel.h"
#include "EventLogPanel.h"
#include "KpiPanel.h"
#include "TopologyView.h"
#include "widgets/AlertPanel.h"
#include "widgets/LoadChartWidget.h"

MainWindow::MainWindow() {
    setWindowTitle("GridPulse - Resilient Urban Power-Grid Simulator");

    m_view = new TopologyView;
    m_kpi = new KpiPanel;
    m_log = new EventLogPanel;
    m_controls = new ControlsPanel;
    m_alerts = new AlertPanel;
    m_alerts->setMinimumWidth(300);
    m_chart = new LoadChartWidget;

    auto* right = new QWidget;
    auto* rv = new QVBoxLayout(right);
    rv->setContentsMargins(0, 0, 0, 0);
    rv->setSpacing(10);
    rv->addWidget(m_kpi);
    rv->addWidget(m_log, 1);

    auto* split = new QSplitter;
    auto* left = new QSplitter(Qt::Vertical);
    left->addWidget(m_view);
    auto* bottom = new QSplitter(Qt::Horizontal);
    bottom->addWidget(m_chart);
    bottom->addWidget(m_alerts);
    bottom->setStretchFactor(0, 2);
    bottom->setStretchFactor(1, 1);
    left->addWidget(bottom);
    left->setStretchFactor(0, 4);
    left->setStretchFactor(1, 1);
    split->addWidget(left);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);

    auto* central = new QWidget;
    auto* cv = new QVBoxLayout(central);
    cv->setContentsMargins(12, 10, 12, 8);
    cv->setSpacing(8);
    cv->addWidget(m_controls);
    auto sq = [](const QColor& c, const QString& txt) {
        return QString("<span style='color:%1; font-size:15pt;'>&#9632;</span> %2 &nbsp;&nbsp; ").arg(c.name(), txt); };
    auto* legend = new QLabel(
        sq(Theme::kHealthy, "healthy / fully served") + sq(Theme::kWarning, "&gt;80% loaded / partly served") +
        sq(Theme::kFault, "down / disconnected") + sq(Theme::kGenerator, "generator") +
        sq(Theme::kSubstation, "substation") + sq(Theme::kBattery, "battery"));
    legend->setTextFormat(Qt::RichText);
    cv->addWidget(legend);
    cv->addWidget(split, 1);
    setCentralWidget(central);

    QAction* open = menuBar()->addMenu("&File")->addAction("&Open .grid file...");
    connect(open, &QAction::triggered, this, &MainWindow::openFile);

    connect(m_controls, &ControlsPanel::scenarioChosen, this, &MainWindow::loadScenario);
    connect(m_controls, &ControlsPanel::stepRequested,  this, &MainWindow::stepOnce);
    connect(m_controls, &ControlsPanel::runToggled,     this, &MainWindow::toggleRun);
    connect(m_controls, &ControlsPanel::resetRequested, this, &MainWindow::resetSim);
    connect(m_controls, &ControlsPanel::speedChanged,   this, [this](int ms) { m_timer.setInterval(ms); });
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::stepOnce);
    connect(m_view, &TopologyView::lineClicked, this, &MainWindow::onLineClicked);
    connect(m_view, &TopologyView::nodeClicked, this, &MainWindow::onNodeClicked);
    m_timer.setInterval(m_controls->intervalMs());

    QDir dir(QStringLiteral(GP_DATA_DIR));
    QStringList files;
    for (const QString& f : dir.entryList({"*.grid"}, QDir::Files, QDir::Name)) files << dir.filePath(f);
    m_controls->setScenarios(files);
    if (!files.isEmpty()) loadScenario(files.first());
    statusBar()->showMessage("Click a line to fail / repair it. Click a generator or battery to trip / restore it.");
}

void MainWindow::openFile() {
    QString p = QFileDialog::getOpenFileName(this, "Open grid file", QStringLiteral(GP_DATA_DIR), "Grid files (*.grid)");
    if (!p.isEmpty()) loadScenario(p);
}

void MainWindow::loadScenario(const QString& path) {
    toggleRun(false);
    std::string err;
    if (!m_sim.loadConfig(path.toStdString(), err)) {
        QMessageBox::warning(this, "Cannot load grid", QString::fromStdString(err));
        return;
    }
    m_controls->selectScenario(path);
    m_log->clear();
    m_chart->clear();
    m_view->setModel(m_sim.model());
    bool hasBattery = false;
    for (const gp::Node& n : m_sim.model().nodes) if (n.type == gp::NodeType::Battery) hasBattery = true;
    m_kpi->setHasBattery(hasBattery);                  // scenario without a battery: no SOC card / SOC curve
    m_chart->setShowSoc(hasBattery);
    refresh(m_sim.snapshot());
}

void MainWindow::resetSim() {
    toggleRun(false);
    m_sim.reset();
    m_log->clear();
    m_chart->clear();
    refresh(m_sim.snapshot());
}

void MainWindow::stepOnce() {
    if (!m_sim.hasMoreEvents()) { toggleRun(false); statusBar()->showMessage("Simulation finished."); return; }
    refresh(m_sim.step());
}

void MainWindow::toggleRun(bool run) {
    if (run) m_timer.start(); else m_timer.stop();
    m_controls->setRunning(run);
}

void MainWindow::refresh(const gp::Snapshot& snap) {
    m_view->updateState(m_sim.model(), snap.state);
    m_kpi->setKpi(snap.kpi, snap.state.timeMin);
    m_log->appendEntries(snap.newLogs);
    m_alerts->refresh(m_sim.model(), snap.state, snap.kpi);
    m_chart->addPoint(snap.state.timeMin, snap.kpi.demandMW, snap.kpi.servedMW, snap.kpi.generationMW, snap.kpi.socPct);
}

void MainWindow::onLineClicked(int lineId) {
    gp::Event e;
    e.type = m_sim.state().lineUp[lineId] ? gp::EventType::LineFail : gp::EventType::LineRepair;
    e.targetId = lineId;
    refresh(m_sim.applyNow(e));
}

void MainWindow::onNodeClicked(int nodeId) {
    const gp::Node& n = m_sim.model().nodes[nodeId];
    gp::Event e; e.targetId = nodeId;
    bool online = m_sim.state().nodeOnline[nodeId];
    if (n.type == gp::NodeType::Load) return;                         // loads are not failed from the GUI
    if (n.type == gp::NodeType::Generator)       e.type = online ? gp::EventType::GenFail     : gp::EventType::GenRepair;
    else if (n.type == gp::NodeType::Battery)    e.type = online ? gp::EventType::BatteryFail : gp::EventType::BatteryRepair;
    else                                         e.type = online ? gp::EventType::NodeFail    : gp::EventType::NodeRepair;
    refresh(m_sim.applyNow(e));
}
