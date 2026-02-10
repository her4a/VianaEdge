#include "WinInetClient.h"
#include <windows.h>
#include <wininet.h>
#include <iostream>

#pragma comment(lib, "wininet")

namespace VianaEdge::Infrastructure {

    std::string WinInetClient::Get(const std::string& url) {
        std::string response = "";
        HINTERNET hInternet = InternetOpenA("VianaGuard/1.0", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        
        if (hInternet) {
            HINTERNET hConnect = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, INTERNET_FLAG_RELOAD, 0);
            if (hConnect) {
                char buffer[4096];
                DWORD bytesRead;
                while (InternetReadFile(hConnect, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
                    response.append(buffer, bytesRead);
                }
                InternetCloseHandle(hConnect);
            }
            InternetCloseHandle(hInternet);
        }
        return response;
    }
}