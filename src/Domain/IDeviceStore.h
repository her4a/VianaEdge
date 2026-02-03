#pragma once
#include <string>

struct DeviceConfig {
    std::string deviceId;
    bool isRegistered;
};

class IDeviceStore {
public:
    virtual ~IDeviceStore() = default;
    virtual void SaveConfig(const DeviceConfig& config) = 0;
    virtual DeviceConfig LoadConfig() = 0;
};