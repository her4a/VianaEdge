#include "SqliteStore.h"
#include <iostream>

namespace VianaEdge::Infrastructure {

    // Constructor: Just opens the DB and calls InitTables
    SqliteStore::SqliteStore(const std::string& dbPath) {
        int rc = sqlite3_open(dbPath.c_str(), &db);
        if (rc) {
            std::cerr << "[DB Error] Can't open database: " << sqlite3_errmsg(db) << std::endl;
        } else {
            InitTables();
        }
    }

    // Destructor
    SqliteStore::~SqliteStore() {
        if (db) {
            sqlite3_close(db);
        }
    }

    // Initialize the Database Schema (Updated for Role 2)
    void SqliteStore::InitTables() {
        // We added new columns: mqtt_broker, mqtt_password, mqtt_port
        const char* sql = 
            "CREATE TABLE IF NOT EXISTS config ("
            "id INTEGER PRIMARY KEY, "
            "device_id TEXT, "
            "registered INTEGER, "
            "mqtt_broker TEXT, "
            "mqtt_password TEXT, "
            "mqtt_port INTEGER"
            ");";

        char* errMsg = 0;
        int rc = sqlite3_exec(db, sql, 0, 0, &errMsg);
        if (rc != SQLITE_OK) {
            std::cerr << "[DB Error] InitTables failed: " << errMsg << std::endl;
            sqlite3_free(errMsg);
        }
    }

    // SaveConfig: Save ALL details including Cloud Keys
    void SqliteStore::SaveConfig(const VianaEdge::Domain::DeviceConfig& config) {
        std::lock_guard<std::mutex> lock(dbMutex);

        const char* sql = "INSERT OR REPLACE INTO config (id, device_id, registered, mqtt_broker, mqtt_password, mqtt_port) VALUES (1, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
            // Bind values (1-based index)
            sqlite3_bind_text(stmt, 1, config.deviceId.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_int (stmt, 2, config.isRegistered ? 1 : 0);
            sqlite3_bind_text(stmt, 3, config.mqttBrokerUrl.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 4, config.mqttPassword.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_int (stmt, 5, config.mqttPort);

            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[DB Error] Failed to save: " << sqlite3_errmsg(db) << std::endl;
            } else {
                std::cout << "[DB] Config saved for: " << config.deviceId << std::endl;
            }
        }
        sqlite3_finalize(stmt);
    }

    // LoadConfig: Read ALL details back into memory
    VianaEdge::Domain::DeviceConfig SqliteStore::LoadConfig() {
        std::lock_guard<std::mutex> lock(dbMutex);

        VianaEdge::Domain::DeviceConfig config;
        // Set defaults to avoid crashes if DB is empty
        config.deviceId = "UNKNOWN";
        config.isRegistered = false;
        config.mqttPort = 1883;

        const char* sql = "SELECT device_id, registered, mqtt_broker, mqtt_password, mqtt_port FROM config WHERE id = 1;";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                // Column 0: Device ID
                const unsigned char* txtId = sqlite3_column_text(stmt, 0);
                if (txtId) config.deviceId = reinterpret_cast<const char*>(txtId);

                // Column 1: Registered
                config.isRegistered = sqlite3_column_int(stmt, 1) > 0;

                // Column 2: Broker URL
                const unsigned char* txtBroker = sqlite3_column_text(stmt, 2);
                if (txtBroker) config.mqttBrokerUrl = reinterpret_cast<const char*>(txtBroker);

                // Column 3: Password
                const unsigned char* txtPass = sqlite3_column_text(stmt, 3);
                if (txtPass) config.mqttPassword = reinterpret_cast<const char*>(txtPass);

                // Column 4: Port
                config.mqttPort = sqlite3_column_int(stmt, 4);
            }
        }
        sqlite3_finalize(stmt);
        return config;
    }

} // End Namespace