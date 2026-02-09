#include "Core/Logger/CloudLogger.h"
#include "Infrastructure/System/WmiHardwareId.h"
#include "AgentWorker.h"
#include "Core/Config/Config.h"
#include "Infrastructure/System/SystemMonitor/SystemMonitor.h"
#include "Core/Helpers/StringHelper.h" 
#include <iostream>
#include <thread>
#include <nlohmann/json.hpp>
 

using namespace VianaEdge::Infrastructure;
using json = nlohmann::json;

void AgentWorker::Initialize() {
    // 1. Init DB
    if (!db.Initialize()) {
        if (logger) logger->Log("FATAL", "DB Init Failed");
        else std::cerr << "DB Init Failed (Logger not ready)" << std::endl;
        exit(-1);
    }

    // 2. Get Real Hardware ID
    std::string hardwareSerial = WmiHardwareId::GetDeviceSerial();
    std::cout << "[HARDWARE] Detected Serial: " << hardwareSerial << std::endl;

    // 3. Check Database
    std::string storedId, storedPass;
    bool hasConfig = db.LoadConfig(storedId, storedPass);

    if (!hasConfig) {
        // CASE A: First Run (New Machine)
        std::cout << "[INIT] First run detected. Saving Hardware ID." << std::endl;
        deviceId = hardwareSerial;
        db.SaveConfig(deviceId, VianaEdge::Config::MQTT_PASSWORD);
    } 
    else if (storedId != hardwareSerial) {
        // CASE B: CLONE DETECTED! (The DB ID doesn't match the Motherboard)
        std::cout << "[ALERT] Identity Mismatch! I am a CLONE." << std::endl;
        std::cout << "[AUTO-HEAL] Overwriting Old ID (" << storedId << ") with New ID (" << hardwareSerial << ")" << std::endl;
        
        deviceId = hardwareSerial;
        db.SaveConfig(deviceId, VianaEdge::Config::MQTT_PASSWORD);
    } 
    else {
        // CASE C: Normal Start (Matches)
        deviceId = storedId;   
        std::cout << "[INIT] Identity Verified: " << deviceId << std::endl;
        
    }

    // 4. Init Logger
    logger = std::make_unique<CloudLogger>(mqtt, deviceId);
    logger->Log("INFO", "Agent Initialized with Hardware ID: " + deviceId);

    // 5. Init System Monitor (NEW)
    monitor = std::make_unique<SystemMonitor>();
}
    
void AgentWorker::FlushQueue() {
    // 1. Ask DB for stored messages
    auto messages = db.GetOfflineMessages();

    if (messages.empty()) return;

    std::cout << "[FLUSH] Found " << messages.size() << " offline messages. Sending..." << std::endl;

    for (const auto& msg : messages) {
        int id = msg.id;
        std::string topic = msg.topic;
        std::string payload = msg.payload;

        // 2. Try to send again
        if (mqtt.Publish(topic, payload)) {
            // 3. If success, delete from DB
            db.DeleteMessage(id);
            std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Don't flood
        } else {
            // If we fail again, stop trying
            break; 
        }
    }
}

void AgentWorker::Run() {
    // 3. Connect
    mqtt.SetPassword(VianaEdge::Config::MQTT_PASSWORD); 
if (mqtt.Connect()) {
        mqtt.SetMessageCallback([this](std::string topic, std::string payload) {
            std::cout << "[MQTT] Command Received: " << payload << std::endl;

            try {
                auto json = nlohmann::json::parse(payload);
                
                if (json.contains("command")) {
                    std::string cmd = json["command"];

                    // COMMAND 1: UPDATE
                    if (cmd == "UPDATE") {
                        if (json.contains("url")) {
                            std::string updateUrl = json["url"];
                            std::cout << "[OTA] Starting Remote Update..." << std::endl;
                            this->installer.PerformUpdate(updateUrl);
                        }
                    }
                    // COMMAND 2: RESTART SERVICE
                    else if (cmd == "RESTART") {
                        std::cout << "[CMD] Remote Service Restart requested." << std::endl;
                        if (logger) logger->Log("WARN", "Remote Restart Triggered. Exiting...");
                        exit(0); // Guard will restart us
                    }
                    // COMMAND 3: REBOOT SYSTEM
                    else if (cmd == "REBOOT") {
                        std::cout << "[CMD] Remote System Reboot requested!" << std::endl;
                        if (logger) logger->Log("WARN", "Remote Reboot Triggered. Rebooting system...");
                        system("shutdown /r /t 5 /c \"Viana Remote Reboot\"");
                    }
                }
            }
            catch (...) {
                std::cerr << "[MQTT] Failed to parse command JSON!" << std::endl;
            }    
        });
        
        mqtt.Subscribe("viana/commands/" + deviceId);
        
        while(true) {
            json j;
            j["status"] = "online";
            j["id"] = deviceId;
            j["timestamp"] = std::time(nullptr);

            
            if (monitor) {
                // This calls the code in SystemMonitor.cpp to do the math
                SystemMetrics m = monitor->GetMetrics();
                
                j["cpu_load"] = m.cpuLoad;    // e.g., 12.5
                j["ram_usage_mb"] = m.ramUsage; // e.g., 45.2
                j["disk_free_gb"] = m.diskFree; // e.g., 100.5
            }
            // -------------------------------

            std::string topic = "viana/heartbeat/" + deviceId;
            std::string payload = j.dump();

            if (mqtt.Publish(topic, payload)){
                FlushQueue();
            } else {
                std::cout << "[DISK] Network error. Buffering to disk..." << std::endl;
                db.SaveOfflineMessage(topic, payload);
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
}