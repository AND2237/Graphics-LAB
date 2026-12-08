#include "app/Localization.h"
#include "app/MainWindow.h"

#include <QApplication>
#include <QLocale>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("GRAPHICS_LAB"));
    QApplication::setApplicationName(QStringLiteral("GRAPHICS LAB"));
    QApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    QLocale::setDefault(QLocale::c());

    Localization localization;
    localization.initializeFromSettings();

    MainWindow window(&localization);
    window.show();

    return app.exec();
}
