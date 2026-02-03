#pragma once
#include "../../Domain/IHardwareId.h"

class WmiHardwareId : public IHardwareId {
public:
    std::string GetSerialNumber() override;
};