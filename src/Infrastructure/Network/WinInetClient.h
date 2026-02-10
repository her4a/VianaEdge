#pragma once
#include <string>

namespace VianaEdge::Infrastructure {
    class WinInetClient {
    public:
        // Static helper to perform a simple HTTP GET
        static std::string Get(const std::string& url);
    };
}