#pragma once
#include "Domain/Interfaces/IServiceHandler.h"
#include <string>
#include <functional>

// This defines the class so other files (like ServiceMain) can see it.
class WindowsService : public IServiceHandler {
public:
    void RunServiceLoop(const std::string& name, std::function<void()> onStart) override;
    void SetStatus(bool isRunning) override;
};