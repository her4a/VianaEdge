cmake_minimum_required (VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE "C:/Users/User/On-The-Job/VianaEdge/vcpkg/scripts/buildsystems/vcpkg.cmake")
project ("VianaEdge")

project ("VianaEdge")
set(CMAKE_CXX_STANDARD 17)

# 2. Find Packages
find_package(nlohmann_json CONFIG REQUIRED)
find_package(PahoMqttCpp CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(CURL REQUIRED)

# 3. DEFINE THE TARGET FIRST (Crucial Step)
# This creates the "VianaAgent" object so CMake knows what it is
add_executable(VianaAgent 
    src/Agent/main.cpp
    src/Infrastructure/LocalDatabase/SqliteStore.cpp
    src/Infrastructure/Network/PahoMqttClient.cpp
    src/Infrastructure/Windows/WmiHardwareId.cpp
)

# 4. NOW apply settings to that target
target_include_directories(VianaAgent PRIVATE 
    src/Domain
    src/Infrastructure/LocalDatabase
    src/Infrastructure/Network
    src/Infrastructure/Windows
)

target_link_libraries(VianaAgent PRIVATE 
    nlohmann_json::nlohmann_json
    PahoMqttCpp::paho-mqttpp3
    unofficial::sqlite3::sqlite3
    CURL::libcurl
)

# 5. Define Guard Target
add_executable(VianaGuard 
    src/Guard/RescueClient.cpp
    src/Guard/ServiceMain.cpp
)

target_link_libraries(VianaGuard PRIVATE CURL::libcurl)