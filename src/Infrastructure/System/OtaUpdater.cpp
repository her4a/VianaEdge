    #include "OtaUpdater.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>

namespace VianaEdge::Infrastructure {

    bool OtaUpdater::PerformUpdate(const std::string& downloadUrl) {
        std::cout << "[OTA] Starting Update Sequence..." << std::endl;

        // 1. Define Paths
        // We assume the current running file is "VianaAgent.exe"
        std::string currentExe = "VianaAgent.exe"; 
        std::string tempExe = "VianaAgent_new.exe";
        std::string scriptName = "update.bat";

        // 2. Download the new version
        std::cout << "[OTA] Downloading from: " << downloadUrl << std::endl;
        if (!DownloadFile(downloadUrl, tempExe)) {
            std::cerr << "[OTA] FAIL: Download failed." << std::endl;
            return false;
        }

        // 3. Create the Swap Script
        std::cout << "[OTA] Generating swap script..." << std::endl;
        if (!CreateSwapScript(scriptName, tempExe, currentExe)) {
            std::cerr << "[OTA] FAIL: Could not create script." << std::endl;
            return false;
        }

        // 4. Launch the Script
        std::cout << "[OTA] Launching script. GOODBYE!" << std::endl;
        
        // Execute the batch file in a hidden window or background
        std::string command = "start /min " + scriptName;
        std::system(command.c_str());

        return true; // Return true so Main() knows to exit immediately
    }

    bool OtaUpdater::DownloadFile(const std::string& url, const std::string& destPath) {
        // We use PowerShell's Invoke-WebRequest for simplicity
        std::string cmd = "powershell -Command \"Invoke-WebRequest -Uri '" + url + "' -OutFile '" + destPath + "'\"";
        
        int result = std::system(cmd.c_str());
        return (result == 0);
    }

    bool OtaUpdater::CreateSwapScript(const std::string& scriptPath, const std::string& newExePath, const std::string& currentExePath) {
        std::ofstream script(scriptPath);
        if (!script.is_open()) return false;

        script << "@echo off\n";
        script << "echo [UPDATER] Waiting for Agent to close...\n";
        script << ":WAIT_LOOP\n";
        script << "timeout /t 1 /nobreak > nul\n";
        
        // Try to overwrite the old file with the new one
        // If the Agent is still running, this will fail (which is what we want to check)
        script << "move /y \"" << newExePath << "\" \"" << currentExePath << "\" > nul 2>&1\n";
        
        // Check if the move worked
        script << "if %errorlevel% neq 0 goto WAIT_LOOP\n";

        script << "echo [UPDATER] Update Applied. Restarting...\n";
        script << "start \"\" \"" << currentExePath << "\"\n";
        
        // Self-delete the script
        script << "(goto) 2>nul & del \"%~f0\"\n"; 

        script.close();
        return true;
    }
}