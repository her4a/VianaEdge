#include "CurlClient.h"
#include <iostream>
#include <cstdio>
#include <curl/curl.h>

namespace VianaEdge::Infrastructure {

    static size_t WriteData(void* ptr, size_t size, size_t nmemb, FILE* stream) {
        return fwrite(ptr, size, nmemb, stream);
    }

    bool CurlClient::DownloadFile(const std::string& url, const std::string& destPath) {
        CURL* curl = curl_easy_init();
        if (!curl) return false;

        FILE* fp = nullptr;
        errno_t err = fopen_s(&fp, destPath.c_str(), "wb");
        
        if (err != 0 || !fp) {
            std::cerr << "[CURL] Failed to open file: " << destPath << std::endl;
            curl_easy_cleanup(curl);
            return false;
        }

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);

        CURLcode res = curl_easy_perform(curl);
        
        curl_easy_cleanup(curl);
        fclose(fp);

        if (res != CURLE_OK) {
            std::cerr << "[CURL] Error: " << curl_easy_strerror(res) << std::endl;
            remove(destPath.c_str());
            return false;
        }

        return true;
    }
}