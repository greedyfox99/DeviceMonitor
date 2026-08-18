#ifndef DEVICEWORKER_H
#define DEVICEWORKER_H

#include "devicesample.h"
#include "devicestatemachine.h"

#include <QObject>

class QTcpSocket;
class QTimer;
class PluginManager;
class IDeviceDriver;

class DeviceWorker : public QObject
{
    Q_OBJECT

public:
    explicit DeviceWorker(QObject *parent = nullptr);

public slots:
    void startSimulation();
    void stop();
    void connectTcp(const QString &host, quint16 port);

signals:
    void sampleReady(const DeviceSample &sample);
    void connectionChanged(bool connected);
    void fault(const QString &message);
    void stateChanged(const QString &state);

private slots:
    void produceSimulationSample();
    void onReadyRead();
    void onSocketError();
    void onSocketDisconnected();
    void retryTcpConnection();

private:
    void parseLine(const QByteArray &line);

    QTimer *timer = nullptr;
    QTcpSocket *socket = nullptr;
    QByteArray receiveBuffer;
    QTimer *reconnectTimer = nullptr;
    QString tcpHost;
    quint16 tcpPort = 0;
    bool manualStop = false;
    quint16 modbusTransaction = 0;
    PluginManager *pluginManager = nullptr;
    IDeviceDriver *deviceDriver = nullptr;
    int tick = 0;
    DeviceStateMachine stateMachine;
};

#endif
