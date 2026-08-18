#ifndef DIAGNOSTICSSERVER_H
#define DIAGNOSTICSSERVER_H

#include "devicesample.h"

#include <QObject>

class QTcpServer;
class QTcpSocket;

class DiagnosticsServer : public QObject
{
    Q_OBJECT

public:
    explicit DiagnosticsServer(QObject *parent = nullptr);
    bool listen(quint16 port);
    void setLatestSample(const DeviceSample &sample);
    void setHealth(const QString &health);

signals:
    void serverError(const QString &message);

private slots:
    void acceptConnection();
    void readRequest();

private:
    QByteArray responseFor(const QByteArray &request) const;
    QTcpServer *server = nullptr;
    DeviceSample latestSample;
    QString health = "starting";
};

#endif
