#ifndef SIMULATEDDRIVER_H
#define SIMULATEDDRIVER_H

#include "deviceapi.h"

#include <QObject>

class SimulatedOilDriver : public QObject, public IDeviceDriver
{
    Q_OBJECT

public:
    explicit SimulatedOilDriver(QObject *parent = nullptr);
    QString key() const override;
    QString displayName() const override;
    QList<DeviceSample> poll(int sequence) override;
};

#endif
