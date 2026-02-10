#pragma once
#include <string>

namespace VianaEdge::Infrastructure {
    class CurlClient {
    public:
        // Static helper to download a file synchronously
        static bool DownloadFile(const std::string& url, const std::string& destPath);
    };
}