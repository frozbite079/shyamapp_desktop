#include "mainwindow.h"
#include "logindialog.h"
#include "theme.h"

#include <QApplication>
#include <QIcon>
#include <QCommandLineParser>
#include <QSettings>
#include <QTimer>

// Debug builds (development) talk to the local backend; release builds to the hosted server.
#ifdef QT_NO_DEBUG
static const char *kDefaultServer = "http://44.220.142.216:8000";
#else
static const char *kDefaultServer = "http://127.0.0.1:8000";
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Pynatic");
    QApplication::setApplicationName("Shyam Admin");
    QApplication::setApplicationDisplayName("Shyam Agencies Dabhoi");
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/app_icon.png")));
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

    // Screenshot mode is for automated checks and skips the sign-in screen.
    const bool skipLogin = parser.isSet(shotOpt);
    if (!skipLogin) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted)
            return 0;
    }

    MainWindow window(server);
    QObject::connect(&window, &MainWindow::signOutRequested, [&window]() {
        window.hide();
        window.lock();
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) {
            QApplication::quit();
            return;
        }
        window.show();
        window.unlock();
    });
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
