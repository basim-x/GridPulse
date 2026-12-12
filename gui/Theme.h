#pragma once

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QStyleHints>

namespace Theme {

// ---- window / text ----
inline const QColor kWindow   (0xE2, 0xE6, 0xEB);   // soft grey window background
inline const QColor kPanel    (0xF1, 0xF3, 0xF6);   // light grey panels (group boxes, chart)
inline const QColor kCard     (0xFB, 0xFC, 0xFD);   // near-white cards and text boxes (they stand out from the grey)
inline const QColor kBorder   (0xB4, 0xBE, 0xC9);   // panel / card borders
inline const QColor kGrid     (0xD3, 0xD9, 0xE1);   // chart grid lines
inline const QColor kText     (0x1B, 0x26, 0x33);   // near-black text
inline const QColor kMutedText(0x52, 0x60, 0x70);   // secondary text
inline const QColor kAccent   (0x1F, 0x6F, 0xEB);   // buttons / selection
inline const QColor kScene    (0xE8, 0xEC, 0xF1);   // network drawing background (soft grey)

// ---- network drawing ----
inline const QColor kHealthy   (0x1E, 0x9E, 0x5A);  // green  : healthy / fully served
inline const QColor kIdle      (0x9C, 0xAA, 0xB9);  // grey   : healthy but carrying no power
inline const QColor kWarning   (0xF0, 0x9A, 0x1A);  // orange : >80% loaded / partly served
inline const QColor kFault     (0xD6, 0x3C, 0x3C);  // red    : down / disconnected / offline
inline const QColor kGenerator (0x1F, 0x6F, 0xEB);  // blue   : generator running
inline const QColor kSubstation(0x6B, 0x7A, 0x8C);  // slate  : substation
inline const QColor kBattery   (0xE3, 0xB5, 0x0A);  // gold   : battery
inline const QColor kBatteryLine(0xB8, 0x80, 0x00); // darker gold for the SOC curve (readable on light backgrounds)
inline const QColor kOutline   (0x1B, 0x26, 0x33);  // node outline

// ---- log / KPI text colours ----
inline const QColor kLogFault   (0xB4, 0x23, 0x18);
inline const QColor kLogRestore (0x16, 0x7A, 0x45);
inline const QColor kLogWarn    (0xB4, 0x5F, 0x06);

inline void applyTheme(QApplication& app) {
    app.setStyle("Fusion");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif
    QFont f = app.font(); f.setPointSize(10); app.setFont(f);
    QPalette p;
    p.setColor(QPalette::Window,          kWindow);
    p.setColor(QPalette::WindowText,      kText);
    p.setColor(QPalette::Base,            kCard);
    p.setColor(QPalette::AlternateBase,   kPanel);
    p.setColor(QPalette::Text,            kText);
    p.setColor(QPalette::PlaceholderText, kMutedText);
    p.setColor(QPalette::Button,          QColor(0xF3, 0xF5, 0xF8));
    p.setColor(QPalette::ButtonText,      kText);
    p.setColor(QPalette::ToolTipBase,     kCard);
    p.setColor(QPalette::ToolTipText,     kText);
    p.setColor(QPalette::Highlight,       kAccent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link,            kAccent);
    p.setColor(QPalette::Disabled, QPalette::Text,       kMutedText);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, kMutedText);
    app.setPalette(p);
    app.setStyleSheet(
        "QGroupBox { font-weight: bold; border: 1px solid #B4BEC9; border-radius: 8px; margin-top: 14px; padding: 14px 10px 8px 10px; background: #F1F3F6; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #1B2633; }"
        "QPushButton { background: #F3F5F8; border: 1px solid #A9B4C0; border-radius: 6px; padding: 6px 16px; color: #1B2633; }"
        "QPushButton:hover { background: #FFFFFF; }"
        "QPushButton:checked { background: #1F6FEB; color: white; border-color: #1858BC; }"
        "QPlainTextEdit { background: #FBFCFD; border: 1px solid #B4BEC9; border-radius: 6px; padding: 4px; font-family: Consolas, 'Courier New', monospace; font-size: 10pt; }"
        "QListWidget { background: #FBFCFD; border: 1px solid #B4BEC9; border-radius: 6px; padding: 3px; }"
        "QComboBox { background: #FBFCFD; border: 1px solid #A9B4C0; border-radius: 6px; padding: 4px 8px; color: #1B2633; }"
        "QSplitter::handle { background: #CDD4DD; }"
        "QMenuBar { background: #E2E6EB; color: #1B2633; }"
        "QStatusBar { background: #E2E6EB; color: #52606F; }"
        "QLabel { color: #1B2633; }");
}

}  // namespace Theme
