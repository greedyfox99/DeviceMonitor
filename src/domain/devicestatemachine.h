#ifndef DEVICESTATEMACHINE_H
#define DEVICESTATEMACHINE_H

#include "devicestate.h"

class DeviceStateMachine
{
public:
    DeviceState state() const;
    void start();
    void connected();
    void collecting();
    void fault();
    void reconnecting();
    void stop();

private:
    DeviceState current = DeviceState::Stopped;
};

#endif
