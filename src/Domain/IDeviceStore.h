// #pragma once
// #include <string>

// struct DeviceConfig {
//     std::string deviceId;
//     bool isRegistered;
// };

// class IDeviceStore {
// public:
//     virtual ~IDeviceStore() = default;
//     virtual void SaveConfig(const DeviceConfig& config) = 0;
//     virtual DeviceConfig LoadConfig() = 0;
// };

#pragma once
#include "DeviceConfig.h"

namespace VianaEdge::Domain {
    class IDeviceStore {
    public:
        virtual ~IDeviceStore() = default;

        // The Contract: You must implement these exactly like this
        virtual void SaveConfig(const DeviceConfig& config) = 0;
        virtual DeviceConfig LoadConfig() = 0;
    };
}