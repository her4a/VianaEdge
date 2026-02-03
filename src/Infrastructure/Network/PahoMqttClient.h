#pragma once
#include <string>
#include <mqtt/async_client.h>

class PahoMqttClient {
public:
    PahoMqttClient(const std::string& serverUrl, const std::string& clientId);
    bool Connect();
    void SendMessage(const std::string& topic, const std::string& payload);
private:
    mqtt::async_client client;
};