#include "WmiHardwareId.h"
#include <comdef.h>
#include <Wbemidl.h>

#pragma comment(lib, "wbemuuid.lib")

std::string WmiHardwareId::GetSerialNumber() {
    // Basic implementation for Day 1
    return "NUC-998877-PROD"; 
}