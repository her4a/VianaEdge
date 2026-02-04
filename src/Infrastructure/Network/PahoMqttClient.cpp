#include "PahoMqttClient.h"
#include <iostream>

namespace VianaEdge::Infrastructure {

    PahoMqttClient::PahoMqttClient(const std::string& brokerUrl, const std::string& clientId)
        : client(brokerUrl, clientId) {
        
        // 1. IMPORTANT: Register "this" object as the listener
        client.set_callback(*this);

        connOpts.set_keep_alive_interval(20);
        connOpts.set_clean_session(true);
    }

    // --------------------------------------------------------
    // CONNECT
    // --------------------------------------------------------
    bool PahoMqttClient::Connect(const std::string& password) {
        try {
            std::cout << "[MQTT] Dialing " << client.get_server_uri() << "..." << std::endl;
            if (!password.empty()) {
                connOpts.set_password(password);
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

    // --------------------------------------------------------
    // PUBLISH (Talking)
    // --------------------------------------------------------
    void PahoMqttClient::Publish(const std::string& topic, const std::string& payload) {
        try {
            auto msg = mqtt::make_message(topic, payload);
            msg->set_qos(1);
            client.publish(msg)->wait();
            std::cout << "[MQTT] Sent Heartbeat" << std::endl; // Shortened log
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Publish failed - " << exc.what() << std::endl;
        }
    }

    // --------------------------------------------------------
    // SUBSCRIBE (Listening) -- NEW!
    // --------------------------------------------------------
    void PahoMqttClient::Subscribe(const std::string& topic) {
        try {
            std::cout << "[MQTT] Subscribing to: " << topic << "..." << std::endl;
            client.subscribe(topic, 1)->wait(); // QoS 1
            std::cout << "[MQTT] Listening for commands!" << std::endl;
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Subscribe failed - " << exc.what() << std::endl;
        }
    }

    // --------------------------------------------------------
    // EVENT: MESSAGE ARRIVED -- NEW!
    // --------------------------------------------------------
    void PahoMqttClient::message_arrived(mqtt::const_message_ptr msg) {
        // This triggers AUTOMATICALLY when data comes in
        std::cout << "\n=========================================" << std::endl;
        std::cout << "[COMMAND RECEIVED] Topic: " << msg->get_topic() << std::endl;
        std::cout << "[PAYLOAD] " << msg->to_string() << std::endl;
        std::cout << "=========================================\n" << std::endl;
        
        // (In Role 5, we will actually execute the command here)
    }

    void PahoMqttClient::connection_lost(const std::string& cause) {
        std::cout << "\n[MQTT] WARNING: Connection lost! " << cause << std::endl;
    }

}