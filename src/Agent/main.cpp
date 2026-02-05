#include <iostream>
#include <thread>
#include <chrono>
#include <vector> // <--- Added for vector
#include "../Infrastructure/Network/PahoMqttClient.h"
#include "../Infrastructure/LocalDatabase/SqliteStore.h"
#include <nlohmann/json.hpp> 

using json = nlohmann::json;
using namespace VianaEdge::Infrastructure;

// --------------------------------------------------------
// HELPER: FLUSH QUEUE (The Recovery Mechanism)
// --------------------------------------------------------
void FlushQueue(SqliteStore& db, PahoMqttClient& mqtt) {
    // 1. Check if we have saved messages
    std::vector<OfflineMessage> queue = db.GetOfflineMessages();

    if (queue.empty()) return; // Nothing to do

    std::cout << "\n[RECOVERY] Found " << queue.size() << " buffered messages. Flushing..." << std::endl;

    for (const auto& msg : queue) {
        std::cout << "   -> Sending saved msg ID " << msg.id << "..." << std::flush;
        
        // 2. Try to send it
        if (mqtt.Publish(msg.topic, msg.payload)) {
            // 3. If success, DELETE it from disk (Don't send twice!)
            db.DeleteOfflineMessage(msg.id);
            std::cout << " [SENT & DELETED]" << std::endl;
        } else {
            std::cout << " [FAILED - STOPPING FLUSH]" << std::endl;
            break; // Stop trying if connection drops again
        }
        
        // Small delay to be nice to the network
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::cout << "[RECOVERY] Flush Complete.\n" << std::endl;
}

// --------------------------------------------------------
// MAIN APPLICATION
// --------------------------------------------------------
int main() {
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "     VIANA EDGE AGENT - ROLE 6 FINAL    " << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 1. Initialize Database
    SqliteStore db("viana_edge.db");
    if (!db.Initialize()) {
        std::cerr << "[FATAL] Could not init database!" << std::endl;
        return -1;
    }

    // 2. Load Configuration
    std::string deviceId;
    std::string mqttPassword;
    
    if (!db.LoadConfig(deviceId, mqttPassword)) {
        deviceId = "meld84" + std::to_string(std::time(nullptr)); 
        mqttPassword = "password123";
        db.SaveConfig(deviceId, mqttPassword);
    }
    std::cout << "[INIT] Identity: " << deviceId << std::endl;

    // 3. Setup Network
    PahoMqttClient mqtt("tcp://broker.emqx.io:1883", "VianaEdgeAgent");

    // 4. Connect & Loop
    if (mqtt.Connect(mqttPassword)) {
        std::cout << "[NET] SYSTEM ONLINE." << std::endl;
        mqtt.Subscribe("viana/commands/" + deviceId);

        // IMMEDIATE FLUSH: Check for old data right after connecting
        FlushQueue(db, mqtt);

        std::string topic = "viana/heartbeat/" + deviceId;

        while(true) {
            // A. Create Payload
            json j;
            j["status"] = "online";
            j["device_id"] = deviceId;
            j["timestamp"] = std::time(nullptr);
            std::string payload = j.dump();

            // B. Try to Send
            if (mqtt.Publish(topic, payload)) {
                // HAPPY PATH: Connection is good!
                // Since we are online, let's check if we have any backlog to clear.
                FlushQueue(db, mqtt); 
            }
            else {
                // SAD PATH: Connection is dead.
                std::cout << "[DISK] Network error. Buffering to disk..." << std::endl;
                db.SaveOfflineMessage(topic, payload);
            }

            // D. Sleep
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
    else {
        std::cerr << "[FATAL] Could not connect to MQTT Broker." << std::endl;
    }

    return 0;
}