#include "diagnosticsserver.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>

DiagnosticsServer::DiagnosticsServer(QObject *parent) : QObject(parent)
{
    server = new QTcpServer(this);
    connect(server, &QTcpServer::newConnection,
            this, &DiagnosticsServer::acceptConnection);
}

bool DiagnosticsServer::listen(quint16 port)
{
    if (!server->listen(QHostAddress::LocalHost, port)) {
        emit serverError("诊断服务启动失败：" + server->errorString());
        return false;
    }
    return true;
}

void DiagnosticsServer::setLatestSample(const DeviceSample &sample)
{
    latestSample = sample;
}

void DiagnosticsServer::setHealth(const QString &value)
{
    health = value;
}

void DiagnosticsServer::acceptConnection()
{
    while (server->hasPendingConnections()) {
        QTcpSocket *socket = server->nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, this, &DiagnosticsServer::readRequest);
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void DiagnosticsServer::readRequest()
{
    auto *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;
    const QByteArray request = socket->readAll();
    const QByteArray payload = responseFor(request);
    const QByteArray response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "
        + QByteArray::number(payload.size()) + "\r\nConnection: close\r\n\r\n" + payload;
    socket->write(response);
    socket->disconnectFromHost();
}

QByteArray DiagnosticsServer::responseFor(const QByteArray &request) const
{
    QJsonObject object;
    if (request.startsWith("GET /health")) {
        object["service"] = "OilWatch";
        object["health"] = health;
        object["listening"] = true;
    } else {
        object["device"] = latestSample.deviceName;
        object["scene"] = latestSample.scene;
        object["pressure"] = latestSample.wellheadPressure;
        object["flowRate"] = latestSample.flowRate;
        object["temperature"] = latestSample.temperature;
        object["status"] = latestSample.status;
        object["timestamp"] = latestSample.timestamp.toString(Qt::ISODateWithMs);
    }
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
