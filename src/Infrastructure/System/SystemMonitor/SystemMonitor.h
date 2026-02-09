#pragma once
#include <string>
#include <windows.h> // We need Windows API for system stats

namespace VianaEdge::Infrastructure {

    struct SystemMetrics {
        double cpuLoad;      // Percentage (0-100)
        double ramUsage;     // MB Used
        double diskFree;     // GB Free
    };

    class SystemMonitor {
    public:
        SystemMonitor();
        
        // The main function the Agent will call
        SystemMetrics GetMetrics();

    private:
        // Helper variables for calculating CPU load (it requires previous snapshots)
        ULARGE_INTEGER lastCPU, lastSysCPU, lastUserCPU;
        int numProcessors;
        HANDLE self;
        
        void InitCpu();
        double CalculateCpuLoad();
    };
}