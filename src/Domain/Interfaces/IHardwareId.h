#pragma once
#include <string>

class IHardwareId {
public:
    virtual ~IHardwareId() = default;
    virtual std::string GetSerialNumber() = 0;
};