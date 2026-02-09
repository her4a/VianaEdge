#include "RescueClient.h"
#include <iostream>
#include <windows.h>
#include <wininet.h>
#include <filesystem>
#include <nlohmann/json.hpp>

// Link the Windows Internet library automatically
#pragma comment(lib, "wininet.lib")

using json = nlohmann::json;
namespace fs = std::filesystem;

void RescueClient::CheckForRescueCommands(const std::string& deviceId) {
    // 1. Construct URL
    // In a real app, this comes from Config.h, e.g., "https://api.viana.com/rescue/"
    std::string url = "http://viana-cloud-mock.com/api/rescue/" + deviceId;

    // 2. Poll the Cloud (Using Native Windows API)
    std::string response = HttpGet(url);

    if (response.empty()) return; // No internet or no command

    try {
        auto j = json::parse(response);
        
        // 3. Check for specific rescue command
        if (j.contains("command")) {
            std::string cmd = j["command"];
            std::string param = j.value("url", ""); // specific for UPDATE or other params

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
        // Logic to trigger OtaUpdater would go here if you moved OtaUpdater to Infrastructure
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
        fs::path backupPath = "VianaAgent.exe.bak"; // Matches OtaUpdater logic
        fs::path currentPath = "VianaAgent.exe";

        if (fs::exists(backupPath)) {
            // Overwrite current exe with backup
            fs::copy_file(backupPath, currentPath, fs::copy_options::overwrite_existing);
            std::cout << "[GUARD] Rollback successful." << std::endl;
            ForceRestartAgent(); // Restart the restored version
        } else {
            std::cerr << "[GUARD] Error: Backup file (.bak) not found!" << std::endl;
        }
    }
    catch (const fs::filesystem_error& e) {
        std::cerr << "[GUARD] Rollback failed: " << e.what() << std::endl;
    }
}

std::string RescueClient::HttpGet(const std::string& url) {
    // 1. Initialize WinInet
    HINTERNET hInt = InternetOpenA("VianaGuard", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInt) return "";

    // 2. Open URL
    HINTERNET hFile = InternetOpenUrlA(hInt, url.c_str(), NULL, 0, INTERNET_FLAG_RELOAD, 0);
    if (!hFile) {
        InternetCloseHandle(hInt);
        return "";
    }

    // 3. Read Response
    std::string response;
    char buffer[1024];
    DWORD bytesRead;

    while (InternetReadFile(hFile, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        response.append(buffer, bytesRead);
    }

    // 4. Clean Up
    InternetCloseHandle(hFile);
    InternetCloseHandle(hInt);
    return response;
}