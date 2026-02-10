#pragma once

#include "Infrastructure/Network/PahoMqttClient.h"
#include "Infrastructure/Persistence/SqliteStore.h" 
#include "Core/Logger/CloudLogger.h"
#include "Infrastructure/System/SystemMonitor/SystemMonitor.h"

// 1. NEW INCLUDES
#include "Infrastructure/IPC/SharedMemory.h"
#include <memory>

class AgentWorker {
public:
    void Initialize();
    void Run(); 

private:
    VianaEdge::Infrastructure::SqliteStore db{"viana_edge.db"};
    VianaEdge::Infrastructure::PahoMqttClient mqtt{"tcp://broker.emqx.io:1883", "VianaEdgeAgent"};
    
    
    std::unique_ptr<VianaEdge::Infrastructure::CloudLogger> logger;
    std::unique_ptr<VianaEdge::Infrastructure::SystemMonitor> monitor;
    
    // 2. NEW MEMBER (The Heartbeat Pulse)
    std::unique_ptr<SharedMemory> heartbeat;

    std::string deviceId;
    
    void FlushQueue();
};