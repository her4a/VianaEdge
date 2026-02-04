// #pragma once
// #include <string>

// struct DeviceConfig {
//     std::string deviceId;       // The NUC Serial Number
//     std::string mqttBrokerUrl;  // e.g. "tcp://broker.emqx.io:1883"
//     std::string topicRoot;      // e.g. "viana/edge/NUC-123"
//     bool isRegistered;
// };

// #pragma once
// #include <string>

// struct DeviceConfig {
//     std::string deviceId;
//     std::string mqttBrokerUrl;  // NEW: "rd.viana.ai"
//     std::string mqttPassword;   // NEW: "Skunkw0rks"
//     int mqttPort;               // NEW: 1883
// };

// namespace VianaEdge::Domain {
//     struct DeviceConfig {
//         std::string deviceId;
//         bool isRegistered = false;
//         std::string version;
//         // Add other fields here as needed
//     };
// }

#pragma once
#include <string>

// WRAP IT IN THE NAMESPACE
namespace VianaEdge::Domain {

    struct DeviceConfig {
        std::string deviceId;
        bool isRegistered = false;
        std::string version;
        
        // Cloud Credentials
        std::string mqttBrokerUrl;
        std::string mqttPassword;
        int mqttPort = 1883;
    };

} // End Namespace