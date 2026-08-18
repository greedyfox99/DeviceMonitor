#ifndef PLUGINAPI_H
#define PLUGINAPI_H

#include <QByteArray>
#include <QString>
#include <QVector>
#include <QtPlugin>

class IProtocolPlugin
{
public:
    virtual ~IProtocolPlugin() = default;
    virtual QString key() const = 0;
    virtual QString displayName() const = 0;
    virtual QByteArray buildReadRequest(quint16 transactionId, quint8 unitId,
                                        quint16 address, quint16 quantity) const = 0;
    virtual bool decodeReadResponse(const QByteArray &frame, quint16 transactionId,
                                    QVector<quint16> *registers,
                                    QString *errorMessage) const = 0;
};

#define OILWATCH_PROTOCOL_PLUGIN_IID "com.oilwatch.protocol.IProtocolPlugin/1.0"
Q_DECLARE_INTERFACE(IProtocolPlugin, OILWATCH_PROTOCOL_PLUGIN_IID)

#endif
