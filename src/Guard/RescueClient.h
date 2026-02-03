#pragma once
#include <string>

class RescueClient {
public:
    void CheckForRescueCommands(const std::string& deviceId);

private:
    void PerformRollback();
    void ForceRestartAgent();
};