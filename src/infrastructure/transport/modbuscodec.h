#ifndef MODBUSCODEC_H
#define MODBUSCODEC_H

#include <QByteArray>
#include <QVector>

namespace ModbusCodec
{
QByteArray buildReadHoldingRegisters(quint16 transactionId, quint8 unitId,
                                     quint16 startAddress, quint16 quantity);
QByteArray buildReadResponse(quint16 transactionId, quint8 unitId,
                             const QVector<quint16> &registers);
bool parseReadHoldingRegisters(const QByteArray &frame, quint16 expectedTransaction,
                               QVector<quint16> *registers, QString *errorMessage);
}

#endif
