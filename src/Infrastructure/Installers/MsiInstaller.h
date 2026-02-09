#pragma once
#include <string>

namespace VianaEdge::Infrastructure {

    class MsiInstaller {
    public:
        // Main function to trigger the update process
        // Returns true if the update started successfully (Agent will then exit)
        static bool PerformUpdate(const std::string& downloadUrl);

    private:
        // Helper: Downloads the new .exe to a temp file
        static bool DownloadFile(const std::string& url, const std::string& destPath);

        // Helper: Creates the .bat script that performs the swap
        static bool CreateSwapScript(const std::string& scriptPath, const std::string& newExePath, const std::string& currentExePath);
    };

}