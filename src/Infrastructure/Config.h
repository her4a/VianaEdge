#pragma once
#include <string>

namespace VianaEdge {
    namespace Config {
        // Network Settings
        const std::string MQTT_BROKER   = "tcp://broker.emqx.io:1883";
        const std::string MQTT_CLIENT_ID = "VianaEdgeAgent";
        
        // API Settings
        const std::string RESCUE_API_URL = "http://mock-cloud-api.com/rescue/";
        
        // File Paths
        const std::string DB_NAME       = "viana_edge.db";
        const std::string AGENT_EXE     = "VianaAgent.exe";
        const std::string AGENT_BACKUP  = "VianaAgent.old";
    }
}