#pragma once
#include <string>
#include <vector>
#include <sqlite3.h>

namespace VianaEdge::Infrastructure {

    // A simple container for our saved messages
    struct OfflineMessage {
        int id;
        std::string topic;
        std::string payload;
    };

    class SqliteStore {
    public:
        SqliteStore(const std::string& dbPath);
        ~SqliteStore();

        // 1. Setup
        bool Initialize();

        // 2. Config Methods (Role 2)
        bool SaveConfig(const std::string& deviceId, const std::string& mqttPassword);
        bool LoadConfig(std::string& deviceId, std::string& mqttPassword);

        // 3. OFFLINE QUEUE METHODS (Role 6 - NEW!)
        // Save a message when internet is down
        bool SaveOfflineMessage(const std::string& topic, const std::string& payload);
        
        // Retrieve all saved messages to send them later
        std::vector<OfflineMessage> GetOfflineMessages();
        
        // Delete a message after it is successfully sent
        bool DeleteOfflineMessage(int id);

    private:
        std::string dbPath;
        sqlite3* db;
    };
}