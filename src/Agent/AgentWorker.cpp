#include "AgentWorker.h"
#include "../Infrastructure/Config.h" 
#include <iostream>
#include <thread>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

void AgentWorker::Initialize() {
    // 1. Init DB
    if (!db.Initialize()) {
        std::cerr << "[FATAL] DB Init failed" << std::endl;
        exit(-1);
    }
    
    // 2. Load Config
    std::string password;
    if (!db.LoadConfig(deviceId, password)) {
        deviceId = "meld" + std::to_string(std::time(nullptr));
        db.SaveConfig(deviceId, "password123");
    }
}

void AgentWorker::Run() {
    // 3. Connect
    if (mqtt.Connect("password123")) {
        mqtt.Subscribe("viana/commands/" + deviceId);
        
        while(true) {
            json j;
            j["status"] = "online";
            j["id"] = deviceId;
            
            if (mqtt.Publish("viana/heartbeat/" + deviceId, j.dump())) {
                // FlushQueue(); // (Add your flush logic here)
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
}