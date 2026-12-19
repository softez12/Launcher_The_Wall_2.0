#include "updater.h"
#include <windows.h>
#include <winhttp.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

static std::wstring ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], len);
    return w;
}

static bool HttpGetString(const std::string& url, std::string& out) {
    std::wstring wurl = ToWide(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256], path[2048];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;  uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) return false;

    HINTERNET hS = WinHttpOpen(L"NYLauncher/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!hS) return false;

    HINTERNET hC = WinHttpConnect(hS, host, uc.nPort, 0);
    HINTERNET hR = WinHttpOpenRequest(hC, L"GET", path, nullptr, nullptr, nullptr,
        uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);

    bool ok = false;
    if (hR && WinHttpSendRequest(hR, nullptr, 0, nullptr, 0, 0, 0)
        && WinHttpReceiveResponse(hR, nullptr)) {
        DWORD status = 0, sz = sizeof(status);
        WinHttpQueryHeaders(hR, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &status, &sz, nullptr);
        if (status == 200) {
            DWORD avail = 0;
            while (WinHttpQueryDataAvailable(hR, &avail) && avail > 0) {
                std::vector<char> buf(avail);
                DWORD read = 0;
                if (WinHttpReadData(hR, buf.data(), avail, &read))
                    out.append(buf.data(), read);
                else break;
            }
            ok = true;
        }
    }
    if (hR) WinHttpCloseHandle(hR);
    if (hC) WinHttpCloseHandle(hC);
    if (hS) WinHttpCloseHandle(hS);
    return ok;
}

std::string Updater::GetExeDir() {
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string p(path);
    auto pos = p.find_last_of("\\/");
    return pos == std::string::npos ? "." : p.substr(0, pos);
}

std::string Updater::Sha256File(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        return "";
    BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0);
    char buf[8192];
    while (f.read(buf, sizeof(buf)) || f.gcount())
        BCryptHashData(hHash, (PUCHAR)buf, (ULONG)f.gcount(), 0);
    BYTE hash[32];
    BCryptFinishHash(hHash, hash, 32, 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    std::stringstream ss;
    for (int i = 0; i < 32; ++i)
        ss << std::hex << (int)hash[i];
    return ss.str();
}

static std::string JsonGet(const std::string& json, const std::string& key) {
    std::string pat = "\"" + key + "\"";
    auto p = json.find(pat);
    if (p == std::string::npos) return "";
    p = json.find(':', p);
    p = json.find('"', p);
    if (p == std::string::npos) return "";
    auto e = json.find('"', p + 1);
    return json.substr(p + 1, e - p - 1);
}

bool Updater::CheckForUpdate(const std::string& manifestUrl, UpdateInfo& out) {
    std::string json;

    // 1. сначала локальный manifest.json
    std::ifstream lf(GetExeDir() + "\\manifest.json");
    if (lf) {
        std::stringstream ss;
        ss << lf.rdbuf();
        json = ss.str();
    }

    // 2. если есть URL — тянем с сервера (github raw, pastebin и т.д.)
    if (!manifestUrl.empty()) {
        std::string remote;
        if (HttpGetString(manifestUrl, remote) && !remote.empty())
            json = remote;
    }

    if (json.empty()) return false;

    out.version = JsonGet(json, "version");
    out.url     = JsonGet(json, "url");
    out.sha256  = JsonGet(json, "sha256");
    if (out.version.empty()) return false;
    return out.version != GetCurrentVersion();
}

std::string Updater::GetCurrentVersion() {
    std::ifstream f(GetExeDir() + "\\version.txt");
    std::string v;
    std::getline(f, v);
    return v.empty() ? "0.0.0" : v;
}

bool Updater::DownloadWithProgress(const std::string& url,
                                   const std::string& dest,
                                   std::function<void(size_t, size_t)> progress) {
    // локальный путь — просто копируем
    if (url.find("://") == std::string::npos) {
        return CopyFileA(url.c_str(), dest.c_str(), FALSE) != 0;
    }

    std::wstring wurl = ToWide(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256], path[2048];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;  uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) return false;

    HINTERNET hS = WinHttpOpen(L"NYLauncher/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!hS) return false;

    HINTERNET hC = WinHttpConnect(hS, host, uc.nPort, 0);
    HINTERNET hR = WinHttpOpenRequest(hC, L"GET", path, nullptr, nullptr, nullptr,
        uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);

    bool ok = false;
    if (hR && WinHttpSendRequest(hR, nullptr, 0, nullptr, 0, 0, 0)
        && WinHttpReceiveResponse(hR, nullptr)) {

        DWORD status = 0, sz = sizeof(status);
        WinHttpQueryHeaders(hR, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &status, &sz, nullptr);

        DWORD contentLen = 0;
        sz = sizeof(contentLen);
        WinHttpQueryHeaders(hR, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &contentLen, &sz, nullptr);

        if (status == 200) {
            std::ofstream f(dest, std::ios::binary);
            if (f) {
                DWORD avail = 0;
                size_t total = 0;
                while (WinHttpQueryDataAvailable(hR, &avail) && avail > 0) {
                    std::vector<char> buf(avail);
                    DWORD read = 0;
                    if (WinHttpReadData(hR, buf.data(), avail, &read)) {
                        f.write(buf.data(), read);
                        total += read;
                        if (progress) progress(total, contentLen ? contentLen : total);
                    } else break;
                }
                f.close();
                ok = true;
            }
        }
    }
    if (hR) WinHttpCloseHandle(hR);
    if (hC) WinHttpCloseHandle(hC);
    if (hS) WinHttpCloseHandle(hS);
    return ok;
}

bool Updater::DownloadAndVerify(const UpdateInfo& info,
                                const std::string& dest,
                                std::function<void(size_t, size_t)> progress) {
    if (!DownloadWithProgress(info.url, dest, progress)) return false;
    if (info.sha256.empty()) return true;
    std::string h = Sha256File(dest);
    return _stricmp(h.c_str(), info.sha256.c_str()) == 0;
}