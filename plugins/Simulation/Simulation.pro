QT += core
QT -= gui

TEMPLATE = lib
CONFIG += plugin c++11

TARGET = SimulationEngine
DESTDIR = ../../output/plugins

# Shared interfaces
INCLUDEPATH += ../../shared

HEADERS += \
    SimulationEnginePlugin.h

SOURCES += \
    SimulationEnginePlugin.cpp

# Handle Windows DLL naming
win32 {
    CONFIG(debug, debug|release): TARGET = $$join(TARGET,,,d)
}
