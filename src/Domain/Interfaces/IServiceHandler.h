#pragma once
#include <string>
#include <functional>

// Abstract contract for any OS Service (Windows Service, Linux Daemon)
class IServiceHandler {
public:
    virtual ~IServiceHandler() = default;

    // Registers the service with the OS (Blocking call)
    virtual void RunServiceLoop(const std::string& serviceName, std::function<void()> onStart) = 0;
    
    // Reports status to the OS
    virtual void SetStatus(bool isRunning) = 0;
};