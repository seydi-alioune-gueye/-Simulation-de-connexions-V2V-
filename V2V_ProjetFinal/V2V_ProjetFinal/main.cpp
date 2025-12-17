#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow mainWindow;
    mainWindow.setWindowTitle("Master 1 IM - Projet Réseaux Mobiles présenté par Alioune && Zakaria");
    mainWindow.showMaximized(); // Démarrer en plein écran

    return app.exec();
}
