#include "simulateddriver.h"

#include <QDateTime>
#include <QtMath>

SimulatedOilDriver::SimulatedOilDriver(QObject *parent) : QObject(parent) {}

QString SimulatedOilDriver::key() const { return "oilfield-simulator"; }
QString SimulatedOilDriver::displayName() const { return "油田三场景模拟设备驱动"; }

QList<DeviceSample> SimulatedOilDriver::poll(int tick)
{
    QList<DeviceSample> samples;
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
        samples.append(sample);
    }

    DeviceSample pipeline;
    pipeline.deviceName = "管线-01";
    pipeline.scene = "输油管道监测";
    pipeline.wellheadPressure = 1.55 + qSin(tick / 6.0) * 0.08;
    pipeline.flowRate = 86.0 + qSin(tick / 5.0) * 4.0;
    pipeline.temperature = 36.0 + qSin(tick / 9.0);
    pipeline.status = "正常";
    if (tick % 25 >= 20) {
        pipeline.wellheadPressure -= (tick % 25 - 19) * 0.18;
        pipeline.flowRate -= (tick % 25 - 19) * 8.0;
        pipeline.status = "泄漏预警";
    }
    pipeline.timestamp = QDateTime::currentDateTime();
    samples.append(pipeline);

    DeviceSample dcs;
    dcs.deviceName = "反应釜-A";
    dcs.scene = "炼油厂 DCS";
    dcs.temperature = 286.0 + qSin(tick / 8.0) * 3.0;
    dcs.liquidLevel = 61.0 + qSin(tick / 10.0) * 4.0;
    dcs.flowRate = 42.0 + qSin(tick / 7.0) * 2.0;
    dcs.status = "自动运行";
    dcs.timestamp = QDateTime::currentDateTime();
    samples.append(dcs);
    return samples;
}
