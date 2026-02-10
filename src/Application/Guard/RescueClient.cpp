#include "RescueClient.h"
#include "../../Infrastructure/Network/WinInetClient.h" // <--- NEW: Use the abstraction
#include <iostream>
#include <filesystem>
#include <nlohmann/json.hpp>



using json = nlohmann::json;
using namespace VianaEdge::Infrastructure;
namespace fs = std::filesystem;

void RescueClient::CheckForRescueCommands(const std::string& deviceId) {
    // 1. Construct URL
    std::string url = "http://viana-cloud-mock.com/api/rescue/" + deviceId;

    // 2. Poll the Cloud (Using the new Clean Client)
    std::string response = WinInetClient::Get(url);

    if (response.empty()) return; // No internet or no command

    try {
        auto j = json::parse(response);
        
        // 3. Check for specific rescue command
        if (j.contains("command")) {
            std::string cmd = j["command"];
            std::string param = j.value("url", ""); 

            std::cout << "[RESCUE] HTTP Command received: " << cmd << std::endl;
            ExecuteCommand(cmd, param);
        }
    }
    catch (...) {
        // Silent fail on invalid JSON - Guard should be robust
    }
}

void RescueClient::ExecuteCommand(const std::string& cmd, const std::string& param) {
    if (cmd == "REBOOT") {
        std::cout << "[GUARD] Executing Emergency Reboot..." << std::endl;
        system("shutdown /r /t 5 /c \"Viana Rescue Reboot\"");
    }
    else if (cmd == "RESTART_AGENT") {
        ForceRestartAgent();
    }
    else if (cmd == "ROLLBACK") {
        PerformRollback();
    }
    else if (cmd == "UPDATE" && !param.empty()) {
        std::cout << "[GUARD] Emergency OTA Update Triggered: " << param << std::endl;
        // In a real scenario, the Guard might download a "rescue MSI" here 
        // using WinInetClient if the Agent is completely broken.
    }
}

void RescueClient::ForceRestartAgent() {
    std::cout << "[GUARD] Killing Agent process..." << std::endl;
    // Force kill. The Guard's main loop in ServiceMain.cpp will automatically restart it.
    system("taskkill /F /IM VianaAgent.exe");
}

void RescueClient::PerformRollback() {
    std::cout << "[GUARD] Rolling back binary..." << std::endl;
    try {
        fs::path backupPath = "VianaAgent.exe.bak"; 
        fs::path currentPath = "VianaAgent.exe";

        if (fs::exists(backupPath)) {
            // Overwrite current exe with backup
            fs::copy_file(backupPath, currentPath, fs::copy_options::overwrite_existing);
            std::cout << "[GUARD] Rollback successful." << std::endl;
            ForceRestartAgent(); 
        } else {
            std::cerr << "[GUARD] Error: Backup file (.bak) not found!" << std::endl;
        }
    }
    catch (const fs::filesystem_error& e) {
        std::cerr << "[GUARD] Rollback failed: " << e.what() << std::endl;
    }
}

