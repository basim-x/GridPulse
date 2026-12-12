#pragma once
#include <QVector>
#include <QWidget>


class LoadChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit LoadChartWidget(QWidget* parent = nullptr);
    void clear();
    void setShowSoc(bool show) { m_showSoc = show; update(); }
    void addPoint(int timeMin, double demandMW, double servedMW, double generationMW, double socPct);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    struct Point { int t; double demand, served, gen, soc; };
    QVector<Point> m_pts;
    bool m_showSoc = true;
};
