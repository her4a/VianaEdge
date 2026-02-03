#include "SqliteStore.h"
#include <iostream>

// 1. WRAP EVERYTHING IN THE NAMESPACE
namespace VianaEdge::Infrastructure {

    // Constructor: Connect to DB and Create Table
    SqliteStore::SqliteStore(const std::string& dbPath) {
        int rc = sqlite3_open(dbPath.c_str(), &db);
        if (rc) {
            std::cerr << "[DB Error] Can't open database: " << sqlite3_errmsg(db) << std::endl;
        } else {
            // Create the table immediately
            const char* sql = "CREATE TABLE IF NOT EXISTS config (id INTEGER PRIMARY KEY, device_id TEXT, registered INTEGER);";
            char* errMsg = 0;
            rc = sqlite3_exec(db, sql, 0, 0, &errMsg);
            if (rc != SQLITE_OK) {
                std::cerr << "[DB Error] SQL error: " << errMsg << std::endl;
                sqlite3_free(errMsg);
            }
        }
    }

    // Destructor
    SqliteStore::~SqliteStore() {
        if (db) {
            sqlite3_close(db);
        }
    }

    // SaveConfig: The "Write" Operation
    // Note: We use the full namespace for DeviceConfig just to be safe
    void SqliteStore::SaveConfig(const VianaEdge::Domain::DeviceConfig& config) {
        // SAFETY LOCK: Wait if someone else is using the DB
        std::lock_guard<std::mutex> lock(dbMutex);

        const char* sql = "INSERT OR REPLACE INTO config (id, device_id, registered) VALUES (1, ?, ?);";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, config.deviceId.c_str(), -1, SQLITE_STATIC);
            // Assuming your struct uses 'isRegistered' boolean
            sqlite3_bind_int(stmt, 2, config.isRegistered ? 1 : 0);
            
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[DB Error] Failed to save: " << sqlite3_errmsg(db) << std::endl;
            } else {
                std::cout << "[DB] Config saved for: " << config.deviceId << std::endl;
            }
        }
        sqlite3_finalize(stmt);
    }

    // LoadConfig: The "Read" Operation
    VianaEdge::Domain::DeviceConfig SqliteStore::LoadConfig() {
        // SAFETY LOCK
        std::lock_guard<std::mutex> lock(dbMutex);

        VianaEdge::Domain::DeviceConfig config = {"UNKNOWN", false}; 
        const char* sql = "SELECT device_id, registered FROM config WHERE id = 1;";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                const unsigned char* text = sqlite3_column_text(stmt, 0);
                if (text) config.deviceId = reinterpret_cast<const char*>(text);
                config.isRegistered = sqlite3_column_int(stmt, 1) > 0;
            }
        }
        sqlite3_finalize(stmt);
        return config;
    }

} // End Namespace