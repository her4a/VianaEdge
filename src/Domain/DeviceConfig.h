// #pragma once
// #include <string>

// struct DeviceConfig {
//     std::string deviceId;       // The NUC Serial Number
//     std::string mqttBrokerUrl;  // e.g. "tcp://broker.emqx.io:1883"
//     std::string topicRoot;      // e.g. "viana/edge/NUC-123"
//     bool isRegistered;
// };

#pragma once
#include <string>

namespace VianaEdge::Domain {
    struct DeviceConfig {
        std::string deviceId;
        bool isRegistered = false;
        std::string version;
        // Add other fields here as needed
    };
}