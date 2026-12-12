#pragma once
#include <QGroupBox>
#include "gridpulse/core/Types.h"

class QListWidget;

class AlertPanel : public QGroupBox {
    Q_OBJECT
public:
    explicit AlertPanel(QWidget* parent = nullptr);
    void refresh(const gp::GridModel& m, const gp::GridState& s, const gp::Kpi& k);
private:
    QListWidget* m_list;
};
