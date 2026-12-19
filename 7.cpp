#pragma once
#include <string>
#include <functional>

struct UpdateInfo {
    std::string version;
    std::string url;
    std::string sha256;
};

class Updater {
public:
    static bool CheckForUpdate(const std::string& manifestUrl, UpdateInfo& out);
    static bool DownloadWithProgress(const std::string& url,
                                     const std::string& dest,
                                     std::function<void(size_t, size_t)> progress);
    static bool DownloadAndVerify(const UpdateInfo& info,
                                  const std::string& dest,
                                  std::function<void(size_t, size_t)> progress);
    static std::string Sha256File(const std::string& path);
    static std::string GetCurrentVersion();
    static std::string GetExeDir();
};