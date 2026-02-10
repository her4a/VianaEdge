#pragma once
#include <string>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <ctime>

using json = nlohmann::json;
namespace fs = std::filesystem;


enum class UpdateState {
    IDLE,           
    DOWNLOADING,    
    STAGED,         
    INSTALLING,     
    ROLLBACK,       
    FAILED          
};

// Helper to serialize Enum to JSON automatically
NLOHMANN_JSON_SERIALIZE_ENUM(UpdateState, {
    {UpdateState::IDLE, "IDLE"},
    {UpdateState::DOWNLOADING, "DOWNLOADING"},
    {UpdateState::STAGED, "STAGED"},
    {UpdateState::INSTALLING, "INSTALLING"},
    {UpdateState::ROLLBACK, "ROLLBACK"},
    {UpdateState::FAILED, "FAILED"}
})

class StateManager {
private:
    std::string stateFilePath;

public:
    StateManager() {
        // We store state in C:\ProgramData\VianaEdge so it survives reboots
        char* buf = nullptr;
        size_t sz = 0;
        if (_dupenv_s(&buf, &sz, "ProgramData") == 0 && buf != nullptr) {
            fs::path path = fs::path(buf) / "VianaEdge";
            if (!fs::exists(path)) fs::create_directories(path);
            stateFilePath = (path / "update_state.json").string();
            free(buf);
        }
    }

    void SaveState(UpdateState state, const std::string& version = "", const std::string& filePath = "") {
        json j;
        j["state"] = state;
        j["target_version"] = version;
        j["file_path"] = filePath;
        j["timestamp"] = std::time(nullptr);

        std::ofstream file(stateFilePath);
        if (file.is_open()) {
            file << j.dump(4);
        }
    }

    UpdateState LoadState(std::string& outFilePath) {
        if (!fs::exists(stateFilePath)) return UpdateState::IDLE;

        try {
            std::ifstream file(stateFilePath);
            json j;
            file >> j;
            
            if (j.contains("file_path")) outFilePath = j["file_path"];
            return j["state"].get<UpdateState>();
        } catch (...) {
            return UpdateState::IDLE; 
        }
    }
    
    void ClearState() {
        SaveState(UpdateState::IDLE);
    }
};