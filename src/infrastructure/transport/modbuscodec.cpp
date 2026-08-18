#include "modbuscodec.h"

#include <QtEndian>

namespace {
void appendU16(QByteArray *bytes, quint16 value)
{
    bytes->append(char((value >> 8) & 0xff));
    bytes->append(char(value & 0xff));
}

quint16 readU16(const QByteArray &bytes, int offset)
{
    return (quint16(quint8(bytes[offset])) << 8) | quint8(bytes[offset + 1]);
}
}

QByteArray ModbusCodec::buildReadHoldingRegisters(quint16 transactionId, quint8 unitId,
                                                   quint16 startAddress, quint16 quantity)
{
    QByteArray frame;
    appendU16(&frame, transactionId);
    appendU16(&frame, 0); // Modbus protocol identifier
    appendU16(&frame, 6); // unit + function + address + quantity
    frame.append(char(unitId));
    frame.append(char(3)); // Read Holding Registers
    appendU16(&frame, startAddress);
    appendU16(&frame, quantity);
    return frame;
}

QByteArray ModbusCodec::buildReadResponse(quint16 transactionId, quint8 unitId,
                                          const QVector<quint16> &registers)
{
    QByteArray frame;
    appendU16(&frame, transactionId);
    appendU16(&frame, 0);
    appendU16(&frame, quint16(3 + registers.size() * 2));
    frame.append(char(unitId));
    frame.append(char(3));
    frame.append(char(registers.size() * 2));
    for (quint16 value : registers)
        appendU16(&frame, value);
    return frame;
}

bool ModbusCodec::parseReadHoldingRegisters(const QByteArray &frame, quint16 expectedTransaction,
                                            QVector<quint16> *registers, QString *errorMessage)
{
    auto fail = [errorMessage](const QString &message) {
        if (errorMessage)
            *errorMessage = message;
        return false;
    };
    if (frame.size() < 9)
        return fail("Modbus TCP 帧长度不足");
    if (readU16(frame, 0) != expectedTransaction)
        return fail("Modbus TCP 事务标识不匹配");
    if (readU16(frame, 2) != 0)
        return fail("Modbus TCP 协议标识错误");
    const quint16 length = readU16(frame, 4);
    if (length + 6 != frame.size())
        return fail("Modbus TCP 长度字段错误");
    if (quint8(frame[7]) != 3)
        return fail("Modbus TCP 功能码不是 03");
    const int byteCount = quint8(frame[8]);
    if (byteCount % 2 != 0 || 9 + byteCount != frame.size())
        return fail("Modbus TCP 数据长度错误");
    if (registers)
        registers->clear();
    for (int offset = 0; offset < byteCount; offset += 2)
        registers->append(readU16(frame, 9 + offset));
    return true;
}
