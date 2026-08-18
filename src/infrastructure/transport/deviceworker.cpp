#include "deviceworker.h"

#include "logger.h"
#include "modbuscodec.h"
#include "modbusplugin.h"
#include "pluginmanager.h"
#include "simulateddriver.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QTcpSocket>
#include <QTimer>
#include <QtMath>

DeviceWorker::DeviceWorker(QObject *parent) : QObject(parent)
{
    pluginManager = new PluginManager(this);
    pluginManager->registerProtocol(new ModbusProtocolPlugin(pluginManager));
    pluginManager->loadExternalPlugins(QCoreApplication::applicationDirPath() + "/plugins");
    deviceDriver = new SimulatedOilDriver(this);
}

void DeviceWorker::startSimulation()
{
    stateMachine.start();
    emit stateChanged(deviceStateName(stateMachine.state()));
    if (!timer) {
        timer = new QTimer(this);
        timer->setInterval(1000);
        connect(timer, &QTimer::timeout, this, &DeviceWorker::produceSimulationSample);
    }
    tick = 0;
    manualStop = false;
    timer->start();
    stateMachine.collecting();
    emit stateChanged(deviceStateName(stateMachine.state()));
    emit connectionChanged(true);
    APP_LOG_INFO("模拟设备采集线程已启动");
    produceSimulationSample();
}

void DeviceWorker::stop()
{
    stateMachine.stop();
    manualStop = true;
    if (timer)
        timer->stop();
    if (reconnectTimer)
        reconnectTimer->stop();
    if (socket) {
        socket->disconnectFromHost();
        socket->deleteLater();
        socket = nullptr;
    }
    emit connectionChanged(false);
    emit stateChanged(deviceStateName(stateMachine.state()));
    APP_LOG_INFO("设备采集线程已停止");
}

void DeviceWorker::connectTcp(const QString &host, quint16 port)
{
    tcpHost = host;
    tcpPort = port;
    manualStop = false;
    if (!socket)
        socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead, this, &DeviceWorker::onReadyRead, Qt::UniqueConnection);
    connect(socket, &QTcpSocket::connected, this, [this] {
        if (reconnectTimer)
            reconnectTimer->stop();
        emit connectionChanged(true);
        stateMachine.connected();
        emit stateChanged(deviceStateName(stateMachine.state()));
        APP_LOG_INFO(QString("Modbus TCP 已连接：%1:%2").arg(tcpHost).arg(tcpPort));
        ++modbusTransaction;
        if (auto *modbus = pluginManager->protocol("modbus-tcp"))
            socket->write(modbus->buildReadRequest(modbusTransaction, 1, 100, 8));
        socket->flush();
    }, Qt::UniqueConnection);
    connect(socket, &QTcpSocket::disconnected, this, &DeviceWorker::onSocketDisconnected, Qt::UniqueConnection);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(socket, &QTcpSocket::errorOccurred,
            this, &DeviceWorker::onSocketError, Qt::UniqueConnection);
#else
    connect(socket,
            static_cast<void (QTcpSocket::*)(QAbstractSocket::SocketError)>(
                &QTcpSocket::error),
            this, &DeviceWorker::onSocketError, Qt::UniqueConnection);
#endif
    socket->connectToHost(host, port);
    stateMachine.start();
    emit stateChanged(deviceStateName(stateMachine.state()));
}

void DeviceWorker::retryTcpConnection()
{
    if (!manualStop && socket && !tcpHost.isEmpty()) {
        APP_LOG_INFO(QString("尝试重连 Modbus TCP：%1:%2").arg(tcpHost).arg(tcpPort));
        socket->connectToHost(tcpHost, tcpPort);
    }
}

void DeviceWorker::produceSimulationSample()
{
    ++tick;
    if (deviceDriver) {
        for (const DeviceSample &sample : deviceDriver->poll(tick)) {
            emit sampleReady(sample);
            if (sample.status == "异常")
                emit fault(sample.deviceName + " 设备状态异常");
            if (sample.status == "泄漏预警")
                emit fault(sample.deviceName + " 压力下降，疑似泄漏，请检查沿线阀门");
        }
        // The simulator still validates the pipeline values through the same
        // Modbus plugin used by a real TCP response.
        auto *modbus = pluginManager->protocol("modbus-tcp");
        if (!modbus) {
            emit fault("未找到 Modbus TCP 协议插件");
            return;
        }
        const QByteArray request = modbus->buildReadRequest(quint16(tick), 1, 100, 2);
        Q_UNUSED(request);
        const QByteArray response = ModbusCodec::buildReadResponse(
            quint16(tick), 1, {155, 860});
        QVector<quint16> registers;
        QString error;
        if (!modbus->decodeReadResponse(response, quint16(tick), &registers, &error))
            emit fault("Modbus TCP 模拟响应解析失败：" + error);
        return;
    }
    for (int index = 0; index < 3; ++index) {
        DeviceSample sample;
        sample.deviceName = QString("抽油机-%1").arg(index + 1, 2, 10, QChar('0'));
        sample.scene = "油井远程监控";
        sample.motorCurrent = 38.0 + index * 2.3 + qSin(tick / 4.0 + index) * 3.0;
        sample.lineVoltage = 380.0 + qSin(tick / 8.0) * 1.5;
        sample.wellheadPressure = 2.4 + index * 0.18 + qSin(tick / 5.0 + index) * 0.12;
        sample.temperature = 48.0 + index * 2.0 + qSin(tick / 6.0) * 1.5;
        sample.strokeCount = 6 + index;
        sample.flowRate = 12.0 + index * 1.6 + qSin(tick / 5.0) * 0.8;
        sample.liquidLevel = 72.0 + index * 3.0 + qSin(tick / 7.0) * 2.0;
        sample.status = (tick % 30 == 0 && index == 1) ? "异常" : "正常";
        sample.timestamp = QDateTime::currentDateTime();
        emit sampleReady(sample);
        if (sample.status == "异常")
            emit fault(sample.deviceName + " 温度采集异常");
    }

    DeviceSample pipeline;
    pipeline.deviceName = "管线-01";
    pipeline.scene = "输油管道监测";
    const double simulatedPressure = 1.55 + qSin(tick / 6.0) * 0.08;
    const double simulatedFlow = 86.0 + qSin(tick / 5.0) * 4.0;
    const quint16 transactionId = quint16(tick);
    auto *modbus = pluginManager->protocol("modbus-tcp");
    if (!modbus) {
        emit fault("未找到 Modbus TCP 协议插件");
        return;
    }
    const QByteArray request = modbus->buildReadRequest(transactionId, 1, 100, 2);
    Q_UNUSED(request);
    const QByteArray response = ModbusCodec::buildReadResponse(
        transactionId, 1, {quint16(simulatedPressure * 100), quint16(simulatedFlow * 10)});
    QVector<quint16> registers;
    QString protocolError;
    if (!modbus->decodeReadResponse(response, transactionId, &registers, &protocolError)) {
        emit fault("Modbus TCP 模拟响应解析失败：" + protocolError);
        return;
    }
    pipeline.wellheadPressure = registers[0] / 100.0;
    pipeline.flowRate = registers[1] / 10.0;
    pipeline.temperature = 36.0 + qSin(tick / 9.0);
    pipeline.status = "正常";
    if (tick % 25 >= 20) {
        pipeline.wellheadPressure -= (tick % 25 - 19) * 0.18;
        pipeline.flowRate -= (tick % 25 - 19) * 8.0;
        pipeline.status = "泄漏预警";
    }
    pipeline.timestamp = QDateTime::currentDateTime();
    emit sampleReady(pipeline);
    if (pipeline.status != "正常")
        emit fault("管线-01 压力下降，疑似泄漏，请检查沿线阀门");

    DeviceSample dcs;
    dcs.deviceName = "反应釜-A";
    dcs.scene = "炼油厂 DCS";
    dcs.temperature = 286.0 + qSin(tick / 8.0) * 3.0;
    dcs.liquidLevel = 61.0 + qSin(tick / 10.0) * 4.0;
    dcs.flowRate = 42.0 + qSin(tick / 7.0) * 2.0;
    dcs.status = "自动运行";
    dcs.timestamp = QDateTime::currentDateTime();
    emit sampleReady(dcs);
}

void DeviceWorker::onReadyRead()
{
    receiveBuffer += socket->readAll();
    // Modbus TCP uses a 7-byte MBAP header; the length field tells us where
    // the binary frame ends, so it is safe to handle partial TCP reads.
    while (receiveBuffer.size() >= 6 && receiveBuffer.at(0) != '{') {
        const int frameSize = 6 + ((quint8(receiveBuffer.at(4)) << 8)
                                  | quint8(receiveBuffer.at(5)));
        if (receiveBuffer.size() < frameSize)
            return;
        const QByteArray frame = receiveBuffer.left(frameSize);
        receiveBuffer.remove(0, frameSize);
        QVector<quint16> registers;
        QString protocolError;
        auto *modbus = pluginManager->protocol("modbus-tcp");
        if (!modbus || !modbus->decodeReadResponse(frame, modbusTransaction,
                                                   &registers, &protocolError)) {
            emit fault("Modbus TCP 响应解析失败：" + protocolError);
        } else {
            APP_LOG_INFO(QString("Modbus TCP 收到 %1 个保持寄存器").arg(registers.size()));
        }
    }
    int newline = -1;
    while ((newline = receiveBuffer.indexOf('\n')) >= 0) {
        const QByteArray line = receiveBuffer.left(newline).trimmed();
        receiveBuffer.remove(0, newline + 1);
        if (!line.isEmpty())
            parseLine(line);
    }
}

void DeviceWorker::parseLine(const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        emit fault("TCP 数据帧不是有效 JSON，已丢弃");
        return;
    }
    const QJsonObject object = document.object();
    DeviceSample sample;
    sample.deviceName = object.value("device").toString();
    sample.scene = object.value("scene").toString("油井远程监控");
    sample.motorCurrent = object.value("motorCurrent").toDouble();
    sample.lineVoltage = object.value("lineVoltage").toDouble();
    sample.wellheadPressure = object.value("wellheadPressure").toDouble();
    sample.temperature = object.value("temperature").toDouble();
    sample.strokeCount = object.value("strokeCount").toInt();
    sample.flowRate = object.value("flowRate").toDouble();
    sample.liquidLevel = object.value("liquidLevel").toDouble();
    sample.status = object.value("status").toString("正常");
    sample.timestamp = QDateTime::currentDateTime();
    if (sample.deviceName.isEmpty()) {
        emit fault("TCP 数据帧缺少 device 字段");
        return;
    }
    emit sampleReady(sample);
}

void DeviceWorker::onSocketError()
{
    stateMachine.fault();
    emit stateChanged(deviceStateName(stateMachine.state()));
    emit connectionChanged(false);
    emit fault("TCP 通信异常：" + socket->errorString());
    if (!reconnectTimer) {
        reconnectTimer = new QTimer(this);
        reconnectTimer->setInterval(3000);
        connect(reconnectTimer, &QTimer::timeout, this, &DeviceWorker::retryTcpConnection);
    }
    if (!manualStop) {
        stateMachine.reconnecting();
        emit stateChanged(deviceStateName(stateMachine.state()));
        reconnectTimer->start();
    }
}

void DeviceWorker::onSocketDisconnected()
{
    stateMachine.reconnecting();
    emit stateChanged(deviceStateName(stateMachine.state()));
    emit connectionChanged(false);
    if (!manualStop) {
        emit fault("TCP 连接断开，3 秒后自动重连");
        if (!reconnectTimer) {
            reconnectTimer = new QTimer(this);
            reconnectTimer->setInterval(3000);
            connect(reconnectTimer, &QTimer::timeout, this, &DeviceWorker::retryTcpConnection);
        }
        reconnectTimer->start();
    }
}
