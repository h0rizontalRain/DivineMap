#include "core/Logger.h"
#include "core/Settings.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("DivineMap"));
    QCoreApplication::setApplicationName(QStringLiteral("DivineMap"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    DivineMap::Settings settings;
    DivineMap::Logger::initialize(settings.logDirectory());

    DivineMap::MainWindow window;
    window.show();
    return app.exec();
}
