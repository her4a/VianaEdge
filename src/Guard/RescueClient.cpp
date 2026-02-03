#include "RescueClient.h"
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
        // 1. Build the URL (e.g., https://api.viana.com/rescue/NUC-123)
        std::string url = "http://mock-cloud-api.com/rescue/" + deviceId;

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        // 2. Perform the Request
        res = curl_easy_perform(curl);

        // 3. Check Response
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

void RescueClient::PerformRollback() {
    // In a real app, this would swap "VianaAgent.exe" with "VianaAgent.old"
    std::cout << "[GUARD] Rolling back binary..." << std::endl;
    // system("copy VianaAgent.old VianaAgent.exe /Y"); 
}

void RescueClient::ForceRestartAgent() {
    std::cout << "[GUARD] Restarting Agent Service..." << std::endl;
    system("sc stop VianaAgent && sc start VianaAgent");
}