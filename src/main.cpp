#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QScreen>
#include <QPixmap>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("ARCANE");
    QCoreApplication::setApplicationName("ARCANE");
    QCoreApplication::setApplicationVersion("0.1.0");

    app.setWindowIcon(QIcon(":/assets/arcane.png"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption smokeOption("smoke-test",
        "Launch ARCANE, verify the main window appears, then exit.");
    const QCommandLineOption screenshotOption(QStringList{"screenshot"},
        "Capture the main window during a smoke test.", "path");
    parser.addOption(smokeOption);
    parser.addOption(screenshotOption);
    parser.process(app);

    MainWindow window;
    window.show();

    if (parser.isSet(smokeOption)) {
        const QString screenshotPath = parser.value(screenshotOption);
        QTimer::singleShot(5000, &app, [&app, &window, screenshotPath] {
            if (!window.isVisible()) {
                app.exit(2);
                return;
            }
            const QPixmap appIcon = window.windowIcon().pixmap(QSize(32, 32));
            if (window.windowIcon().isNull() || appIcon.isNull()) {
                app.exit(5);
                return;
            }
            if (!screenshotPath.isEmpty()) {
                QScreen *screen = window.screen();
                if (!screen) {
                    app.exit(3);
                    return;
                }
                if (!screen->availableGeometry().contains(window.frameGeometry())) {
                    app.exit(6);
                    return;
                }
                const QPixmap capture = screen->grabWindow(window.winId());
                if (capture.isNull() || !capture.save(screenshotPath)) {
                    app.exit(4);
                    return;
                }
            }
            app.exit(0);
        });
    }

    return app.exec();
}
