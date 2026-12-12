#pragma once
#include <QMainWindow>
#include <QTimer>
#include "gridpulse/sim/Simulator.h"

class TopologyView;
class KpiPanel;
class EventLogPanel;
class ControlsPanel;
class AlertPanel;
class LoadChartWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
    void stepForScreenshot() { stepOnce(); }
    void openScenario(const QString& path) { loadScenario(path); }
private slots:
    void openFile();
    void loadScenario(const QString& path);
    void stepOnce();
    void toggleRun(bool run);
    void resetSim();
    void onLineClicked(int lineId);
    void onNodeClicked(int nodeId);
private:
    void refresh(const gp::Snapshot& snap);

    gp::Simulator m_sim;
    QTimer m_timer;
    TopologyView* m_view;
    KpiPanel* m_kpi;
    EventLogPanel* m_log;
    ControlsPanel* m_controls;
    AlertPanel* m_alerts;
    LoadChartWidget* m_chart;
};
