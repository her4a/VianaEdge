cmake_minimum_required (VERSION 3.20)

# 1. Project Setup
project ("VianaEdge" VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --------------------------------------------------------
# 2. Dependencies (Keep your working manual fixes!)
# --------------------------------------------------------

find_package(nlohmann_json CONFIG REQUIRED)

# --- PAHO MQTT MANUAL FIX ---
find_path(PAHO_CPP_INCLUDE_DIR mqtt/async_client.h 
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/include"
    NO_DEFAULT_PATH
)
find_library(PAHO_CPP_LIB 
    NAMES paho-mqttpp3 paho-mqttpp3-static
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/lib"
    NO_DEFAULT_PATH
)
find_library(PAHO_C_LIB 
    NAMES paho-mqtt3a paho-mqtt3as
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/lib"
    NO_DEFAULT_PATH
)

if(PAHO_CPP_LIB AND PAHO_CPP_INCLUDE_DIR AND PAHO_C_LIB)
    message(STATUS "Found Paho C++: ${PAHO_CPP_LIB}")
    add_library(paho-mqttpp3::paho-mqttpp3 UNKNOWN IMPORTED)
    set_target_properties(paho-mqttpp3::paho-mqttpp3 PROPERTIES
        IMPORTED_LOCATION "${PAHO_CPP_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${PAHO_CPP_INCLUDE_DIR}"
        INTERFACE_LINK_LIBRARIES "${PAHO_C_LIB}" 
    )
else()
    message(FATAL_ERROR "Could not find Paho libraries manually.")
endif()

# --- SQLITE3 MANUAL FIX ---
find_path(SQLITE3_INCLUDE_DIR sqlite3.h
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/include"
    NO_DEFAULT_PATH
)
find_library(SQLITE3_LIB
    NAMES sqlite3 sqlite3-static unofficial-sqlite3
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/lib"
    NO_DEFAULT_PATH
)

if(SQLITE3_LIB AND SQLITE3_INCLUDE_DIR)
    message(STATUS "Found SQLite3 Lib: ${SQLITE3_LIB}")
    add_library(sqlite3 UNKNOWN IMPORTED)
    set_target_properties(sqlite3 PROPERTIES
        IMPORTED_LOCATION "${SQLITE3_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${SQLITE3_INCLUDE_DIR}"
    )
else()
    message(FATAL_ERROR "Could not find sqlite3.lib manually.")
endif()

find_package(CURL CONFIG REQUIRED)


# --------------------------------------------------------
# 3. Target 1: The Main Agent (Business Logic)
# --------------------------------------------------------

add_executable(VianaAgent 
    # Entry Point
    src/Boot/AgentMain.cpp

    # Core (Utilities) <--- UPDATED PATHS
    src/Core/Logger/CloudLogger.cpp
    src/Core/Logger/CloudLogger.h
    src/Core/Config/Config.h

    # Application Layer (Orchestration)
    src/Application/Agent/AgentWorker.cpp
    src/Application/Agent/AgentWorker.h

    # Infrastructure: Persistence (Database)
    src/Infrastructure/Persistence/SqliteStore.cpp
    src/Infrastructure/Persistence/SqliteStore.h

    # Infrastructure: Network (MQTT)
    src/Infrastructure/Network/PahoMqttClient.cpp
    src/Infrastructure/Network/PahoMqttClient.h

    # Infrastructure: Installers (Updates)
    src/Infrastructure/Installers/MsiInstaller.cpp
    src/Infrastructure/Installers/MsiInstaller.h

    # Infrastructure: System (Hardware & Monitor)
    src/Infrastructure/System/WmiHardwareId.cpp
    src/Infrastructure/System/WmiHardwareId.h
    src/Infrastructure/System/SystemMonitor/SystemMonitor.cpp
    src/Infrastructure/System/SystemMonitor/SystemMonitor.h
    
    # Domain Interfaces (Headers only, for IDE visibility)
    src/Domain/Interfaces/ICommChannel.h
    src/Domain/Interfaces/IDeviceStore.h
    src/Domain/Entities/DeviceConfig.h
)

target_include_directories(VianaAgent PRIVATE src)

target_link_libraries(VianaAgent PRIVATE
    nlohmann_json::nlohmann_json
    paho-mqttpp3::paho-mqttpp3
    sqlite3
    CURL::libcurl
)

# --------------------------------------------------------
# 4. Target 2: The Guard (Windows Service Watchdog)
# --------------------------------------------------------

add_executable(VianaGuard 
    # Entry Point (Service Mode)
    src/Boot/ServiceMain.cpp

    # Application Layer (Watchdog Logic)
    src/Application/Guard/RescueClient.cpp
    src/Application/Guard/RescueClient.h

    # Infrastructure: Service Handler
    src/Infrastructure/System/WindowsService.cpp
    
    # Core (Logging) <--- UPDATED PATHS
    src/Core/Logger/CloudLogger.cpp 
    src/Core/Logger/CloudLogger.h
)

target_include_directories(VianaGuard PRIVATE src)

target_link_libraries(VianaGuard PRIVATE 
    CURL::libcurl
)