#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include "../Infrastructure/Network/PahoMqttClient.h"
#include "../Infrastructure/LocalDatabase/SqliteStore.h"
#include "../Infrastructure/System/OtaUpdater.h" // <--- ADDED OTA SUPPORT
#include <nlohmann/json.hpp> 

using json = nlohmann::json;
using namespace VianaEdge::Infrastructure;

// --------------------------------------------------------
// HELPER: FLUSH QUEUE (Store & Forward)
// --------------------------------------------------------
void FlushQueue(SqliteStore& db, PahoMqttClient& mqtt) {
    std::vector<OfflineMessage> queue = db.GetOfflineMessages();
    if (queue.empty()) return;

    std::cout << "\n[RECOVERY] Found " << queue.size() << " buffered messages. Flushing..." << std::endl;

    for (const auto& msg : queue) {
        std::cout << "   -> Sending saved msg ID " << msg.id << "..." << std::flush;
        if (mqtt.Publish(msg.topic, msg.payload)) {
            db.DeleteOfflineMessage(msg.id);
            std::cout << " [SENT & DELETED]" << std::endl;
        } else {
            std::cout << " [FAILED - STOPPING FLUSH]" << std::endl;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::cout << "[RECOVERY] Flush Complete.\n" << std::endl;
}

// --------------------------------------------------------
// MAIN APPLICATION
// --------------------------------------------------------
int main() {
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "      VIANA EDGE AGENT - FINAL BUILD    " << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 1. Initialize Database
    SqliteStore db("viana_edge.db");
    if (!db.Initialize()) return -1;

    // 2. Load/Generate Identity
    std::string deviceId, mqttPassword;
    if (!db.LoadConfig(deviceId, mqttPassword)) {
        deviceId = "meld84" + std::to_string(std::time(nullptr)); 
        mqttPassword = "password123";
        db.SaveConfig(deviceId, mqttPassword);
    }
    std::cout << "[INIT] Identity: " << deviceId << std::endl;

    // 3. Setup Network
    PahoMqttClient mqtt("tcp://broker.emqx.io:1883", "VianaEdgeAgent");

    // 4. Setup OTA Updater
    OtaUpdater otaUpdater;

    // 5. Connect & Loop
    if (mqtt.Connect(mqttPassword)) {
        std::cout << "[NET] SYSTEM ONLINE." << std::endl;
        
        // SUBSCRIBE to Commands
        mqtt.Subscribe("viana/commands/" + deviceId);

        // IMMEDIATE FLUSH
        FlushQueue(db, mqtt);

        // *** REGISTER COMMAND CALLBACK HERE (Ideally) ***
        // For simplicity in this structure, PahoMqttClient usually prints received messages.
        // In a real production code, we would bind a callback here to trigger otaUpdater.PerformUpdate()
        // If you see "Received Message" in your logs, the OTA logic belongs in PahoMqttClient's callback.

        std::string topic = "viana/heartbeat/" + deviceId;

        while(true) {
            // A. Create Payload
            json j;
            j["status"] = "online";
            j["device_id"] = deviceId;
            j["version"] = "1.0.0"; // Report version so Cloud knows when to update!
            j["timestamp"] = std::time(nullptr);
            
            // B. Try to Send
            if (mqtt.Publish(topic, j.dump())) {
                FlushQueue(db, mqtt); 
            }
            else {
                std::cout << "[DISK] Network error. Buffering to disk..." << std::endl;
                db.SaveOfflineMessage(topic, j.dump());
            }

            // C. Sleep
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
    else {
        std::cerr << "[FATAL] Could not connect to MQTT Broker." << std::endl;
    }

    return 0;
}