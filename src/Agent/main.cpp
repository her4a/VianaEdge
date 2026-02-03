#include <iostream>
#include "WmiHardwareId.h"
#include "SqliteStore.h"
#include "PahoMqttClient.h"

int main() {
    std::cout << "Viana Edge Agent Starting..." << std::endl;

    WmiHardwareId hardware;
    std::string sn = hardware.GetSerialNumber();
    std::cout << "[ID] Detected Hardware Serial: " << sn << std::endl;

    SqliteStore db("viana_edge.db");
    
    PahoMqttClient mqtt("tcp://broker.emqx.io:1883", sn);
    if (mqtt.Connect()) {
        std::cout << "[NET] Connected to Cloud." << std::endl;
        mqtt.SendMessage("viana/heartbeat/" + sn, "{\"status\":\"online\"}");
    }

    return 0;
}