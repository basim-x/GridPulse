#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>
#include "MainWindow.h"
#include "Theme.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    Theme::applyTheme(app);
    QCommandLineParser cli;
    cli.addHelpOption();
    QCommandLineOption shot("screenshot", "Save a PNG after <steps> simulation steps and quit (for the report).", "file.png");
    QCommandLineOption steps("steps", "Number of simulation steps before the screenshot.", "n", "0");
    QCommandLineOption scen("scenario", "Open this .grid file at start-up.", "file.grid");
    cli.addOption(shot); cli.addOption(steps); cli.addOption(scen);
    cli.process(app);

    MainWindow w;
    w.resize(1280, 760);
    if (cli.isSet(scen)) w.openScenario(cli.value(scen));
    w.show();
    if (cli.isSet(shot)) {
        QTimer::singleShot(400, [&]() {
            for (int i = 0; i < cli.value(steps).toInt(); ++i) w.stepForScreenshot();
            w.grab().save(cli.value(shot));
            QApplication::quit();
        });
    }
    return app.exec();
}
