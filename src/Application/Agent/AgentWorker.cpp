#include "Core/Logger/CloudLogger.h"
#include "Infrastructure/System/WmiHardwareId.h"
#include "AgentWorker.h"
#include "Core/Config/Config.h"
#include "Infrastructure/System/SystemMonitor/SystemMonitor.h"
#include "Infrastructure/IPC/SharedMemory.h"
#include "Application/Lifecycle/StateManager.h"
#include "Infrastructure/Network/CurlClient.h"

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
        std::cout << "[INIT] First run detected. Saving Hardware ID." << std::endl;
        deviceId = hardwareSerial;
        db.SaveConfig(deviceId, VianaEdge::Config::MQTT_PASSWORD);
    } 
    else if (storedId != hardwareSerial) {
        std::cout << "[ALERT] Identity Mismatch! I am a CLONE." << std::endl;
        std::cout << "[AUTO-HEAL] Overwriting Old ID (" << storedId << ") with New ID (" << hardwareSerial << ")" << std::endl;
        
        deviceId = hardwareSerial;
        db.SaveConfig(deviceId, VianaEdge::Config::MQTT_PASSWORD);
    } 
    else {
        deviceId = storedId;   
        std::cout << "[INIT] Identity Verified: " << deviceId << std::endl;
    }

    // 4. Init Logger
    logger = std::make_unique<CloudLogger>(mqtt, deviceId);
    logger->Log("INFO", "Agent Initialized with Hardware ID: " + deviceId);

    // 5. Init System Monitor
    monitor = std::make_unique<SystemMonitor>();

    // 6. Init Shared Memory Heartbeat
    heartbeat = std::make_unique<SharedMemory>("Local\\VianaHeartbeat", true);
    std::cout << "[INIT] Shared Memory Heartbeat started." << std::endl;
}
    
void AgentWorker::FlushQueue() {
    auto messages = db.GetOfflineMessages();

    if (messages.empty()) return;

    std::cout << "[FLUSH] Found " << messages.size() << " offline messages. Sending..." << std::endl;

    for (const auto& msg : messages) {
        if (mqtt.Publish(msg.topic, msg.payload)) {
            db.DeleteMessage(msg.id);
            std::this_thread::sleep_for(std::chrono::milliseconds(100)); 
        } else {
            break; 
        }
    }
}

void AgentWorker::Run() {
    mqtt.SetPassword(VianaEdge::Config::MQTT_PASSWORD); 
    
    if (mqtt.Connect()) {
        // --- START LAMBDA ---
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
                            std::string version = json.value("version", "1.0.x");

                            std::cout << "[OTA] Downloading Update: " << version << std::endl;

                            // 1. SET STATE: DOWNLOADING
                            StateManager stateMgr;
                            stateMgr.SaveState(UpdateState::DOWNLOADING, version);
                            
                            // 2. DOWNLOAD (Using Clean Infrastructure Client)
                            // Ideally, ensure this directory exists first
                            std::string targetPath = "C:\\ProgramData\\VianaEdge\\Updates\\pending.msi";
                            std::cout << "[OTA] Fetching from: " << updateUrl << std::endl;
                            
                            // CALL STATIC HELPER FROM INFRASTRUCTURE
                            bool downloadSuccess = CurlClient::DownloadFile(updateUrl, targetPath); 

                            if (downloadSuccess) {
                                std::cout << "[OTA] Download Complete. Verifying..." << std::endl;
                                
                                // (Optional: Add SHA256 Hash Verification Here)

                                // 3. SET STATE: STAGED
                                std::cout << "[OTA] Staging for Install. Guard will take over." << std::endl;
                                stateMgr.SaveState(UpdateState::STAGED, version, targetPath);
                            } else {
                                std::cerr << "[OTA] Download FAILED." << std::endl;
                                stateMgr.SaveState(UpdateState::FAILED);
                            }
                        }
                    }
                    // COMMAND 2: RESTART
                    else if (cmd == "RESTART") {
                        std::cout << "[CMD] Remote Service Restart requested." << std::endl;
                        if (logger) logger->Log("WARN", "Remote Restart Triggered. Exiting...");
                        exit(0);
                    }
                    // COMMAND 3: REBOOT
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
        // --- END LAMBDA ---

        mqtt.Subscribe("viana/commands/" + deviceId);
        
        while(true) {
            if (heartbeat) {
                heartbeat->WriteHeartbeat();
            }

            json j;
            j["status"] = "online";
            j["id"] = deviceId;
            j["timestamp"] = std::time(nullptr);
            
            if (monitor) {
                SystemMetrics m = monitor->GetMetrics();
                j["cpu_load"] = m.cpuLoad;
                j["ram_usage_mb"] = m.ramUsage;
                j["disk_free_gb"] = m.diskFree;
            }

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