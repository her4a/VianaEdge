#pragma once
#define PAHO_MQTTPP_IMPORTS
#include <string>
#include <mqtt/async_client.h>

namespace VianaEdge::Infrastructure {

    // UPDATE: Inherit from mqtt::callback to handle events
    class PahoMqttClient : public virtual mqtt::callback {
    public:
        PahoMqttClient(const std::string& brokerUrl, const std::string& clientId);
        virtual ~PahoMqttClient() = default;

        bool Connect(const std::string& password);
        void Publish(const std::string& topic, const std::string& payload);
        
        // NEW: Subscribe to a topic
        void Subscribe(const std::string& topic);

    protected:
        // NEW: The "Interrupt" function that runs when a message arrives
        void message_arrived(mqtt::const_message_ptr msg) override;
        
        // We also need to handle connection loss
        void connection_lost(const std::string& cause) override;

    private:
        mqtt::async_client client;
        mqtt::connect_options connOpts;
    };
}