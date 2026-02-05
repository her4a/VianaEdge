#include "SqliteStore.h"
#include <iostream>

namespace VianaEdge::Infrastructure {

    SqliteStore::SqliteStore(const std::string& path) : dbPath(path), db(nullptr) {}

    SqliteStore::~SqliteStore() {
        if (db) {
            sqlite3_close(db);
        }
    }

    // --------------------------------------------------------
    // INITIALIZE (Create Tables)
    // --------------------------------------------------------
    bool SqliteStore::Initialize() {
        if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
            std::cerr << "[DB] ERROR: Can't open database: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }

        // 1. Config Table (Existing)
        const char* sqlConfig = 
            "CREATE TABLE IF NOT EXISTS device_config ("
            "id INTEGER PRIMARY KEY, "
            "device_id TEXT, "
            "mqtt_password TEXT);";

        char* errMsg = nullptr;
        if (sqlite3_exec(db, sqlConfig, 0, 0, &errMsg) != SQLITE_OK) {
            std::cerr << "[DB] ERROR: Config Table create error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            return false;
        }

        // 2. Offline Queue Table (NEW FOR ROLE 6)
        const char* sqlQueue = 
            "CREATE TABLE IF NOT EXISTS offline_queue ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "topic TEXT, "
            "payload TEXT, "
            "created_at INTEGER);";

        if (sqlite3_exec(db, sqlQueue, 0, 0, &errMsg) != SQLITE_OK) {
            std::cerr << "[DB] ERROR: Queue Table create error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            return false;
        }

        return true;
    }

    // --------------------------------------------------------
    // CONFIG METHODS (Role 2 - Keep these as they were)
    // --------------------------------------------------------
    bool SqliteStore::SaveConfig(const std::string& deviceId, const std::string& mqttPassword) {
        std::string sql = "INSERT OR REPLACE INTO device_config (id, device_id, mqtt_password) VALUES (1, '" + deviceId + "', '" + mqttPassword + "');";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), 0, 0, &errMsg) != SQLITE_OK) {
            std::cerr << "[DB] Save Config Error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            return false;
        }
        return true;
    }

    bool SqliteStore::LoadConfig(std::string& deviceId, std::string& mqttPassword) {
        std::string sql = "SELECT device_id, mqtt_password FROM device_config WHERE id = 1;";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, 0) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                const unsigned char* dId = sqlite3_column_text(stmt, 0);
                const unsigned char* pass = sqlite3_column_text(stmt, 1);
                
                if (dId) deviceId = reinterpret_cast<const char*>(dId);
                if (pass) mqttPassword = reinterpret_cast<const char*>(pass);
                
                sqlite3_finalize(stmt);
                return true;
            }
        }
        sqlite3_finalize(stmt);
        return false;
    }

    // --------------------------------------------------------
    // ROLE 6: OFFLINE QUEUE METHODS (NEW!)
    // --------------------------------------------------------
    
    // SAVE: Put data into the bucket
    bool SqliteStore::SaveOfflineMessage(const std::string& topic, const std::string& payload) {
        // NOTE: In production, use prepared statements to prevent SQL Injection!
        // For this prototype, we'll keep it simple string concatenation.
        std::string sql = "INSERT INTO offline_queue (topic, payload, created_at) VALUES ('" 
                          + topic + "', '" + payload + "', strftime('%s','now'));";
        
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), 0, 0, &errMsg) != SQLITE_OK) {
            std::cerr << "[DB] Save Queue Error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            return false;
        }
        std::cout << "[DB] Buffered offline message to disk." << std::endl;
        return true;
    }

    // GET: Scoop data out of the bucket
    std::vector<OfflineMessage> SqliteStore::GetOfflineMessages() {
        std::vector<OfflineMessage> messages;
        std::string sql = "SELECT id, topic, payload FROM offline_queue ORDER BY id ASC LIMIT 50;"; // Limit to avoid memory spikes
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, 0) == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                OfflineMessage msg;
                msg.id = sqlite3_column_int(stmt, 0);
                msg.topic = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
                msg.payload = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
                messages.push_back(msg);
            }
        }
        sqlite3_finalize(stmt);
        return messages;
    }

    // DELETE: Remove data from the bucket (after sending)
    bool SqliteStore::DeleteOfflineMessage(int id) {
        std::string sql = "DELETE FROM offline_queue WHERE id = " + std::to_string(id) + ";";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), 0, 0, &errMsg) != SQLITE_OK) {
            std::cerr << "[DB] Delete Queue Error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            return false;
        }
        return true;
    }

}