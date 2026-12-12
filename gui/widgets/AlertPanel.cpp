#include "AlertPanel.h"
#include <QListWidget>
#include <QVBoxLayout>
#include <algorithm>
#include "Theme.h"
#include "gridpulse/core/Grid.h"

namespace {
struct Alert { int severity; QString text; };          // 2 = critical (red), 1 = warning (orange)
}

AlertPanel::AlertPanel(QWidget* parent) : QGroupBox("Alerts", parent) {
    auto* v = new QVBoxLayout(this);
    m_list = new QListWidget;
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setMinimumHeight(96);
    v->addWidget(m_list);
}

void AlertPanel::refresh(const gp::GridModel& m, const gp::GridState& s, const gp::Kpi& /*k*/) {
    QVector<Alert> alerts;
    for (int l = 0; l < (int)m.lines.size(); ++l) {
        QString name = QString::fromStdString(gp::lineLabel(m, l));
        if (!s.lineUp[l]) alerts.push_back({2, QString("Line %1 is DOWN").arg(name)});
        else if (s.lineState[l] == gp::LineState::Overloaded)
            alerts.push_back({1, QString("Line %1 at %2% of its rating").arg(name).arg(int(100.0 * s.lineFlowMW[l] / m.lines[l].capacityMW + 0.5))});
    }
    int shedLowTier = 0;
    for (int n = 0; n < (int)m.nodes.size(); ++n) {
        const gp::Node& nd = m.nodes[n];
        QString name = QString::fromStdString(nd.name);
        switch (nd.type) {
        case gp::NodeType::Generator:
            if (!s.nodeOnline[n])           alerts.push_back({2, QString("Generator %1 is offline").arg(name)});
            else if (s.genFuelMWh[n] <= 0)  alerts.push_back({1, QString("Generator %1 is out of fuel").arg(name)});
            break;
        case gp::NodeType::Battery: {
            double pct = nd.batEnergyMWh > 0 ? 100.0 * s.batSocMWh[n] / nd.batEnergyMWh : 0.0;
            if (!s.nodeOnline[n])           alerts.push_back({2, QString("Battery %1 is offline").arg(name)});
            else if (s.batSocMWh[n] <= 1e-9) alerts.push_back({2, QString("Battery %1 is EMPTY").arg(name)});
            else if (pct < 20.0)            alerts.push_back({1, QString("Battery %1 low (%2%)").arg(name).arg(int(pct + 0.5))});
            break; }
        case gp::NodeType::Substation:
            if (!s.nodeOnline[n]) alerts.push_back({2, QString("Substation %1 is offline").arg(name)});
            break;
        case gp::NodeType::Load: {
            if (s.loadState[n] == gp::LoadState::Powered) break;
            double demand = gp::loadDemandMW(nd, s.demandScale[n]);
            if (nd.tier <= 2)
                alerts.push_back({nd.tier == 1 ? 2 : 1,
                                  QString("Tier-%1 %2: %3 of %4 MW served").arg(nd.tier).arg(name)
                                      .arg(s.servedMW[n], 0, 'f', 1).arg(demand, 0, 'f', 1)});
            else ++shedLowTier;
            break; }
        }
    }
    if (shedLowTier > 0) alerts.push_back({1, QString("%1 lower-tier load(s) are being shed").arg(shedLowTier)});
    std::stable_sort(alerts.begin(), alerts.end(), [](const Alert& a, const Alert& b) { return a.severity > b.severity; });

    m_list->clear();
    if (alerts.isEmpty()) {
        auto* it = new QListWidgetItem("All systems normal");
        it->setForeground(Theme::kLogRestore);
        m_list->addItem(it);
    }
    for (const Alert& a : alerts) {
        auto* it = new QListWidgetItem(QString::fromUtf8(a.severity == 2 ? "\xE2\x97\x8F  " : "\xE2\x96\xB2  ") + a.text);
        it->setForeground(a.severity == 2 ? Theme::kLogFault : Theme::kLogWarn);
        m_list->addItem(it);
    }
    setTitle(alerts.isEmpty() ? QString("Alerts") : QString("Alerts (%1)").arg(alerts.size()));
}
