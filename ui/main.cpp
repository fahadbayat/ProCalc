#include <QApplication>
#include <QIcon>
#include <QSettings>
#include "ui/MainWindow.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setOrganizationName("ProCalc");
    app.setApplicationName("ProCalc");
    app.setApplicationVersion("1.0.3");
#ifdef Q_OS_WIN
    QSettings::setDefaultFormat(QSettings::IniFormat);
#endif
    app.setWindowIcon(QIcon(":/icons/procalc.png"));
    MainWindow window;
    window.show();
    return app.exec();
}