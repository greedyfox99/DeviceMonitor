#ifndef MODBUSPLUGIN_H
#define MODBUSPLUGIN_H

#include "pluginapi.h"

#include <QObject>

class ModbusProtocolPlugin : public QObject, public IProtocolPlugin
{
    Q_OBJECT
    Q_INTERFACES(IProtocolPlugin)

public:
    explicit ModbusProtocolPlugin(QObject *parent = nullptr);
    QString key() const override;
    QString displayName() const override;
    QByteArray buildReadRequest(quint16 transactionId, quint8 unitId,
                                quint16 address, quint16 quantity) const override;
    bool decodeReadResponse(const QByteArray &frame, quint16 transactionId,
                            QVector<quint16> *registers,
                            QString *errorMessage) const override;
};

#endif
