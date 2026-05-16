QT += core
QT -= gui

TEMPLATE = lib
CONFIG += plugin c++11

TARGET = LeadshineEthercat
DESTDIR = ../../output/plugins

# Shared interfaces
INCLUDEPATH += ../../shared \
               ../../dll64

# Leadshine SDK
LIBS += -L../../dll64 -lLTDMC

HEADERS += \
    LeadshineEthercatPlugin.h

SOURCES += \
    LeadshineEthercatPlugin.cpp

# Handle Windows DLL naming
win32 {
    CONFIG(debug, debug|release): TARGET = $$join(TARGET,,,d)
}
