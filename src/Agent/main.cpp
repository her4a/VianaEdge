#include <nlohmann/json.hpp> // <--- NEW INCLUDE
using json = nlohmann::json;   // <--- Shortcut
#include <iostream>
#include <thread>
// #include "WmiHardwareId.h" 
#include "../Infrastructure/LocalDatabase/SqliteStore.h"
#include "../Infrastructure/Network/PahoMqttClient.h"

using namespace VianaEdge::Infrastructure;
using namespace VianaEdge::Domain;

int main() {
    std::cout << "=========================================" << std::endl;
    std::cout << "   VIANA EDGE AGENT - ROLE 2 READY       " << std::endl;
    std::cout << "=========================================" << std::endl;

    // --------------------------------------------------------
    // 1. HARDCODED CREDENTIALS (Arvin's Keys)
    // --------------------------------------------------------
    // In the future, we might load these from a file, but for now, 
    // we hardcode them to pass the connection test.
    std::string realDeviceId = "meld84df8c06fe81";
    std::string realBroker = "tcp://broker.emqx.io";
    std::string realPassword = "Skunkw0rks";
    int realPort             = 1883;

    std::cout << "[INIT] Identity Target: " << realDeviceId << std::endl;

    // 2. Database Check
    try {
        SqliteStore db("viana_edge.db");
        DeviceConfig config = db.LoadConfig();

        // If the DB is empty (or has the wrong ID from previous tests), we force an update
        if (config.deviceId != realDeviceId) {
            std::cout << "[DB] Config mismatch (or new). Registering real identity..." << std::endl;
            
            DeviceConfig newConfig;
            newConfig.deviceId = realDeviceId;
            newConfig.mqttBrokerUrl = realBroker;
            newConfig.mqttPassword = realPassword;
            newConfig.mqttPort = realPort;
            newConfig.isRegistered = true;
            newConfig.version = "1.0.0";
            
            db.SaveConfig(newConfig);
            config = newConfig; // Update local variable
            std::cout << "[DB] Real Identity Saved!" << std::endl;
        } else {
            std::cout << "[DB] WELCOME BACK, " << config.deviceId << "!" << std::endl;
        }

        // 3. (UPCOMING) Connect to Cloud
        // We will uncomment this in the next step!
        
        // 3. Connect to Cloud
        std::cout << "[NET] Initializing Network..." << std::endl;

        // Construct full URL (e.g., tcp://rd.viana.ai:1883)
        std::string fullUrl = config.mqttBrokerUrl + ":" + std::to_string(config.mqttPort);
        
        // Create the client
        PahoMqttClient mqtt(fullUrl, config.deviceId);
        
        // Attempt connection
        // ... inside main(), inside if(mqtt.Connect) ...

        if (mqtt.Connect(config.mqttPassword)) {
            std::cout << "[NET] SYSTEM ONLINE. Starting Heartbeat..." << std::endl;
            mqtt.Subscribe("viana/commands/" + config.deviceId);
            // Define the Topic: viana/heartbeat/{DEVICE_ID}
            std::string topic = "viana/heartbeat/" + config.deviceId;

            while(true) {
                // 1. Create the JSON Payload
                json j;
                j["status"] = "online";
                j["device_id"] = config.deviceId;
                j["timestamp"] = std::time(nullptr); // Current time

                std::string payload = j.dump(); // Convert to string

                // 2. Send it
                mqtt.Publish(topic, payload);

                // 3. Sleep for 10 seconds (for testing)
                // (In production this would be 30s or 60s)
                std::cout << "[SYSTEM] Sleeping for 10s..." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(10));
            }
        }
        

    } catch (const std::exception& e) {
        std::cerr << "[CRITICAL ERROR] " << e.what() << std::endl;
    }

    return 0;
}