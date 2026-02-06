#include <filesystem>
#include "RescueClient.h"
#include "../Infrastructure/Config.h" 
#include <iostream>
#include <curl/curl.h>
#include <thread>

// Helper to write curl response to string
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

void RescueClient::CheckForRescueCommands(const std::string& deviceId) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if (curl) {
        
        std::string url = VianaEdge::Config::RESCUE_API_URL + deviceId;

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        // Perform the Request
        res = curl_easy_perform(curl);

        // Check Response
        if (res == CURLE_OK) {
            if (readBuffer == "COMMAND_ROLLBACK") {
                std::cout << "[GUARD] Emergency Rollback Command Received!" << std::endl;
                PerformRollback();
            }
            else if (readBuffer == "COMMAND_RESTART") {
                std::cout << "[GUARD] Emergency Restart Command Received!" << std::endl;
                ForceRestartAgent();
            }
        }
        curl_easy_cleanup(curl);
    }
}

namespace fs = std::filesystem;

void RescueClient::PerformRollback() {
    std::cout << "[GUARD] Rolling back binary..." << std::endl;

   
    try {
        
        fs::path backupPath = "VianaAgent.old";
        fs::path currentPath = "VianaAgent.exe";

        if (fs::exists(backupPath)) {
            // Overwrite current exe with backup
            fs::copy_file(backupPath, currentPath, fs::copy_options::overwrite_existing);
            std::cout << "[GUARD] Rollback successful." << std::endl;
        } else {
            std::cerr << "[GUARD] Error: Backup file not found!" << std::endl;
        }
    }
    catch (fs::filesystem_error& e) {
        std::cerr << "[GUARD] Rollback failed: " << e.what() << std::endl;
    }
} 

void RescueClient::ForceRestartAgent() {
    std::cout << "[GUARD] Restarting Agent Service..." << std::endl;
    
    // 3. SENIOR DEVELOPER NOTE:
    // "system()" is used here for the demo simplicity. 
    // TODO: In Production, replace with Windows Service API (ControlService) to avoid security risks.
    system("sc stop VianaAgent && sc start VianaAgent");
}