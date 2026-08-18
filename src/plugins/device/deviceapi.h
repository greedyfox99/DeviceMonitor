#ifndef DEVICEAPI_H
#define DEVICEAPI_H

#include "devicesample.h"

#include <QList>
#include <QString>

class IDeviceDriver
{
public:
    virtual ~IDeviceDriver() = default;
    virtual QString key() const = 0;
    virtual QString displayName() const = 0;
    virtual QList<DeviceSample> poll(int sequence) = 0;
};

#endif
