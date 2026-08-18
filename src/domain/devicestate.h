#ifndef DEVICESTATE_H
#define DEVICESTATE_H

#include <QString>

enum class DeviceState { Stopped, Starting, Collecting, Connected, Fault, Reconnecting };

inline QString deviceStateName(DeviceState state)
{
    switch (state) {
    case DeviceState::Stopped: return "stopped";
    case DeviceState::Starting: return "starting";
    case DeviceState::Collecting: return "collecting";
    case DeviceState::Connected: return "connected";
    case DeviceState::Fault: return "fault";
    case DeviceState::Reconnecting: return "reconnecting";
    }
    return "unknown";
}

#endif
