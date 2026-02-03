#include <iostream>
#include <thread>
// #include "WmiHardwareId.h" // Commented out: Not your role yet
#include "../Infrastructure/LocalDatabase/SqliteStore.h" // Correct path
// #include "PahoMqttClient.h" // Commented out: Not your role yet

// Use your namespace so the compiler finds the class
using namespace VianaEdge::Infrastructure;
using namespace VianaEdge::Domain;

int main() {
    std::cout << "=========================================" << std::endl;
    std::cout << "   VIANA EDGE AGENT - ROLE 1 TEST       " << std::endl;
    std::cout << "=========================================" << std::endl;

    // 1. Fake the Hardware ID (Since WmiHardwareId isn't ready)
    std::string sn = "TEST-DEVICE-001";
    std::cout << "[ID] Using Fake Serial: " << sn << std::endl;

    // 2. Test YOUR Code (The Database)
    try {
        SqliteStore db("viana_edge.db");
        
        // Try to load
        DeviceConfig config = db.LoadConfig();

        if (config.deviceId == "UNKNOWN" || config.deviceId.empty()) {
            std::cout << "[DB] No config found. Registering new device..." << std::endl;
            
            // Create new config
            DeviceConfig newConfig;
            newConfig.deviceId = sn;
            newConfig.isRegistered = true;
            newConfig.version = "1.0.0";
            
            // Save it
            db.SaveConfig(newConfig);
            std::cout << "[DB] Saved successfully!" << std::endl;
        } else {
            std::cout << "[DB] WELCOME BACK!" << std::endl;
            std::cout << "[DB] I remember being: " << config.deviceId << std::endl;
        }

    } catch (const std::exception& e) {
        std::cerr << "[CRITICAL ERROR] " << e.what() << std::endl;
    }

    /* // KEEP THIS COMMENTED UNTIL ROLE 3 IS READY
    PahoMqttClient mqtt("tcp://broker.emqx.io:1883", sn);
    if (mqtt.Connect()) {
        std::cout << "[NET] Connected to Cloud." << std::endl;
        mqtt.SendMessage("viana/heartbeat/" + sn, "{\"status\":\"online\"}");
    }
    */

    return 0;
}