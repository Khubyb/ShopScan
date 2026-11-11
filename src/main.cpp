#include "MainWindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName("ScanShop");
    QApplication::setOrganizationName("ScanShop Team");

    QFont appFont("Segoe UI", 10);
    app.setFont(appFont);

    MainWindow window;
    window.show();

    return app.exec();
}

