#include "WindowsService.h"
#include <windows.h>
#include <vector>
#include <iostream>

// --- GLOBAL VARIABLES ---
// These are necessary because Windows callbacks are static C-functions
static SERVICE_STATUS_HANDLE g_StatusHandle = NULL;
static std::function<void()> g_OnStart;

// --- FORWARD DECLARATIONS ---
// We define these at the bottom, but the compiler needs to know they exist
void WINAPI ServiceMain(DWORD argc, LPTSTR *argv);
void WINAPI ServiceCtrlHandler(DWORD CtrlCode);

// --- CLASS IMPLEMENTATION ---

void WindowsService::RunServiceLoop(const std::string& name, std::function<void()> onStart) {
    g_OnStart = onStart; // Save the callback logic
    
    // 1. ANSI STRING HANDLING
    // Windows API requires a non-const char* (LPSTR), so we copy std::string to a mutable vector
    std::vector<char> serviceName(name.begin(), name.end());
    serviceName.push_back('\0'); // Null terminate

    // 2. CREATE SERVICE TABLE
    // We use (LPSTR) because your project is in ANSI mode
    SERVICE_TABLE_ENTRY ServiceTable[] = {
        { (LPSTR)serviceName.data(), (LPSERVICE_MAIN_FUNCTION) ServiceMain },
        { NULL, NULL }
    };

    // 3. START DISPATCHER
    // This function blocks the thread until the service stops
    if (!StartServiceCtrlDispatcher(ServiceTable)) {
        // If this fails, it usually means you are running the .exe directly from console
        // instead of via the Service Control Manager.
        std::cerr << "[SERVICE] StartServiceCtrlDispatcher failed (Error " << GetLastError() << ")" << std::endl;
    }
}

void WindowsService::SetStatus(bool isRunning) {
    if (!g_StatusHandle) return;

    SERVICE_STATUS status = {0};
    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    status.dwCurrentState = isRunning ? SERVICE_RUNNING : SERVICE_STOPPED;
    status.dwControlsAccepted = SERVICE_ACCEPT_STOP;
    SetServiceStatus(g_StatusHandle, &status);
}

// --- STATIC CALLBACKS (REQUIRED BY WINDOWS) ---

void WINAPI ServiceMain(DWORD argc, LPTSTR *argv) {
    // 4. REGISTER HANDLER
    // Use standard "VianaGuard" (no 'L') because we are in ANSI mode
    g_StatusHandle = RegisterServiceCtrlHandler("VianaGuard", ServiceCtrlHandler);
    
    if (!g_StatusHandle) {
        return; 
    }

    // Report Initial Status: RUNNING
    SERVICE_STATUS status = {0};
    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    status.dwCurrentState = SERVICE_RUNNING;
    status.dwControlsAccepted = SERVICE_ACCEPT_STOP;
    SetServiceStatus(g_StatusHandle, &status);

    // 5. RUN THE ACTUAL APP LOGIC
    if (g_OnStart) {
        g_OnStart();
    }
}

void WINAPI ServiceCtrlHandler(DWORD CtrlCode) {
    if (CtrlCode == SERVICE_CONTROL_STOP) {
        // Report Status: STOPPED
        SERVICE_STATUS status = {0};
        status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
        status.dwCurrentState = SERVICE_STOPPED;
        status.dwControlsAccepted = SERVICE_ACCEPT_STOP;
        SetServiceStatus(g_StatusHandle, &status);
    }
}