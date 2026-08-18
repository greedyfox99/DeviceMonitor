#ifndef DEVICESAMPLE_H
#define DEVICESAMPLE_H

#include <QDateTime>
#include <QString>

struct DeviceSample
{
    QString deviceName;
    QString scene;
    double motorCurrent = 0.0;
    double lineVoltage = 0.0;
    double wellheadPressure = 0.0;
    double temperature = 0.0;
    int strokeCount = 0;
    double flowRate = 0.0;
    double liquidLevel = 0.0;
    QString status;
    QDateTime timestamp;
};

Q_DECLARE_METATYPE(DeviceSample)

#endif
