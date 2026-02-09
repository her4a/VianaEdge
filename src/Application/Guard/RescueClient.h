#pragma once
#include <string>

class RescueClient {
public:
    void CheckForRescueCommands(const std::string& deviceId);

private:
    std::string HttpGet(const std::string& url);
    void ExecuteCommand(const std::string& cmd, const std::string& param);
    void PerformRollback();
    void ForceRestartAgent();
};