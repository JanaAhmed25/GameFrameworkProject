#include "mainWindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("XO Arcade Studio");

    QFont baseFont("Segoe UI", 10);
    baseFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(baseFont);

    MainWindow w;
    w.show();
    return app.exec();
}