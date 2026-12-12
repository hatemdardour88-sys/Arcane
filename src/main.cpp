#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("ARCANE");
    QCoreApplication::setApplicationName("ARCANE");
    QCoreApplication::setApplicationVersion("0.1.0");

    app.setWindowIcon(QIcon(":/assets/arcane.png"));

    MainWindow window;
    window.show();
    return app.exec();
}
