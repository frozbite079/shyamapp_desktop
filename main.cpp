#include "mainwindow.h"
#include "theme.h"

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
    QApplication::setStyle("Fusion");
    app.setStyleSheet(appStyleSheet());

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption serverOpt("server", "Server address (overrides the saved one).", "url");
    QCommandLineOption shotOpt("screenshot", "Save a screenshot after the first load and exit.", "file");
    QCommandLineOption pageOpt("page", "Open on page 0=Dashboard, 1=Inventory, 2=Packages.", "n", "0");
    parser.addOption(pageOpt);
    QCommandLineOption collapsedOpt("collapsed", "Start with the side menu collapsed.");
    parser.addOption(collapsedOpt);
    parser.addOption(serverOpt);
    parser.addOption(shotOpt);
    parser.process(app);

    QString server = parser.isSet(serverOpt) ? parser.value(serverOpt)
                                              : QSettings().value("serverUrl", kDefaultServer).toString();

    MainWindow window(server);
    window.show();
    if (parser.isSet(collapsedOpt))
        window.setSidebarCollapsed(true);
    window.showPage(parser.value(pageOpt).toInt());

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
