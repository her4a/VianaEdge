# VianaEdge

VianaEdge is a Windows-focused edge agent platform for the Viana IoT/enterprise ecosystem. It includes:

- `VianaAgent`: the main agent process that handles telemetry, MQTT communication, persistence, and system monitoring.
- `VianaGuard`: a watchdog Windows service that monitors and restarts the agent.
- A Windows Installer defined in `VianaEdge/Installer/Product.wxs` that installs the guard service and application components.

## Project Structure

Top-level repository layout:

- `VianaEdge/` - main application source tree and installer definitions
- `vcpkg/` - embedded Vcpkg instance used for dependency management
- `.git/` - repository metadata for GitHub upload

Inside `VianaEdge/`:

- `CMakeLists.txt` - project build definitions
- `CMakePresets.json` - configured build presets for Windows Debug/Release and x86/x64
- `vcpkg.json` - dependency manifest for `curl`, `nlohmann-json`, `paho-mqttpp3`, and `sqlite3`
- `Installer/Product.wxs` - WiX installer project for the Windows service
- `src/` - C++ source and headers for both `VianaAgent` and `VianaGuard`

## Key Dependencies

- CMake 3.20+
- Microsoft Visual Studio / MSVC toolchain (Windows)
- Vcpkg with `x64-windows` and/or `x86-windows` triplet support
- WiX Toolset for building the installer

## Build Instructions

1. Open a developer prompt for Visual Studio on Windows.
2. From the repository root, configure the build using CMake presets.

Example for x64 Release:

```powershell
cd c:\Users\Tahira\Documents\meldCX\VianaEdge\VianaEdge
cmake --preset x64-release
cmake --build --preset x64-release
```

3. The build artifacts are emitted into `out/build/x64-release` by default.

## Installer

The WiX installer is defined in `VianaEdge/Installer/Product.wxs` and installs `VianaGuard.exe` as a Windows service under `Program Files\VianaEdge`.

To build the installer, first build the project, then use WiX tools such as `candle.exe` and `light.exe` or integrate with your existing MSBuild/wix workflow.

## Notes for GitHub Upload

- This README belongs at the repository root for clear GitHub presentation.
- Keep `.gitignore` and project metadata alongside this document.
- Ensure the `VianaEdge/` source tree and `vcpkg/` dependency manifest remain committed.

## Resume-Friendly Summary

This repository demonstrates:

- C++ cross-component application design with separate agent and service watchdog binaries
- Windows-native build automation using CMake and Vcpkg
- Installer packaging with WiX and Windows service configuration
- Integration of MQTT, HTTP, JSON, and SQLite libraries in a production-style build

