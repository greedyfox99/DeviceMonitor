#include "modbusplugin.h"

#include "modbuscodec.h"

ModbusProtocolPlugin::ModbusProtocolPlugin(QObject *parent) : QObject(parent) {}

QString ModbusProtocolPlugin::key() const { return "modbus-tcp"; }
QString ModbusProtocolPlugin::displayName() const { return "Modbus TCP 协议插件"; }

QByteArray ModbusProtocolPlugin::buildReadRequest(quint16 transactionId, quint8 unitId,
                                                  quint16 address, quint16 quantity) const
{
    return ModbusCodec::buildReadHoldingRegisters(transactionId, unitId, address, quantity);
}

bool ModbusProtocolPlugin::decodeReadResponse(const QByteArray &frame, quint16 transactionId,
                                              QVector<quint16> *registers,
                                              QString *errorMessage) const
{
    return ModbusCodec::parseReadHoldingRegisters(frame, transactionId, registers, errorMessage);
}
