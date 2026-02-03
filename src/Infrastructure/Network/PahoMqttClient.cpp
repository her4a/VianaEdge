#include "PahoMqttClient.h"
#include <iostream>

PahoMqttClient::PahoMqttClient(const std::string& serverUrl, const std::string& clientId) 
    : client(serverUrl, clientId) {}

bool PahoMqttClient::Connect() {
    try {
        client.connect()->wait();
        return true;
    } catch (...) { return false; }
}

void PahoMqttClient::SendMessage(const std::string& topic, const std::string& payload) {
    client.publish(topic, payload, 1, false);
}