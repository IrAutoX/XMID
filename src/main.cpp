#include "MainWindow.h"
#include <QApplication>
#include <QFont>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("XMID Studio");
    QApplication::setOrganizationName("IrAutoX");
    QApplication::setApplicationVersion("0.1.0");
    app.setStyle("Fusion");
    app.setFont(QFont("Segoe UI", 10));
    MainWindow window;
    window.show();
    return app.exec();
}
