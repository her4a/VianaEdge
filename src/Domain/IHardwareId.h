#pragma once
#include "DeviceConfig.h"

class IDeviceStore {
public:
    virtual ~IDeviceStore() = default;
    virtual void SaveConfig(const DeviceConfig& config) = 0;
    virtual DeviceConfig LoadConfig() = 0;
};