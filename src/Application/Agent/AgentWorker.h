#pragma once

#include "Infrastructure/Network/PahoMqttClient.h"
#include "Infrastructure/Persistence/SqliteStore.h"
#include "Infrastructure/Installers/MsiInstaller.h" 
#include "Core/Logger/CloudLogger.h"
#include "Infrastructure/System/SystemMonitor/SystemMonitor.h"
#include "Core/Helpers/StringHelper.h"

class AgentWorker {
public:
    void Initialize();
    void Run(); 

private:
    VianaEdge::Infrastructure::SqliteStore db{"viana_edge.db"};
    VianaEdge::Infrastructure::PahoMqttClient mqtt{"tcp://broker.emqx.io:1883", "VianaEdgeAgent"};
    VianaEdge::Infrastructure::MsiInstaller installer;
    std::unique_ptr<VianaEdge::Infrastructure::CloudLogger> logger;
    std::unique_ptr<VianaEdge::Infrastructure::SystemMonitor> monitor;
    
    std::string deviceId;
    
    void FlushQueue();
};