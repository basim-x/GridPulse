#include "LoadChartWidget.h"
#include <QFont>
#include <QPainter>
#include <QPolygonF>
#include <algorithm>
#include <cmath>
#include "Theme.h"

LoadChartWidget::LoadChartWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(190);
    setAutoFillBackground(true);
}

void LoadChartWidget::clear() { m_pts.clear(); update(); }

void LoadChartWidget::addPoint(int t, double demand, double served, double gen, double soc) {
    if (!m_pts.isEmpty() && m_pts.last().t == t) m_pts.last() = {t, demand, served, gen, soc};   // same moment: overwrite
    else m_pts.push_back({t, demand, served, gen, soc});
    if (m_pts.size() > 4000) m_pts.remove(0, 500);
    update();
}

static QString hhmm(int t) { return QString("%1:%2").arg(t / 60, 2, 10, QChar('0')).arg(t % 60, 2, 10, QChar('0')); }

void LoadChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Theme::kPanel);
    QFont small("Segoe UI", 9), bold("Segoe UI", 10, QFont::Bold);
    p.setFont(small);

    const int rightMargin = m_showSoc ? 56 : 18;
    const QRect plot = rect().adjusted(54, 38, -rightMargin, -44);
    const QColor cDemand = Theme::kSubstation, cServed = Theme::kHealthy, cGen = Theme::kGenerator, cSoc = Theme::kBatteryLine;

    // ---- title + legend ----
    p.setFont(bold); p.setPen(Theme::kText);
    p.drawText(QPoint(12, 20), "Power (MW)");
    p.setFont(small);
    int x = 104;
    struct L { QColor c; QString name; Qt::PenStyle st; bool show; };
    const L items[] = {{cDemand, "demand", Qt::DashLine, true}, {cServed, "served", Qt::SolidLine, true},
                       {cGen, "generation", Qt::SolidLine, true}, {cSoc, "battery SOC (right)", Qt::DotLine, m_showSoc}};
    for (const L& l : items) {
        if (!l.show) continue;
        p.setPen(QPen(l.c, 3, l.st)); p.drawLine(x, 15, x + 20, 15);
        p.setPen(Theme::kText);       p.drawText(QPoint(x + 25, 19), l.name);
        x += 25 + p.fontMetrics().horizontalAdvance(l.name) + 14;
    }

    // ---- plot area ----
    p.fillRect(plot, Theme::kCard);
    if (m_pts.size() < 2) {
        p.setPen(QPen(Theme::kBorder, 1)); p.drawRect(plot);
        p.setPen(Theme::kMutedText);
        p.drawText(plot, Qt::AlignCenter, "Press Step or Run to record the curves");
        return;
    }

    const int t0 = m_pts.first().t, t1 = std::max(t0 + 1, m_pts.last().t);
    double ymax = 1;
    for (const Point& q : m_pts) ymax = std::max({ymax, q.demand, q.served, q.gen});
    const double step = ymax <= 20 ? 5.0 : 10.0;
    ymax = std::max(10.0, std::ceil(ymax / step) * step);

    auto X = [&](int t) { return plot.left() + double(t - t0) / (t1 - t0) * plot.width(); };
    auto Y = [&](double v) { return plot.bottom() - v / ymax * plot.height(); };
    auto Ysoc = [&](double pct) { return plot.bottom() - pct / 100.0 * plot.height(); };

    // grid lines + axis labels
    for (int i = 0; i <= 4; ++i) {
        const double y = plot.bottom() - plot.height() * i / 4.0;
        p.setPen(QPen(Theme::kGrid, 1)); p.drawLine(plot.left(), int(y), plot.right(), int(y));
        p.setPen(Theme::kMutedText);
        p.drawText(QRectF(0, y - 9, plot.left() - 7, 18), Qt::AlignRight | Qt::AlignVCenter, QString::number(ymax * i / 4.0, 'f', 0));
        if (m_showSoc) {
            p.setPen(cSoc);
            p.drawText(QRectF(plot.right() + 7, y - 9, rightMargin - 8, 18), Qt::AlignLeft | Qt::AlignVCenter, QString("%1%").arg(25 * i));
        }
    }
    for (int i = 0; i <= 4; ++i) {                                    // vertical grid + time labels
        const int t = t0 + (t1 - t0) * i / 4;
        const double xx = X(t);
        if (i > 0 && i < 4) { p.setPen(QPen(Theme::kGrid, 1, Qt::DotLine)); p.drawLine(int(xx), plot.top(), int(xx), plot.bottom()); }
        p.setPen(Theme::kMutedText);
        p.drawText(QRectF(xx - 24, plot.bottom() + 5, 48, 16), Qt::AlignCenter, hhmm(t));
    }
    p.setPen(Theme::kMutedText);                                       // axis captions
    p.drawText(QRectF(plot.left(), plot.bottom() + 24, plot.width(), 16), Qt::AlignCenter, "simulated time (hh:mm)");
    p.setPen(QPen(Theme::kBorder, 1)); p.drawRect(plot);

    // ---- curves ----
    p.setClipRect(plot.adjusted(-1, -2, 1, 2));
    auto draw = [&](auto valueOf, const QColor& c, Qt::PenStyle st, qreal w) {
        QPolygonF poly;
        for (const Point& q : m_pts) poly << QPointF(X(q.t), valueOf(q));
        p.setPen(QPen(c, w, st, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(poly);
    };
    draw([&](const Point& q) { return Y(q.demand); }, cDemand, Qt::DashLine, 2);
    draw([&](const Point& q) { return Y(q.gen); },    cGen,    Qt::SolidLine, 2);
    if (m_showSoc) draw([&](const Point& q) { return Ysoc(q.soc); }, cSoc, Qt::DotLine, 3);
    draw([&](const Point& q) { return Y(q.served); }, cServed, Qt::SolidLine, 3);
}
