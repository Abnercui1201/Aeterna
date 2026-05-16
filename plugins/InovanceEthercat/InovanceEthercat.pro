QT       += core
QT       -= gui

TARGET = InovanceEthercat
TEMPLATE = lib
CONFIG += plugin

BIN_DIR = $$PWD/../../output/plugins
DESTDIR = $$BIN_DIR
MOC_DIR = $${BIN_DIR}/.moc/$$TARGET
OBJECTS_DIR = $${BIN_DIR}/.obj/$$TARGET

CONFIG += c++14

DEFINES += DLL64_PATH=\\\"$$replace(BIN_DIR, /, \\)\\\"

SOURCES += \
    InovanceEthercatPlugin.cpp

HEADERS += \
    InovanceEthercatPlugin.h

INCLUDEPATH += \
    $$PWD/../../dll64 \
    $$PWD/../../shared

LIBS += -L$$PWD/../../dll64 -lIMC_Library_x64