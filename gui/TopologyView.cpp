#include "TopologyView.h"
#include <QBrush>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QMouseEvent>
#include <QPen>
#include <QFont>
#include "Theme.h"
#include "gridpulse/core/Grid.h"

namespace {
const QColor& kGreen = Theme::kHealthy;   const QColor& kRed = Theme::kFault;       const QColor& kOrange = Theme::kWarning;
const QColor& kGray  = Theme::kSubstation; const QColor& kBlue = Theme::kGenerator; const QColor& kYellow = Theme::kBattery;
constexpr int kRoleKind = 1;
}

TopologyView::TopologyView(QWidget* parent) : QGraphicsView(parent) {
    setScene(&m_scene);
    setRenderHint(QPainter::Antialiasing);
    setBackgroundBrush(QBrush(Theme::kScene));
    setFrameShape(QFrame::StyledPanel);
    setMinimumSize(500, 400);
}

void TopologyView::setModel(const gp::GridModel& m) {
    m_scene.clear();
    m_lineItems.clear(); m_lineLabels.clear(); m_nodeItems.clear(); m_nodeLabels.clear();

    for (const gp::Line& l : m.lines) {                                      // lines first (drawn underneath)
        const gp::Node& a = m.nodes[l.from]; const gp::Node& b = m.nodes[l.to];
        auto* li = m_scene.addLine(a.x, a.y, b.x, b.y, QPen(kGreen, 4));
        li->setData(0, l.id); li->setData(1, "line"); li->setZValue(0);
        auto* lab = m_scene.addSimpleText("");
        lab->setBrush(QBrush(Theme::kMutedText));
        lab->setFont(QFont("Segoe UI", 9, QFont::DemiBold));
        lab->setPos((a.x + b.x) / 2 + 4, (a.y + b.y) / 2 - 18);
        lab->setZValue(2);
        m_lineItems.push_back(li); m_lineLabels.push_back(lab);
    }
    for (const gp::Node& n : m.nodes) {
        QAbstractGraphicsShapeItem* item = nullptr;
        const double r = 20;
        if (n.type == gp::NodeType::Generator)       item = m_scene.addEllipse(n.x - r, n.y - r, 2 * r, 2 * r);
        else if (n.type == gp::NodeType::Substation) item = m_scene.addRect(n.x - 16, n.y - 16, 32, 32);
        else if (n.type == gp::NodeType::Battery)    item = m_scene.addRect(n.x - 22, n.y - 12, 44, 24);
        else                                         item = m_scene.addRect(n.x - 26, n.y - 18, 52, 36);
        item->setData(0, n.id); item->setData(1, "node"); item->setZValue(1);
        auto* lab = new QGraphicsSimpleTextItem(item);
        lab->setBrush(QBrush(Theme::kText));
        lab->setFont(QFont("Segoe UI", 10, QFont::DemiBold));
        lab->setPos(n.x - 30, n.type == gp::NodeType::Battery ? n.y - 46 : n.y + 24);   // battery label above, away from its line label
        m_nodeItems.push_back(item); m_nodeLabels.push_back(lab);
    }
    setSceneRect(m_scene.itemsBoundingRect().adjusted(-60, -50, 60, 70));
    fitInView(sceneRect(), Qt::KeepAspectRatio);
}

void TopologyView::updateState(const gp::GridModel& m, const gp::GridState& s) {
    for (int l = 0; l < m_lineItems.size(); ++l) {
        QPen pen(kGreen, 4);
        if (s.lineState[l] == gp::LineState::Down)            { pen.setColor(kRed); pen.setStyle(Qt::DashLine); }
        else if (s.lineState[l] == gp::LineState::Overloaded)   pen.setColor(kOrange);
        else if (s.lineFlowMW[l] <= 1e-9)                       pen.setColor(Theme::kIdle);            // healthy but idle
        m_lineItems[l]->setPen(pen);
        m_lineLabels[l]->setText(s.lineUp[l] ? QString("%1/%2").arg(s.lineFlowMW[l], 0, 'f', 1).arg(m.lines[l].capacityMW, 0, 'f', 0)
                                             : QString("DOWN"));
    }
    for (int n = 0; n < m_nodeItems.size(); ++n) {
        const gp::Node& nd = m.nodes[n];
        QColor c = kGray; QString text = QString::fromStdString(nd.name);
        switch (nd.type) {
        case gp::NodeType::Generator:
            c = s.nodeOnline[n] ? (s.genFuelMWh[n] > 0 ? kBlue : kOrange) : kRed;
            text += QString("\n%1/%2 MW").arg(s.genOutputMW[n], 0, 'f', 1).arg(nd.capacityMW, 0, 'f', 0);
            break;
        case gp::NodeType::Substation:
            c = s.nodeOnline[n] ? kGray : kRed; break;
        case gp::NodeType::Battery:
            c = s.nodeOnline[n] ? kYellow : kRed;
            text += QString("\nSOC %1%").arg(nd.batEnergyMWh > 0 ? 100.0 * s.batSocMWh[n] / nd.batEnergyMWh : 0.0, 0, 'f', 0);
            break;
        case gp::NodeType::Load:
            c = s.loadState[n] == gp::LoadState::Powered ? kGreen : s.loadState[n] == gp::LoadState::Partial ? kOrange : kRed;
            text += QString("  T%1\n%2/%3 MW").arg(nd.tier).arg(s.servedMW[n], 0, 'f', 1).arg(gp::loadDemandMW(nd, s.demandScale[n]), 0, 'f', 1);
            break;
        }
        m_nodeItems[n]->setBrush(QBrush(c));
        m_nodeItems[n]->setPen(QPen(Theme::kOutline, 1.5));
        m_nodeLabels[n]->setText(text);
    }
}

void TopologyView::mousePressEvent(QMouseEvent* e) {
    QGraphicsItem* it = itemAt(e->pos());
    while (it && !it->data(kRoleKind).isValid()) it = it->parentItem();
    if (it) {
        if (it->data(kRoleKind).toString() == "line") emit lineClicked(it->data(0).toInt());
        else                                          emit nodeClicked(it->data(0).toInt());
    }
    QGraphicsView::mousePressEvent(e);
}

void TopologyView::resizeEvent(QResizeEvent* e) {
    QGraphicsView::resizeEvent(e);
    if (!m_scene.items().isEmpty()) fitInView(sceneRect(), Qt::KeepAspectRatio);
}
