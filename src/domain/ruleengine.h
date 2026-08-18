#ifndef RULEENGINE_H
#define RULEENGINE_H

#include "alert.h"
#include "devicesample.h"

#include <QHash>
#include <QList>

class RuleEngine
{
public:
    QList<Alert> evaluate(const DeviceSample &sample);
    void reset();

private:
    QHash<QString, DeviceSample> previousSamples;
};

#endif
