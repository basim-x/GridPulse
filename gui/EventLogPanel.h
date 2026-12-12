#pragma once
#include <QPlainTextEdit>
#include "gridpulse/core/Types.h"


class EventLogPanel : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit EventLogPanel(QWidget* parent = nullptr);
    void appendEntries(const gp::Vec<gp::LogEntry>& entries);
};
