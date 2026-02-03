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
#include "DeviceConfig.h" // Must include the struct definition

namespace VianaEdge::Domain {
    class IDeviceStore {
    public:
        virtual ~IDeviceStore() = default;

        // The "Law": You must implement these exactly as written here.
        // We use 'const DeviceConfig&' for efficiency (avoids copying).
        virtual void SaveConfig(const DeviceConfig& config) = 0;
        virtual DeviceConfig LoadConfig() = 0;
    };
}