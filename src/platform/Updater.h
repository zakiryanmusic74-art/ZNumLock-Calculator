#pragma once

#include <string>
#include <functional>
#include <windows.h>

namespace Platform {

struct UpdateInfo {
    bool success = false;
    bool updateAvailable = false;
    std::wstring currentVersion;
    std::wstring latestVersion;
    std::wstring tagName;
    std::wstring releaseUrl;
    std::wstring releaseNotes;
    std::wstring assetName;
    std::wstring downloadUrl;
    std::wstring expectedSha256;
    size_t assetSize = 0;
    std::wstring errorMessage;
};

namespace Updater {

int CompareVersions(const std::wstring& a, const std::wstring& b);
std::wstring NormalizeVersion(const std::wstring& tag);
bool ShouldCheckDaily(int64_t lastCheckUnix);
int64_t CurrentUnixSeconds();

UpdateInfo CheckLatest();
bool IsInstallDirWritable();
bool DownloadFile(const std::wstring& url, const std::wstring& destPath,
                  std::function<void(int percent)> onProgress,
                  std::wstring& outError);
bool ComputeFileSha256(const std::wstring& filePath, std::wstring& outHex);
bool DownloadAndLaunchUpdate(const UpdateInfo& info,
                             std::function<void(const std::wstring& status, int percent)> onProgress,
                             std::wstring& outError);

} // namespace Updater

} // namespace Platform
