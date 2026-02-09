#pragma once
#include <string>
#include <iostream>
#include <nlohmann/json.hpp>
#include "../../Infrastructure/Network/PahoMqttClient.h"

namespace VianaEdge::Infrastructure {

    class CloudLogger {
    public:
        // Dependency Injection: We need MQTT to send logs
        CloudLogger(PahoMqttClient& mqttClient, const std::string& deviceId);

        // The Main Function
        void Log(const std::string& level, const std::string& message);

    private:
        PahoMqttClient& mqtt; // Reference to the connection
        std::string deviceId;
    };
}