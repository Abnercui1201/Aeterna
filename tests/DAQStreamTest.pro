QT += core
QT -= gui

TARGET = DAQStreamTest
CONFIG += console
TEMPLATE = app

INCLUDEPATH += ../core \
               ../shared \
               ../framework

HEADERS += ../core/ServiceBus.h \
           ../core/OscilloscopeManager.h \
           ../core/PluginManager.h \
           ../shared/IMotionEngine.h

SOURCES += DAQStreamTest.cpp \
           ../core/ServiceBus.cpp \
           ../core/OscilloscopeManager.cpp \
           ../core/PluginManager.cpp

# Note: The test will dynamically load the SimulationEngine.dll from the plugins folder
