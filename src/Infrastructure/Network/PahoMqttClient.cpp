#include "PahoMqttClient.h"
#include "../System/OtaUpdater.h"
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
        // 1. Keep Session: Remember what we missed while offline
        connOpts.set_clean_session(false);
        
        // 2. THE FIX: Auto Reconnect (Min 1 sec, Max 60 sec)
        connOpts.set_automatic_reconnect(1, 60);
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
    // PUBLISH (Talking) - UPDATED WITH TIMEOUT
    // --------------------------------------------------------
    bool PahoMqttClient::Publish(const std::string& topic, const std::string& payload) {
        try {
            auto msg = mqtt::make_message(topic, payload);
            msg->set_qos(1);
            
            // START THE SEND
            auto token = client.publish(msg);
            
            // WAIT MAX 3 SECONDS
            // If internet is good, this finishes instantly.
            // If internet is bad, we wait 3s, then Fail -> Save to Disk.
            if (token->wait_for(std::chrono::seconds(3))) {
                std::cout << "[MQTT] Sent Heartbeat" << std::endl;
                return true; // Success
            }
            else {
                std::cerr << "[MQTT] WARN: Publish timed out (3s). Assuming Offline." << std::endl;
                return false; // Fail -> Trigger Disk Save
            }
        }
        catch (const mqtt::exception& exc) {
            std::cerr << "[MQTT] ERROR: Publish failed - " << exc.what() << std::endl;
            return false;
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
    // EVENT: MESSAGE ARRIVED (The Brain)
    // --------------------------------------------------------
    void PahoMqttClient::message_arrived(mqtt::const_message_ptr msg) {
        std::string payload = msg->to_string();
        
        std::cout << "\n=========================================" << std::endl;
        std::cout << "[COMMAND RECEIVED] Topic: " << msg->get_topic() << std::endl;
        std::cout << "[PAYLOAD] " << payload << std::endl;

        try {
            auto j = json::parse(payload);

            if (j.contains("command")) {
                std::string cmd = j["command"];

                // --- COMMAND: REBOOT ---
                if (cmd == "reboot") {
                    std::cout << "[ACTION] REBOOT COMMAND DETECTED!" << std::endl;
                    std::cout << "[SYSTEM] INITIATING REBOOT SEQUENCE..." << std::endl;
                    // Note: We removed the Publish to avoid deadlock here in Role 5
                    std::system("shutdown /r /t 60 /c \"Viana Agent Remote Reboot\"");
                }
                
                // --- COMMAND: UPDATE (ROLE 7 NEW) ---
                else if (cmd == "update") {
                    std::cout << "[ACTION] OTA UPDATE COMMAND DETECTED!" << std::endl;
                    
                    // We need a URL to download from
                    if (j.contains("url")) {
                        std::string url = j["url"];
                        
                        // Trigger the Updater
                        // If this returns true, the script is running and we must die.
                        if (OtaUpdater::PerformUpdate(url)) {
                            std::cout << "[SYSTEM] Update script launched. Exiting process..." << std::endl;
                            std::exit(0); // <--- TERMINATE AGENT SO FILE CAN BE SWAPPED
                        }
                    } else {
                        std::cerr << "[ERROR] Update command missing 'url' parameter." << std::endl;
                    }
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