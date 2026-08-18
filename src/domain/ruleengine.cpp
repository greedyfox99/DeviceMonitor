#include "ruleengine.h"

#include <QtMath>

QList<Alert> RuleEngine::evaluate(const DeviceSample &sample)
{
    QList<Alert> alerts;
    auto add = [&alerts, &sample](const QString &key, const QString &severity,
                                  const QString &message) {
        alerts.append({sample.deviceName, key, severity, message,
                       sample.timestamp.isValid() ? sample.timestamp : QDateTime::currentDateTime()});
    };

    if (sample.scene == "输油管道监测" && sample.status == "泄漏预警")
        add("pipeline-leak", "critical", sample.deviceName + " 压力下降，疑似泄漏");
    if (sample.scene == "油井远程监控" && sample.wellheadPressure > 3.2)
        add("wellhead-overpressure", "warning", sample.deviceName + " 井口压力超过 3.2 MPa");
    if (sample.scene == "炼油厂 DCS" && sample.temperature > 320.0)
        add("reactor-overtemperature", "critical", sample.deviceName + " 反应温度超过安全阈值");

    const auto previous = previousSamples.constFind(sample.deviceName);
    if (previous != previousSamples.cend() && previous->flowRate > 1.0
        && sample.flowRate < previous->flowRate * 0.7) {
        add("flow-change-rate", "warning", sample.deviceName + " 流量较上次下降超过 30%");
    }
    previousSamples.insert(sample.deviceName, sample);
    return alerts;
}

void RuleEngine::reset()
{
    previousSamples.clear();
}
