// #pragma once
// #include "../../Domain/IHardwareId.h"

// class WmiHardwareId : public IHardwareId {
// public:
//     std::string GetSerialNumber() override;
// };

#pragma once
#include <string>

class WmiHardwareId {
public:
    // Tries to get the BIOS Serial Number.
    // Returns "UNKNOWN_ID" if it fails.
    static std::string GetDeviceSerial();
};