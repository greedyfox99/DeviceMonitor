#ifndef STORAGEAPI_H
#define STORAGEAPI_H

#include "devicesample.h"

#include <QList>
#include <QString>

class IStorageBackend
{
public:
    virtual ~IStorageBackend() = default;
    virtual bool open(const QString &filePath) = 0;
    virtual bool save(const DeviceSample &sample) = 0;
    virtual QList<QStringList> recent(int limit) = 0;
    virtual QString lastError() const = 0;
};

#endif
