#include <QApplication>
#include "ui/MainWindow.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setApplicationName("ProCalc");
    app.setApplicationVersion("0.3.0");
    MainWindow window;
    window.show();
    return app.exec();
}