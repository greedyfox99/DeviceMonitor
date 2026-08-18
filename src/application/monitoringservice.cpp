#include "monitoringservice.h"

#include "deviceworker.h"
#include "storageworker.h"
#include "configmanager.h"
#include "diagnosticsserver.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QFile>
#include <QThread>

MonitoringService::MonitoringService(QObject *parent) : QObject(parent)
{
    configManager = new ConfigManager(this);
    diagnosticsServer = new DiagnosticsServer(this);
    connect(diagnosticsServer, &DiagnosticsServer::serverError,
            this, &MonitoringService::fault);
    diagnosticsServer->listen(9090);
    const QString configPath = QCoreApplication::applicationDirPath() + "/config/oilwatch.json";
    if (QFile::exists(configPath))
        configManager->load(configPath);
    else
        configManager->save(configPath, AppConfig());
    connect(configManager, &ConfigManager::configError,
            this, &MonitoringService::fault);
    connect(configManager, &ConfigManager::configChanged, this,
            [this](const AppConfig &config) {
                emit healthChanged(QString("配置已加载：Modbus %1:%2，采样周期 %3 ms")
                                   .arg(config.modbusHost).arg(config.modbusPort)
                                   .arg(config.sampleIntervalMs));
            });

    deviceThread = new QThread(this);
    deviceWorker = new DeviceWorker;
    deviceWorker->moveToThread(deviceThread);
    connect(deviceWorker, &DeviceWorker::sampleReady,
            this, &MonitoringService::processSample, Qt::QueuedConnection);
    connect(deviceWorker, &DeviceWorker::connectionChanged,
            this, &MonitoringService::connectionChanged, Qt::QueuedConnection);
    connect(deviceWorker, &DeviceWorker::stateChanged,
            this, &MonitoringService::deviceStateChanged, Qt::QueuedConnection);
    connect(deviceWorker, &DeviceWorker::fault,
            this, &MonitoringService::fault, Qt::QueuedConnection);
    connect(deviceThread, &QThread::finished, deviceWorker, &QObject::deleteLater);
    deviceThread->start();

    storageThread = new QThread(this);
    storageWorker = new StorageWorker;
    storageWorker->moveToThread(storageThread);
    connect(storageThread, &QThread::finished, storageWorker, &QObject::deleteLater);
    connect(storageWorker, &StorageWorker::opened,
            this, &MonitoringService::storageOpened, Qt::QueuedConnection);
    connect(storageWorker, &StorageWorker::historyReady,
            this, &MonitoringService::historyReady, Qt::QueuedConnection);
    connect(storageWorker, &StorageWorker::storageFault,
            this, &MonitoringService::fault, Qt::QueuedConnection);
    storageThread->start();

    const QString databasePath = QCoreApplication::applicationDirPath() + "/device_monitor.db";
    QMetaObject::invokeMethod(storageWorker, "open", Qt::QueuedConnection,
                              Q_ARG(QString, databasePath));
}

void MonitoringService::startSimulation()
{
    QMetaObject::invokeMethod(deviceWorker, "startSimulation", Qt::QueuedConnection);
}

void MonitoringService::processSample(const DeviceSample &sample)
{
    ++sampleCount;
    diagnosticsServer->setLatestSample(sample);
    emit sampleReady(sample);
    const QList<Alert> alerts = ruleEngine.evaluate(sample);
    for (const Alert &alert : alerts) {
        ++alertCount;
        emit alertRaised(alert);
    }
    if (sampleCount % 10 == 0) {
        emit healthChanged(QString("采集样本：%1，报警数：%2，规则引擎：正常")
                           .arg(sampleCount).arg(alertCount));
        diagnosticsServer->setHealth("ok");
    }
}

void MonitoringService::stop()
{
    QMetaObject::invokeMethod(deviceWorker, "stop", Qt::QueuedConnection);
}

void MonitoringService::connectModbus(const QString &host, quint16 port)
{
    QMetaObject::invokeMethod(deviceWorker, "connectTcp", Qt::QueuedConnection,
                              Q_ARG(QString, host), Q_ARG(quint16, port));
}

void MonitoringService::saveSample(const DeviceSample &sample)
{
    QMetaObject::invokeMethod(storageWorker, "save", Qt::QueuedConnection,
                              Q_ARG(DeviceSample, sample));
}

void MonitoringService::loadHistory(int limit)
{
    QMetaObject::invokeMethod(storageWorker, "loadRecent", Qt::QueuedConnection,
                              Q_ARG(int, limit));
}

void MonitoringService::shutdown()
{
    if (deviceWorker)
        QMetaObject::invokeMethod(deviceWorker, "stop", Qt::BlockingQueuedConnection);
    if (storageWorker)
        QMetaObject::invokeMethod(storageWorker, "flush", Qt::BlockingQueuedConnection);
    if (deviceThread) {
        deviceThread->quit();
        deviceThread->wait();
    }
    if (storageThread) {
        storageThread->quit();
        storageThread->wait();
    }
}
