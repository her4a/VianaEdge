#include "../Infrastructure/System/WindowsService.h"
#include "../Application/Guard/RescueClient.h"
#include "../Infrastructure/IPC/SharedMemory.h"
#include "../Application/Lifecycle/StateManager.h"
#include <windows.h>
#include <tlhelp32.h>
#include <thread>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

void KillAgentProcess() {
    // Force kill the agent so we can restart a fresh one
    system("taskkill /F /IM VianaAgent.exe >nul 2>&1");
}

// --- HELPER: RUN MSI UPDATE (NEW) ---
void PerformUpdate(const std::string& msiPath) {
    std::cout << "[GUARD] Executing update: " << msiPath << std::endl;
    
    // Construct Command: msiexec /i "PATH" /quiet /norestart
    // /quiet = No UI
    // /norestart = Don't reboot Windows automatically (we might want to do it manually)
    std::string cmd = "msiexec.exe /i \"" + msiPath + "\" /quiet /norestart";
    
    // Execute
    int result = system(cmd.c_str());
    
    if (result == 0) {
        std::cout << "[GUARD] Update success." << std::endl;
    } else {
        std::cout << "[GUARD] Update failed. Error code: " << result << std::endl;
    }
}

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

    // 2. Setup Heartbeat Reader (We are NOT the creator = false)
    SharedMemory heartbeat("Local\\VianaHeartbeat", false);
    StateManager stateMgr;

    // 3. Run Service Loop
    service.RunServiceLoop("VianaGuard", [&]() {
        
        while (true) {  
            // --- A. UPDATE CHECK (The "Unbrickable" Logic) ---
            std::string updateFile;
            UpdateState currentState = stateMgr.LoadState(updateFile);

            if (currentState == UpdateState::STAGED) {
                std::cout << "[GUARD] Found STAGED update. Starting upgrade..." << std::endl;
                
                // 1. Mark as INSTALLING (Audit trail)
                stateMgr.SaveState(UpdateState::INSTALLING);
                
                // 2. Kill the Agent (Safety First - release file locks)
                KillAgentProcess();
                
                // 3. Run the MSI
                // Note: If the MSI updates the Guard too, the service might restart here.
                PerformUpdate(updateFile);
                
                // 4. Clear State (Reset to IDLE so we don't loop forever)
                stateMgr.ClearState();
                
                // 5. Restart Agent immediately after update
                StartAgent();
                
                // Skip the rest of the loop this time
                std::this_thread::sleep_for(std::chrono::seconds(5));
                continue; 
            }
            bool needsRestart = false;

            // --- CHECK A: IS IT MISSING? ---
            if (!IsAgentRunning(L"VianaAgent.exe")) {
                std::cout << "[GUARD] Agent process missing. Launching..." << std::endl;
                needsRestart = true;
            }
            // --- CHECK B: IS IT FROZEN? (The Zombie Check) ---
            // If process exists, but memory hasn't updated in 30 seconds -> Kill it.
            else if (heartbeat.IsValid() && heartbeat.IsStale(30000)) {
                std::cout << "[GUARD] Agent is frozen (Heartbeat Stale > 30s). Killing..." << std::endl;
                KillAgentProcess();
                needsRestart = true;
            }

            // --- ACTION: RESTART IF NEEDED ---
            if (needsRestart) {
                StartAgent();
            }

            // --- C. RESCUE LOGIC ---
            rescue.CheckForRescueCommands("device_123"); 

            // --- D. SLEEP ---
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    });

    return 0;
}