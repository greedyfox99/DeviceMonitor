#ifndef MONITORINGSERVICE_H
#define MONITORINGSERVICE_H

#include "devicesample.h"
#include "ruleengine.h"

#include <QObject>

class QThread;
class DeviceWorker;
class StorageWorker;
class ConfigManager;
class DiagnosticsServer;

class MonitoringService : public QObject
{
    Q_OBJECT

public:
    explicit MonitoringService(QObject *parent = nullptr);

public slots:
    void startSimulation();
    void stop();
    void connectModbus(const QString &host, quint16 port);
    void saveSample(const DeviceSample &sample);
    void loadHistory(int limit);
    void shutdown();

private slots:
    void processSample(const DeviceSample &sample);

signals:
    void sampleReady(const DeviceSample &sample);
    void connectionChanged(bool connected);
    void fault(const QString &message);
    void storageOpened(bool success, const QString &message);
    void historyReady(const QList<QStringList> &rows);
    void alertRaised(const Alert &alert);
    void healthChanged(const QString &health);
    void deviceStateChanged(const QString &state);

private:
    QThread *deviceThread = nullptr;
    QThread *storageThread = nullptr;
    DeviceWorker *deviceWorker = nullptr;
    StorageWorker *storageWorker = nullptr;
    ConfigManager *configManager = nullptr;
    DiagnosticsServer *diagnosticsServer = nullptr;
    RuleEngine ruleEngine;
    quint64 sampleCount = 0;
    quint64 alertCount = 0;
};

#endif
