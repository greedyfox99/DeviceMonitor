#ifndef ALERT_H
#define ALERT_H

#include <QDateTime>
#include <QString>

struct Alert
{
    QString deviceName;
    QString ruleKey;
    QString severity;
    QString message;
    QDateTime timestamp;
};

Q_DECLARE_METATYPE(Alert)

#endif
