#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QSettings>
#include <QTimer>

static const char *kDefaultServer = "http://44.220.142.216:8000";

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Pynatic");
    QApplication::setApplicationName("Shyam Admin");

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption serverOpt("server", "Server address (overrides the saved one).", "url");
    QCommandLineOption shotOpt("screenshot", "Save a screenshot after the first load and exit.", "file");
    parser.addOption(serverOpt);
    parser.addOption(shotOpt);
    parser.process(app);

    QString server = parser.isSet(serverOpt) ? parser.value(serverOpt)
                                              : QSettings().value("serverUrl", kDefaultServer).toString();

    MainWindow window(server);
    window.show();

    if (parser.isSet(shotOpt)) {
        const QString file = parser.value(shotOpt);
        window.onFirstLoadFinished([&window, file]() {
            QTimer::singleShot(200, [&window, file]() {
                window.grab().save(file);
                QApplication::exit(0);
            });
        });
    }
    return app.exec();
}
