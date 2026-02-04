#pragma once
#include "../../Domain/IDeviceStore.h"
#include <sqlite3.h>
#include <string>
#include <mutex> // <--- 1. ADD THIS IMPORT

namespace VianaEdge::Infrastructure {
    
    class SqliteStore : public Domain::IDeviceStore {
    public:
        explicit SqliteStore(const std::string& dbPath);
        ~SqliteStore() override;

        // Fulfilling the contract
        void SaveConfig(const Domain::DeviceConfig& config) override;
        Domain::DeviceConfig LoadConfig() override;

    private:
        sqlite3* db;
        std::mutex dbMutex; // <--- 2. ADD THIS VARIABLE
        void InitTables();
    };
}