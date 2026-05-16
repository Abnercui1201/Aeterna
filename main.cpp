#include "mainwindow.h"
#include <QApplication>
#include "LogHandler.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // Start logging system
    LogHandler::getInstance()->start();
    LogHandler::getInstance()->info("Application starting...");

    MainWindow w;
    w.show();
    
    int result = a.exec();
    
    // Stop logging system
    LogHandler::getInstance()->info("Application exiting...");
    LogHandler::getInstance()->stop();
    
    return result;
}
