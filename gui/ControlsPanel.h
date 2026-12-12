#pragma once
#include <QWidget>

class QComboBox;
class QPushButton;
class QSlider;

class ControlsPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlsPanel(QWidget* parent = nullptr);
    void setScenarios(const QStringList& fullPaths);
    void selectScenario(const QString& path);
    void setRunning(bool running);
    int intervalMs() const;
signals:
    void scenarioChosen(const QString& path);
    void stepRequested();
    void runToggled(bool run);
    void resetRequested();
    void speedChanged(int intervalMs);
private:
    QComboBox* m_scenario;
    QPushButton *m_step, *m_run, *m_reset;
    QSlider* m_speed;
};
