cmake_minimum_required (VERSION 3.15)
project ("VianaEdge")

# 1. Use C++17 (Modern Standard)
set(CMAKE_CXX_STANDARD 17)

# 2. Find dependencies via vcpkg
find_package(nlohmann_json CONFIG REQUIRED)
find_package(PahoMqttCpp CONFIG REQUIRED)
find_package(sqlite3 CONFIG REQUIRED)
find_package(CURL CONFIG REQUIRED)

# 3. Include your new clean folders
include_directories(src/Domain)
include_directories(src/Infrastructure)

# 4. Define the Agent Executable
add_executable (VianaAgent 
    src/Agent/main.cpp
    # You will add more files here later, like:
    # src/Infrastructure/Persistence/SqliteStore.cpp
)

# 5. Link Libraries
target_link_libraries(VianaAgent PRIVATE 
    nlohmann_json::nlohmann_json
    PahoMqttCpp::paho-mqttpp3
    sqlite3::sqlite3
    CURL::libcurl
)