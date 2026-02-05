#include <iostream>
#include <windows.h>
#include <tlhelp32.h>
#include <thread>
#include <chrono>
#include "RescueClient.h" // <--- NOW IT IS USED!

// --------------------------------------------------------
// HELPER: Check if a Process is Running
// --------------------------------------------------------
bool IsProcessRunning(const std::wstring& processName) {
    bool exists = false;
    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(PROCESSENTRY32W);

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (Process32FirstW(snapshot, &entry)) {
        while (Process32NextW(snapshot, &entry)) {
            if (processName == entry.szExeFile) {
                exists = true;
                break;
            }
        }
    }
    CloseHandle(snapshot);
    return exists;
}

// --------------------------------------------------------
// HELPER: Start the Agent
// --------------------------------------------------------
void StartAgent() {
    std::cout << "[GUARD] Starting VianaAgent.exe..." << std::endl;
    
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // Assumes VianaAgent is in the same folder as VianaGuard
    // We use a wide string (L"...") for Windows API
    if (CreateProcessW(L"VianaAgent.exe", NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        std::cout << "[GUARD] Agent started successfully." << std::endl;
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    } else {
        std::cerr << "[GUARD] Failed to start Agent! Error: " << GetLastError() << std::endl;
    }
}

// --------------------------------------------------------
// MAIN GUARD LOOP
// --------------------------------------------------------
int main() {
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "      VIANA GUARD WATCHDOG SERVICE      " << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // Use the RescueClient we built!
    RescueClient rescueClient; 
    std::string deviceId = "unknown_device"; // In a real app, read this from the shared DB

    while (true) {
        // 1. HEALTH CHECK: Is the Agent alive?
        if (!IsProcessRunning(L"VianaAgent.exe")) {
            std::cout << "[GUARD] ALERT! Agent is down. Restarting..." << std::endl;
            StartAgent();
        } else {
            // std::cout << "[GUARD] Agent is running normally." << std::endl;
        }

        // 2. RESCUE CHECK: Check HTTP for emergency commands (The "Backdoor")
        // This validates your screenshot - the file IS used here!
        rescueClient.CheckForRescueCommands(deviceId);

        // 3. Sleep for 10 seconds before checking again
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }

    return 0;
}