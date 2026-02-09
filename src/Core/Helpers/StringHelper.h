#pragma once
#include <string>
#include <vector>
#include <sstream>

namespace VianaEdge::Core::Helpers {

    class StringHelper {
    public:
        // Static method so you don't need to create an instance
        static std::vector<std::string> Split(const std::string& str, char delimiter) {
            std::vector<std::string> tokens;
            std::string token;
            std::istringstream tokenStream(str);
            while (std::getline(tokenStream, token, delimiter)) {
                tokens.push_back(token);
            }
            return tokens;
        }
    };
}   