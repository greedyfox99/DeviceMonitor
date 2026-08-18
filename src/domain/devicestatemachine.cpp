#include "devicestatemachine.h"

DeviceState DeviceStateMachine::state() const { return current; }
void DeviceStateMachine::start() { current = DeviceState::Starting; }
void DeviceStateMachine::connected() { current = DeviceState::Connected; }
void DeviceStateMachine::collecting() { current = DeviceState::Collecting; }
void DeviceStateMachine::fault() { current = DeviceState::Fault; }
void DeviceStateMachine::reconnecting() { current = DeviceState::Reconnecting; }
void DeviceStateMachine::stop() { current = DeviceState::Stopped; }
