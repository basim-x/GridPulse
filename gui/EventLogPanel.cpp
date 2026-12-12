#include "EventLogPanel.h"
#include <QScrollBar>
#include <QString>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include "Theme.h"
#include "gridpulse/sim/Logger.h"

EventLogPanel::EventLogPanel(QWidget* parent) : QPlainTextEdit(parent) {
    setReadOnly(true);
    setMaximumBlockCount(5000);
    setPlaceholderText("Audit log: every fault, repair and shedding decision appears here.");
}

void EventLogPanel::appendEntries(const gp::Vec<gp::LogEntry>& entries) {
    for (const gp::LogEntry& e : entries) {
        QString text = QString("[%1] %2").arg(QString::fromStdString(gp::Logger::formatTime(e.timeMin)),
                                              QString::fromStdString(e.text));
        QColor c = Theme::kText;
        if (text.contains("FAULT") || text.contains("PROTECTION") || text.contains("Disconnected")) c = Theme::kLogFault;
        else if (text.contains("RESTORED") || text.contains("Restoration"))                                                         c = Theme::kLogRestore;
        else if (text.contains("Partial") || text.contains("empty") || text.contains("out of fuel")) c = Theme::kLogWarn;
        QTextCharFormat fmt; fmt.setForeground(c);
        QTextCursor cur(document());
        cur.movePosition(QTextCursor::End);
        if (!document()->isEmpty()) cur.insertBlock();
        cur.insertText(text, fmt);
    }
    verticalScrollBar()->setValue(verticalScrollBar()->maximum());
}
