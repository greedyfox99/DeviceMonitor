#include <QtTest>

#include "devicesample.h"
#include "modbuscodec.h"
#include "ruleengine.h"

class CoreTests : public QObject
{
    Q_OBJECT

private slots:
    void modbusRoundTrip();
    void modbusRejectsTransactionMismatch();
    void ruleEngineDetectsPipelineLeak();
};

void CoreTests::modbusRoundTrip()
{
    const QVector<quint16> expected = {155, 860};
    const QByteArray response = ModbusCodec::buildReadResponse(7, 1, expected);
    QVector<quint16> actual;
    QString error;
    QVERIFY(ModbusCodec::parseReadHoldingRegisters(response, 7, &actual, &error));
    QCOMPARE(actual, expected);
}

void CoreTests::modbusRejectsTransactionMismatch()
{
    const QByteArray response = ModbusCodec::buildReadResponse(7, 1, {1});
    QString error;
    QVERIFY(!ModbusCodec::parseReadHoldingRegisters(response, 8, nullptr, &error));
    QVERIFY(error.contains("事务标识"));
}

void CoreTests::ruleEngineDetectsPipelineLeak()
{
    RuleEngine engine;
    DeviceSample sample;
    sample.deviceName = "管线-01";
    sample.scene = "输油管道监测";
    sample.status = "泄漏预警";
    sample.timestamp = QDateTime::currentDateTime();
    const QList<Alert> alerts = engine.evaluate(sample);
    QCOMPARE(alerts.size(), 1);
    QCOMPARE(alerts.first().ruleKey, QString("pipeline-leak"));
}

QTEST_MAIN(CoreTests)
#include "tst_core.moc"
