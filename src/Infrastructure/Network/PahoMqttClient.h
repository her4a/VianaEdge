#pragma once
#define PAHO_MQTTPP_IMPORTS

#include <string>
#include <mqtt/async_client.h>
#include <functional>
#include "Domain/Interfaces/ICommChannel.h" 

namespace VianaEdge::Infrastructure {

    // 2. Inherit from ICommChannel (The Contract) AND mqtt::callback (The Library)
    class PahoMqttClient : public VianaEdge::Domain::Interfaces::ICommChannel, public virtual mqtt::callback {
    public:
        PahoMqttClient(const std::string& brokerUrl, const std::string& clientId);
        virtual ~PahoMqttClient() = default;

        // --- ICommChannel Implementation (The "Menu" items) ---
        
        // Note: We removed the 'password' argument to match the Interface.
        // You should set the password using SetPassword() before calling Connect().
        bool Connect() override; 
        
        void Disconnect() override;
        
        bool IsConnected() override;
        
        bool Publish(const std::string& topic, const std::string& payload) override;
        
        void Subscribe(const std::string& topic) override;

        // --- Paho Specific Methods (Helper functions) ---

        // New helper to store credentials before connecting
        void SetPassword(const std::string& pwd);

        using MessageCallback = std::function<void(std::string, std::string)>;
        void SetMessageCallback(MessageCallback callback);

    protected:
        // Paho internal callbacks
        void message_arrived(mqtt::const_message_ptr msg) override;
        void connection_lost(const std::string& cause) override;
        void delivery_complete(mqtt::delivery_token_ptr token) override {} // Optional but good to have

    private:
        mqtt::async_client client;
        mqtt::connect_options connOpts;
        std::string password; // Stored password for the Connect() call
        
        MessageCallback onMessageReceived; 
    };
}