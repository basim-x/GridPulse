#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QVector>
#include "gridpulse/core/Types.h"

class QGraphicsLineItem;
class QGraphicsSimpleTextItem;
class QAbstractGraphicsShapeItem;

class TopologyView : public QGraphicsView {
    Q_OBJECT
public:
    explicit TopologyView(QWidget* parent = nullptr);
    void setModel(const gp::GridModel& model);
    void updateState(const gp::GridModel& model, const gp::GridState& s);

signals:
    void lineClicked(int lineId);
    void nodeClicked(int nodeId);

protected:
    void mousePressEvent(QMouseEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    QGraphicsScene m_scene;
    QVector<QGraphicsLineItem*> m_lineItems;
    QVector<QGraphicsSimpleTextItem*> m_lineLabels;
    QVector<QAbstractGraphicsShapeItem*> m_nodeItems;
    QVector<QGraphicsSimpleTextItem*> m_nodeLabels;
};
