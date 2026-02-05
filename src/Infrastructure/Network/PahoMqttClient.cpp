#include "PahoMqttClient.h"
#include <iostream>
#include <nlohmann/json.hpp> // <--- NEW: Add this

using json = nlohmann::json;   // <--- Shortcut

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
    bool PahoMqttClient::Publish(const std::string& topic, const std::string& payload) {
        try {
            auto msg = mqtt::make_message(topic, payload);
            msg->set_qos(1);
            client.publish(msg)->wait();
            std::cout << "[MQTT] Sent Heartbeat" << std::endl;
            return true; // <--- SUCCESS
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Publish failed - " << exc.what() << std::endl;
            return false; // <--- FAILURE (Tell main.cpp to save it!)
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
    // --------------------------------------------------------
    // EVENT: MESSAGE ARRIVED (The Brain)
    // --------------------------------------------------------
    void PahoMqttClient::message_arrived(mqtt::const_message_ptr msg) {
        std::string payload = msg->to_string();
        
        std::cout << "\n=========================================" << std::endl;
        std::cout << "[COMMAND RECEIVED] Topic: " << msg->get_topic() << std::endl;
        std::cout << "[PAYLOAD] " << payload << std::endl;

        try {
            // 1. Parse the JSON
            auto j = json::parse(payload);

            // 2. Check for "command"
            if (j.contains("command")) {
                std::string cmd = j["command"];

                if (cmd == "reboot") {
                    std::cout << "[ACTION] REBOOT COMMAND DETECTED!" << std::endl;
                    
                    // 3. Send Acknowledgment (So the cloud knows we heard it)
                    //Publish("viana/events", "{\"event\": \"rebooting\", \"status\": \"success\"}");

                    std::cout << "[SYSTEM] INITIATING REBOOT SEQUENCE (60s timer)..." << std::endl;
                    
                    // 4. EXECUTE WINDOWS COMMAND
                    // "/r" = reboot, "/t 60" = 60 seconds delay, "/c" = comment
                    std::system("shutdown /r /t 60 /c \"Viana Agent Remote Reboot Test\"");
                }
                else {
                    std::cout << "[WARNING] Unknown command: " << cmd << std::endl;
                }
            }
        }
        catch (json::parse_error& e) {
            std::cerr << "[ERROR] JSON Parse Failed: " << e.what() << std::endl;
        }
        std::cout << "=========================================\n" << std::endl;
    }

    void PahoMqttClient::connection_lost(const std::string& cause) {
        std::cout << "\n[MQTT] WARNING: Connection lost! " << cause << std::endl;
    }

}