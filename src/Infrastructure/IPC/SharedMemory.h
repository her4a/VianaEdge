#pragma once
#include <windows.h>
#include <string>

class SharedMemory {
private:
    HANDLE hMapFile;
    long* pBuffer;
    bool isCreator;

public:
    // "create=true" for Agent (Owner), "create=false" for Guard (Reader)
    SharedMemory(const std::string& name, bool create) : hMapFile(NULL), pBuffer(nullptr), isCreator(create) {
        if (create) {
            // Create 256 bytes of memory named "Local\VianaHeartbeat"
            hMapFile = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 256, name.c_str());
        } else {
            // Open existing memory
            hMapFile = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, name.c_str());
        }

        if (hMapFile) {
            pBuffer = (long*)MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 256);
        }
    }

    ~SharedMemory() {
        if (pBuffer) UnmapViewOfFile(pBuffer);
        if (hMapFile) CloseHandle(hMapFile);
    }

    // Agent calls this to say "I'm alive"
    void WriteHeartbeat() {
        if (pBuffer) *pBuffer = (long)GetTickCount64();
    }

    // Guard calls this to check "Is he alive?"
    bool IsStale(long timeoutMs) {
        if (!pBuffer) return true; // Can't read? Assume dead.
        long now = (long)GetTickCount64();
        return (now - *pBuffer) > timeoutMs;
    }
    
    bool IsValid() const { return pBuffer != nullptr; }
};