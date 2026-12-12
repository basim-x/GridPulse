#include "KpiPanel.h"
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include "Theme.h"

namespace {

QLabel* boldValue() {
    auto* l = new QLabel("-");
    QFont f = l->font(); f.setBold(true); l->setFont(f);
    return l;
}

// A white "card": small caption on top, big coloured number below.
QLabel* makeCard(QHBoxLayout* row, const QString& caption) {
    auto* frame = new QFrame;
    frame->setObjectName("kpiCard");
    frame->setStyleSheet("QFrame#kpiCard { background: #FBFCFD; border: 1px solid #B4BEC9; border-radius: 8px; }");
    auto* v = new QVBoxLayout(frame);
    v->setContentsMargins(10, 6, 10, 8);
    v->setSpacing(0);
    auto* cap = new QLabel(caption);
    cap->setStyleSheet("color: #52606F; font-size: 9pt; border: none; background: transparent;");
    auto* val = new QLabel("-");
    v->addWidget(cap);
    v->addWidget(val);
    row->addWidget(frame, 1);
    return val;
}

void setBig(QLabel* l, const QString& text, const QColor& c) {
    l->setText(text);
    l->setStyleSheet(QString("color: %1; font-size: 22pt; font-weight: bold; border: none; background: transparent;").arg(c.name()));
}

}  // namespace

KpiPanel::KpiPanel(QWidget* parent) : QGroupBox("Live KPIs", parent) {
    auto* col = new QVBoxLayout(this);
    col->setSpacing(10);

    auto* cards = new QHBoxLayout;
    cards->setSpacing(8);
    m_cardAvail    = makeCard(cards, "Availability");
    m_cardSoc      = makeCard(cards, "Battery SOC");
    m_cardUnserved = makeCard(cards, "Unserved MWh");
    col->addLayout(cards);

    auto* f = new QFormLayout;
    f->setVerticalSpacing(5);
    f->addRow("Simulation time",    m_time = boldValue());
    f->addRow("Generation",         m_gen = boldValue());
    f->addRow("Demand",             m_demand = boldValue());
    f->addRow("Served",             m_served = boldValue());
    f->addRow("Battery hours left", m_hours = boldValue());
    f->addRow("Reserve",            m_reserve = boldValue());
    f->addRow("Tier 1+2 coverage",  m_critical = boldValue());
    f->addRow("Active faults",      m_faults = boldValue());
    f->addRow("Overload warnings",  m_overload = boldValue());
    col->addLayout(f);

    setBig(m_cardAvail, "-", Theme::kMutedText);
    setBig(m_cardSoc, "-", Theme::kMutedText);
    setBig(m_cardUnserved, "-", Theme::kMutedText);
}

void KpiPanel::setKpi(const gp::Kpi& k, gp::Minutes t) {
    m_time->setText(QString("%1:%2").arg(t / 60, 2, 10, QChar('0')).arg(t % 60, 2, 10, QChar('0')));
    m_gen->setText(QString("%1 MW").arg(k.generationMW, 0, 'f', 1));
    m_demand->setText(QString("%1 MW").arg(k.demandMW, 0, 'f', 1));
    m_served->setText(QString("%1 MW").arg(k.servedMW, 0, 'f', 1));
    m_hours->setText(k.batteryHoursLeft < 0 ? QString("-") : QString("%1 h").arg(k.batteryHoursLeft, 0, 'f', 1));
    m_reserve->setText(QString("%1 MW").arg(k.reserveMW, 0, 'f', 1));
    m_critical->setText(QString("%1 %").arg(k.criticalCoveragePct, 0, 'f', 0));
    m_faults->setText(QString::number(k.activeFaults));
    m_overload->setText(QString::number(k.overloadWarnings));

    const double a = k.availabilityPct;
    setBig(m_cardAvail, QString("%1%").arg(int(a + 0.5)), a >= 99.5 ? Theme::kLogRestore : a >= 60 ? Theme::kLogWarn : Theme::kLogFault);
    if (m_hasBattery)
        setBig(m_cardSoc, QString("%1%").arg(int(k.socPct + 0.5)), k.socPct > 50 ? Theme::kLogRestore : k.socPct > 20 ? Theme::kLogWarn : Theme::kLogFault);
    else
        setBig(m_cardSoc, "n/a", Theme::kMutedText);
    setBig(m_cardUnserved, k.unservedMWh >= 1000 ? QString::number(k.unservedMWh, 'f', 0) : QString::number(k.unservedMWh, 'f', 1),
           k.unservedMWh < 0.05 ? Theme::kLogRestore : Theme::kLogWarn);
}
