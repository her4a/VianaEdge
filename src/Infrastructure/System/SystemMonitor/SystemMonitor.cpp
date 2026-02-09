#include "SystemMonitor.h"
#include <iostream>
#include <windows.h>
#include <psapi.h>

namespace VianaEdge::Infrastructure {

    SystemMonitor::SystemMonitor() {
        InitCpu();
    }

    void SystemMonitor::InitCpu() {
        SYSTEM_INFO sysInfo;
        FILETIME ftime, fsys, fuser;

        GetSystemInfo(&sysInfo);
        numProcessors = sysInfo.dwNumberOfProcessors;

        GetSystemTimeAsFileTime(&ftime);
        self = GetCurrentProcess();
        GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);

        lastCPU.LowPart = ftime.dwLowDateTime;
        lastCPU.HighPart = ftime.dwHighDateTime;

        lastSysCPU.LowPart = fsys.dwLowDateTime;
        lastSysCPU.HighPart = fsys.dwHighDateTime;

        lastUserCPU.LowPart = fuser.dwLowDateTime;
        lastUserCPU.HighPart = fuser.dwHighDateTime;
    }

    double SystemMonitor::CalculateCpuLoad() {
        FILETIME ftime, fsys, fuser;
        ULARGE_INTEGER now, sys, user;
        double percent;

        GetSystemTimeAsFileTime(&ftime);
        GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);

        now.LowPart = ftime.dwLowDateTime;
        now.HighPart = ftime.dwHighDateTime;

        sys.LowPart = fsys.dwLowDateTime;
        sys.HighPart = fsys.dwHighDateTime;

        user.LowPart = fuser.dwLowDateTime;
        user.HighPart = fuser.dwHighDateTime;

        percent = (double)(sys.QuadPart - lastSysCPU.QuadPart) +
            (user.QuadPart - lastUserCPU.QuadPart);
        percent /= (now.QuadPart - lastCPU.QuadPart);
        percent /= numProcessors;
        lastCPU = now;
        lastUserCPU = user;
        lastSysCPU = sys;

        return percent * 100;
    }

    SystemMetrics SystemMonitor::GetMetrics() {
        SystemMetrics metrics;

        // 1. CPU
        metrics.cpuLoad = CalculateCpuLoad();

        // 2. RAM
        PROCESS_MEMORY_COUNTERS_EX pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
            metrics.ramUsage = pmc.WorkingSetSize / (1024.0 * 1024.0); // Convert Bytes to MB
        } else {
            metrics.ramUsage = 0;
        }

        // 3. Disk (Check space on C:)
        ULARGE_INTEGER freeBytes;
        if (GetDiskFreeSpaceExA("C:\\", &freeBytes, NULL, NULL)) {
            metrics.diskFree = freeBytes.QuadPart / (1024.0 * 1024.0 * 1024.0); // Convert to GB
        } else {
            metrics.diskFree = 0;
        }

        return metrics;
    }
}