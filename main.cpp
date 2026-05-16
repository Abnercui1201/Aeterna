#include "mainwindow.h"
#include "framework/Core/Application.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    MainWindow w;
    
    if (!w.isInitialized()) {
        QMessageBox::critical(nullptr, "Initialization Failed", 
            "Application failed to initialize. Please check the configuration.");
        return -1;
    }
    
    w.show();
    return a.exec();
}
