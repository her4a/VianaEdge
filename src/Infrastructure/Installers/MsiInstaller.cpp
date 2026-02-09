#include "MsiInstaller.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>
//i keep comments cuz imma b real i cant read dem codes yet
namespace VianaEdge::Infrastructure {

    bool MsiInstaller::PerformUpdate(const std::string& downloadUrl) {
        std::cout << "[OTA] Starting Robust Update Sequence..." << std::endl;

        std::string currentExe = "VianaAgent.exe"; 
        std::string tempExe = "VianaAgent_new.exe";
        std::string scriptName = "update.bat";

        // 1. Download using BITS (The Upgrade)
        std::cout << "[OTA] Requesting BITS Download from: " << downloadUrl << std::endl;
        if (!DownloadFile(downloadUrl, tempExe)) {
            std::cerr << "[OTA] FAIL: BITS Download failed or timed out." << std::endl;
            return false;
        }

        // 2. Create the Swap Script
        std::cout << "[OTA] Download Complete. Generating swap script..." << std::endl;
        if (!CreateSwapScript(scriptName, tempExe, currentExe)) {
            std::cerr << "[OTA] FAIL: Could not create script." << std::endl;
            return false;
        }

        // 3. Launch the Script
        std::cout << "[OTA] Launching script. GOODBYE!" << std::endl;
        
        // Execute the batch file hidden
        std::string command = "start /min " + scriptName;
        std::system(command.c_str());

        return true; 
    }

    bool MsiInstaller::DownloadFile(const std::string& url, const std::string& destPath) {
        // UPGRADE: Use Start-BitsTransfer instead of Invoke-WebRequest
        // -Source: Where to get it
        // -Destination: Where to put it
        // -RetryInterval 60: If internet dies, retry every 60 seconds
        // -RetryTimeout 3600: Keep trying for 1 hour before giving up
        // -Priority Foreground: We want it now (change to Background for silent updates)
        
        std::string cmd = "powershell -Command \"Start-BitsTransfer -Source '" + url + "' -Destination '" + destPath + "' -Priority Foreground -RetryInterval 60 -RetryTimeout 3600\"";
        
        // This will show a nice progress bar in the terminal automatically!
        int result = std::system(cmd.c_str());
        return (result == 0);
    }

    bool MsiInstaller::CreateSwapScript(const std::string& scriptPath, const std::string& newExePath, const std::string& currentExePath) {
        std::ofstream script(scriptPath);
        if (!script.is_open()) return false;

        script << "@echo off\n";
        script << "echo [UPDATER] Waiting for Agent to close...\n";
        script << ":WAIT_LOOP\n";
        script << "timeout /t 1 /nobreak > nul\n";
        
        script << "move /y \"" << currentExePath << "\" \"" << currentExePath << ".bak\" > nul 2>&1\n";

        script << "move /y \"" << newExePath << "\" \"" << currentExePath << "\" > nul 2>&1\n";
        
        script << "if %errorlevel% neq 0 goto WAIT_LOOP\n";

        script << "echo [UPDATER] Update Applied. Restarting...\n";
        script << "start \"\" \"" << currentExePath << "\"\n";
        
        // Clean up
        script << "(goto) 2>nul & del \"%~f0\"\n"; 

        script.close();
        return true;
    }
}