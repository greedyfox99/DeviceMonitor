QT += testlib
CONFIG += c++17 console testcase
TARGET = OilWatchCoreTests

INCLUDEPATH += \
    ../src/domain \
    ../src/infrastructure/transport

SOURCES += \
    tst_core.cpp \
    ../src/infrastructure/transport/modbuscodec.cpp \
    ../src/domain/ruleengine.cpp

HEADERS += \
    ../src/domain/devicesample.h \
    ../src/domain/alert.h \
    ../src/domain/ruleengine.h \
    ../src/infrastructure/transport/modbuscodec.h
