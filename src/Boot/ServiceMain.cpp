#include "../Infrastructure/System/WindowsService.h"
#include "../Application/Guard/RescueClient.h"
#include <windows.h>
#include <tlhelp32.h>
#include <thread>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

// --- HELPER: CHECK IF AGENT IS RUNNING ---
bool IsAgentRunning(const std::wstring& processName) {
    bool exists = false;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (hSnapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(PROCESSENTRY32W);

        if (Process32FirstW(hSnapshot, &pe)) {
            do {
                if (processName == pe.szExeFile) {
                    exists = true;
                    break;
                }
            } while (Process32NextW(hSnapshot, &pe));
        }
        CloseHandle(hSnapshot);
    }
    return exists;
}

// --- HELPER: LAUNCH THE AGENT ---
void StartAgent() {
    // 1. Get the path to the current executable (VianaGuard.exe)
    wchar_t selfPath[MAX_PATH];
    GetModuleFileNameW(NULL, selfPath, MAX_PATH);

    // 2. Resolve the directory
    fs::path guardPath(selfPath);
    fs::path agentPath = guardPath.parent_path() / "VianaAgent.exe";

    // 3. Configure Startup Info
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // 4. Launch the process
    // We use CreateProcessW to handle Unicode paths correctly
    // CREATE_NO_WINDOW: Keep it headless (background)
    if (CreateProcessW(
            agentPath.c_str(), 
            NULL, NULL, NULL, FALSE, 
            CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP,
            NULL, 
            guardPath.parent_path().c_str(), 
            &si, &pi)
    ) {
        // Success! Close handles so we don't leak memory
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

int main() {
    // 1. Setup
    WindowsService service;
    RescueClient rescue; 

    // 2. Run Service Loop
    service.RunServiceLoop("VianaGuard", [&]() {
        
        while (true) {
            // --- A. WATCHDOG LOGIC ---
            if (!IsAgentRunning(L"VianaAgent.exe")) {
                StartAgent();
            }

            // --- B. RESCUE LOGIC ---
            rescue.CheckForRescueCommands("device_123"); 

            // --- C. SLEEP ---
            // Check every 5 seconds (Fast enough to recover, slow enough to save CPU)
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    });

    return 0;
}