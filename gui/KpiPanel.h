#pragma once
#include <QGroupBox>
#include "gridpulse/core/Types.h"

class QLabel;


class KpiPanel : public QGroupBox {
    Q_OBJECT
public:
    explicit KpiPanel(QWidget* parent = nullptr);
    void setHasBattery(bool has) { m_hasBattery = has; }    // scenario without a battery shows "n/a"
    void setKpi(const gp::Kpi& k, gp::Minutes timeMin);
private:
    QLabel *m_cardAvail, *m_cardSoc, *m_cardUnserved;
    QLabel *m_time, *m_gen, *m_demand, *m_served, *m_hours, *m_reserve, *m_critical, *m_faults, *m_overload;
    bool m_hasBattery = true;
};
