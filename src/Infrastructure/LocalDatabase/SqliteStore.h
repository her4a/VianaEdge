#pragma once

// 1. Include the Interface (which already includes DeviceConfig.h)
#include "../../Domain/IDeviceStore.h" 

#include <sqlite3.h>
#include <string>
#include <mutex>

namespace VianaEdge::Infrastructure {

    // Inherit from the Domain Interface
    class SqliteStore : public VianaEdge::Domain::IDeviceStore {
    public:
        explicit SqliteStore(const std::string& dbPath = "edge_state.db");
        ~SqliteStore() override;

        // --- FIX IS HERE ---
        // The signature must match IDeviceStore.h exactly.
        // We use the full namespace to be safe, but the arguments match Step 2.
        void SaveConfig(const VianaEdge::Domain::DeviceConfig& config) override;
        VianaEdge::Domain::DeviceConfig LoadConfig() override;

    private:
        sqlite3* db = nullptr;
        std::mutex dbMutex;
        void InitializeDatabase();
    };

}