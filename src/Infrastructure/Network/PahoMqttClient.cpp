#include "PahoMqttClient.h"
#include <iostream>

namespace VianaEdge::Infrastructure {

    PahoMqttClient::PahoMqttClient(const std::string& brokerUrl, const std::string& clientId)
        : client(brokerUrl, clientId) {
        
        // Register "this" object as the listener
        client.set_callback(*this);

        // Setup Connection Options
        connOpts.set_keep_alive_interval(20);
        connOpts.set_clean_session(false); // Persistent Session
        connOpts.set_automatic_reconnect(1, 60); // Auto Reconnect
    }

    // NEW: Helper to store password (since Connect() takes no args)
    
    void PahoMqttClient::SetPassword(const std::string& pwd) {
        this->password = pwd;
    }

    // -------------------------------------------------------------
    // ICommChannel Implementation
    // -------------------------------------------------------------

    // MODIFIED: No arguments here! Uses the stored 'this->password'
    bool PahoMqttClient::Connect() {
        try {
            std::cout << "[MQTT] Dialing " << client.get_server_uri() << "..." << std::endl;
            
            if (!this->password.empty()) {
                connOpts.set_password(this->password);
                connOpts.set_user_name(client.get_client_id());
            }

            client.connect(connOpts)->wait();
            std::cout << "[MQTT] SUCCESS: Connected to Viana Cloud!" << std::endl;
            return true;
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Connect failed - " << exc.what() << std::endl;
            return false;
        }
    }

    // NEW: Required by Interface
    void PahoMqttClient::Disconnect() {
        try {
            if (client.is_connected()) {
                client.disconnect()->wait();
                std::cout << "[MQTT] Disconnected." << std::endl;
            }
        } catch (...) {
            // Ignore disconnect errors during shutdown
        }
    }

    // NEW: Required by Interface
    bool PahoMqttClient::IsConnected() {
        return client.is_connected();
    }

    bool PahoMqttClient::Publish(const std::string& topic, const std::string& payload) {
        try {
            auto msg = mqtt::make_message(topic, payload);
            msg->set_qos(1);
            
            auto token = client.publish(msg);
            
            // Wait 3 seconds max
            if (token->wait_for(std::chrono::seconds(3))) {
                std::cout << "[MQTT] Sent Message" << std::endl;
                return true;
            }
            else {
                std::cerr << "[MQTT] WARN: Publish timed out (3s)." << std::endl;
                return false; 
            }
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Publish failed - " << exc.what() << std::endl;
            return false;
        }
    }

    // MODIFIED: Returns void to match Interface
    void PahoMqttClient::Subscribe(const std::string& topic) {
        try {
            std::cout << "[MQTT] Subscribing to: " << topic << "..." << std::endl;
            client.subscribe(topic, 1)->wait();
            std::cout << "[MQTT] Listening for commands!" << std::endl;
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Subscribe failed - " << exc.what() << std::endl;
        }
    }

    // -------------------------------------------------------------
    // Internal Callbacks
    // -------------------------------------------------------------

    void PahoMqttClient::SetMessageCallback(MessageCallback callback) {
        this->onMessageReceived = callback;
    }
    
    void PahoMqttClient::message_arrived(mqtt::const_message_ptr msg) {
        std::string topic = msg->get_topic();
        std::string payload = msg->to_string();
        
        if (onMessageReceived) {
            onMessageReceived(topic, payload);
        } else {
            std::cerr << "[MQTT] Warning: Message received but no callback registered." << std::endl;
        }
    }

    void PahoMqttClient::connection_lost(const std::string& cause) {
        std::cout << "\n[MQTT] WARNING: Connection lost! " << cause << std::endl;
    }
}