#include "SqliteStore.h"
#include <iostream>

SqliteStore::SqliteStore(const std::string& dbPath) {
    sqlite3_open(dbPath.c_str(), &db);
    const char* sql = "CREATE TABLE IF NOT EXISTS config (id INTEGER PRIMARY KEY, device_id TEXT, registered INTEGER);";
    sqlite3_exec(db, sql, 0, 0, 0);
}

SqliteStore::~SqliteStore() { sqlite3_close(db); }

void SqliteStore::SaveConfig(const DeviceConfig& config) {
    // Simplified for Day 1
    std::cout << "[DB] Saving configuration for " << config.deviceId << std::endl;
}

DeviceConfig SqliteStore::LoadConfig() {
    return {"UNKNOWN", false};
}