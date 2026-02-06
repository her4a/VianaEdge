cmake_minimum_required (VERSION 3.20)

# 1. Project Setup
project ("VianaEdge" VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --------------------------------------------------------
# 2. Find Dependencies (Standard VCPKG Names)
# --------------------------------------------------------
# These names must match what 'vcpkg install' outputs
find_package(nlohmann_json CONFIG REQUIRED)
# --- MANUAL LINKING FIX START (UPDATED) ---
find_path(PAHO_CPP_INCLUDE_DIR mqtt/async_client.h 
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/include"
    NO_DEFAULT_PATH
)

# 1. Find the C++ Wrapper Library
find_library(PAHO_CPP_LIB 
    NAMES paho-mqttpp3 paho-mqttpp3-static
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/lib"
    NO_DEFAULT_PATH
)

# 2. Find the Core C Library (This fixes the link error!)
find_library(PAHO_C_LIB 
    NAMES paho-mqtt3a paho-mqtt3as
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed/x64-windows/lib"
    NO_DEFAULT_PATH
)

if(PAHO_CPP_LIB AND PAHO_CPP_INCLUDE_DIR AND PAHO_C_LIB)
    message(STATUS "Found Paho C++: ${PAHO_CPP_LIB}")
    message(STATUS "Found Paho C:   ${PAHO_C_LIB}")
    
    add_library(paho-mqttpp3::paho-mqttpp3 UNKNOWN IMPORTED)
    set_target_properties(paho-mqttpp3::paho-mqttpp3 PROPERTIES
        IMPORTED_LOCATION "${PAHO_CPP_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${PAHO_CPP_INCLUDE_DIR}"
        # Crucial Step: Force it to link the C library too
        INTERFACE_LINK_LIBRARIES "${PAHO_C_LIB}" 
    )
else()
    message(FATAL_ERROR "Could not find Paho libraries manually.")
endif()
# --- MANUAL LINKING FIX END ---
# --- MANUAL LINKING FIX FOR SQLITE3 ---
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
    # Create the 'sqlite3' target manually so the rest of the code works
    add_library(sqlite3 UNKNOWN IMPORTED)
    set_target_properties(sqlite3 PROPERTIES
        IMPORTED_LOCATION "${SQLITE3_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${SQLITE3_INCLUDE_DIR}"
    )
else()
    message(FATAL_ERROR "Could not find sqlite3.lib manually.")
endif()
# --- END FIX ---      # Standardized name
find_package(CURL CONFIG REQUIRED)

# --------------------------------------------------------
# 3. Target 1: The Main Agent (Brain)
# --------------------------------------------------------
add_executable(VianaAgent 
    src/Agent/main.cpp
    src/Infrastructure/LocalDatabase/SqliteStore.cpp
    src/Infrastructure/LocalDatabase/SqliteStore.h
    src/Infrastructure/Network/PahoMqttClient.cpp
    src/Infrastructure/Network/PahoMqttClient.h
    src/Infrastructure/Windows/WmiHardwareId.cpp
    src/Infrastructure/Windows/WmiHardwareId.h
    src/Infrastructure/System/OtaUpdater.cpp
    src/Infrastructure/System/OtaUpdater.h
    src/Agent/AgentWorker.cpp
    src/Agent/AgentWorker.h
    # Note: Adding headers here helps them show up in IDE project trees
)


# Best Practice: Include from 'src' root to avoid naming collisions
target_include_directories(VianaAgent PRIVATE src)

# Link Libraries
target_link_libraries(VianaAgent PRIVATE
    nlohmann_json::nlohmann_json
    paho-mqttpp3::paho-mqttpp3
    sqlite3                      # <--- CHANGED THIS (Removed "::sqlite3")
    CURL::libcurl
)

# --------------------------------------------------------
# 4. Target 2: The Guard (Watchdog)
# --------------------------------------------------------
add_executable(VianaGuard 
    src/Guard/ServiceMain.cpp
    src/Guard/RescueClient.cpp
    src/Guard/RescueClient.h
)

target_include_directories(VianaGuard PRIVATE src)

# The Guard is lightweight; it likely only needs CURL (to check internet) 
# or maybe nothing if it just checks Windows processes.
target_link_libraries(VianaGuard PRIVATE 
    CURL::libcurl
)