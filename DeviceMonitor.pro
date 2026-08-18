QT += widgets network sql
CONFIG += c++17
TARGET = OilWatchMonitor

INCLUDEPATH += \
    src/app \
    src/ui \
    src/domain \
    src/application \
    src/infrastructure/logging \
    src/infrastructure/config \
    src/infrastructure/storage \
    src/infrastructure/transport \
    src/plugins/protocol \
    src/plugins/device \
    src/plugins/storage

SOURCES += \
    src/app/main.cpp \
    src/app/mainwindow.cpp \
    src/application/monitoringservice.cpp \
    src/application/diagnosticsserver.cpp \
    src/infrastructure/config/configmanager.cpp \
    src/domain/ruleengine.cpp \
    src/domain/devicestatemachine.cpp \
    src/infrastructure/logging/logger.cpp \
    src/infrastructure/storage/databasemanager.cpp \
    src/infrastructure/storage/storageworker.cpp \
    src/infrastructure/transport/deviceworker.cpp \
    src/infrastructure/transport/modbuscodec.cpp \
    src/plugins/protocol/modbusplugin.cpp \
    src/plugins/protocol/pluginmanager.cpp \
    src/plugins/device/simulateddriver.cpp \
    src/ui/trendchart.cpp

HEADERS += \
    src/app/mainwindow.h \
    src/application/monitoringservice.h \
    src/application/diagnosticsserver.h \
    src/domain/devicesample.h \
    src/domain/alert.h \
    src/domain/ruleengine.h \
    src/domain/devicestate.h \
    src/domain/devicestatemachine.h \
    src/infrastructure/config/appconfig.h \
    src/infrastructure/config/configmanager.h \
    src/infrastructure/logging/logger.h \
    src/infrastructure/storage/databasemanager.h \
    src/infrastructure/storage/storageworker.h \
    src/infrastructure/transport/deviceworker.h \
    src/infrastructure/transport/modbuscodec.h \
    src/plugins/protocol/modbusplugin.h \
    src/plugins/protocol/pluginapi.h \
    src/plugins/protocol/pluginmanager.h \
    src/plugins/device/deviceapi.h \
    src/plugins/device/simulateddriver.h \
    src/plugins/storage/storageapi.h \
    src/ui/trendchart.h
