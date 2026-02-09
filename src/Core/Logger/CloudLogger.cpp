#include "CloudLogger.h"
#include <chrono>

namespace VianaEdge::Infrastructure {

    CloudLogger::CloudLogger(PahoMqttClient& mqttClient, const std::string& id) 
        : mqtt(mqttClient), deviceId(id) {}

    void CloudLogger::Log(const std::string& level, const std::string& message) {
        // 1. Always print to local console (for you)
        std::cout << "[" << level << "] " << message << std::endl;

        // 2. PRIORITY FILTER:
        // Only send vital logs to cloud to save bandwidth
        // "ERROR" and "WARN" are Priority. "DEBUG" stays local.
        if (level == "DEBUG") return; 

        if (deviceId.empty()) return;

        // 3. Construct JSON
        nlohmann::json j;
        j["level"] = level;
        j["msg"] = message;
        j["ts"] = std::time(nullptr);

        // 4. Send to Dedicated Topic
        // Using a separate topic "viana/logs/..." ensures these don't get mixed with Heartbeats
        std::string topic = "viana/logs/" + deviceId;
        
        // QoS 0 is fine for logs (fire and forget), unless it's CRITICAL
        mqtt.Publish(topic, j.dump());
    }
}