#pragma once
#include "../Infrastructure/Network/PahoMqttClient.h"
#include "../Infrastructure/LocalDatabase/SqliteStore.h"
#include "../Infrastructure/System/OtaUpdater.h"

class AgentWorker {
public:
    void Initialize();
    void Run(); // The main loop goes here

private:
    VianaEdge::Infrastructure::SqliteStore db{"viana_edge.db"};
    VianaEdge::Infrastructure::PahoMqttClient mqtt{"tcp://broker.emqx.io:1883", "VianaEdgeAgent"};
    VianaEdge::Infrastructure::OtaUpdater otaUpdater;
    
    std::string deviceId;
    
    void FlushQueue();
};