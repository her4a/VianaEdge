#include "Application/Agent/AgentWorker.h"
#include <iostream>
#include <windows.h> // for CreateMutex

int main() {
    // 1. SINGLE INSTANCE CHECK (The Zombie Fix) 
    // We try to create a unique "flag" in the Windows kernel.
    // "Global\" ensures it works even across different users (SYSTEM vs You).
    HANDLE hMutex = CreateMutexA(NULL, TRUE, "Global\\VianaAgentSingleInstanceMutex");

    // If Windows says "Hey, this flag already exists", it means another Agent is running!
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        std::cerr << "[AGENT] FATAL: Another instance of VianaAgent is already running." << std::endl;
        std::cerr << "[AGENT] Exiting immediately to prevent MQTT conflicts." << std::endl;
        return 1; // Kill this duplicate process
    }

    // 2. Normal Startup 
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "            VIANA EDGE AGENT            " << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 3. Create the worker
    AgentWorker agent;

    // 4. Setup (Load DB, Config, Identity)
    agent.Initialize();

    // 5. Run (Start the loop)
    agent.Run();

    // 6. Cleanup (Optional, though OS handles this on exit)
    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return 0;
}