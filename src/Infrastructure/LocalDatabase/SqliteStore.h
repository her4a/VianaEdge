#pragma once
#include "../../Domain/IDeviceStore.h"
#include <sqlite3.h>

class SqliteStore : public IDeviceStore {
public:
    SqliteStore(const std::string& dbPath);
    ~SqliteStore();
    void SaveConfig(const DeviceConfig& config) override;
    DeviceConfig LoadConfig() override;
private:
    sqlite3* db;
};