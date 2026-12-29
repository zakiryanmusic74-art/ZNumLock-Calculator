#include "Updater.h"
#include "../core/AppVersion.h"
#include "../core/I18n.h"
#include <winhttp.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <algorithm>
#include <chrono>
#include <cwctype>
#include <fstream>
#include <sstream>
#include <vector>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")

namespace Platform {
namespace Updater {

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring GetAppDir() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring s = path;
    size_t pos = s.rfind(L'\\');
    return (pos != std::wstring::npos) ? s.substr(0, pos) : L".";
}

std::wstring NormalizeVersion(const std::wstring& tag) {
    size_t i = 0;
    while (i < tag.size() && (tag[i] == L' ' || tag[i] == L'\t' || tag[i] == L'v' || tag[i] == L'V')) {
        i++;
    }
    std::wstring out;
    while (i < tag.size() && (iswdigit(tag[i]) || tag[i] == L'.')) {
        out += tag[i++];
    }
    return out;
}

int CompareVersions(const std::wstring& a, const std::wstring& b) {
    auto split = [](const std::wstring& v) {
        std::vector<int> parts;
        std::wstring norm = NormalizeVersion(v);
        std::wstringstream ss(norm);
        std::wstring tok;
        while (std::getline(ss, tok, L'.')) {
            if (!tok.empty()) {
                try { parts.push_back(std::stoi(tok)); }
                catch (...) { parts.push_back(0); }
            }
        }
        while (parts.size() < 3) parts.push_back(0);
        return parts;
    };
    auto pa = split(a);
    auto pb = split(b);
    size_t n = (std::max)(pa.size(), pb.size());
    for (size_t i = 0; i < n; ++i) {
        int va = (i < pa.size()) ? pa[i] : 0;
        int vb = (i < pb.size()) ? pb[i] : 0;
        if (va < vb) return -1;
        if (va > vb) return 1;
    }
    return 0;
}

int64_t CurrentUnixSeconds() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
}

bool ShouldCheckDaily(int64_t lastCheckUnix) {
    constexpr int64_t kDaySec = 86400;
    int64_t now = CurrentUnixSeconds();
    return lastCheckUnix <= 0 || (now - lastCheckUnix) >= kDaySec;
}

static bool ReadJsonStringAt(const std::string& json, size_t startQuote, std::string& out, size_t& outEnd) {
    if (startQuote >= json.size() || json[startQuote] != '"') return false;
    out.clear();
    size_t i = startQuote + 1;
    while (i < json.size()) {
        char c = json[i++];
        if (c == '\\' && i < json.size()) {
            char esc = json[i++];
            switch (esc) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u':
                    if (i + 4 <= json.size()) {
                        unsigned int cp = 0;
                        try { cp = std::stoul(json.substr(i, 4), nullptr, 16); } catch (...) { cp = '?'; }
                        i += 4;
                        if (cp < 0x80) {
                            out += static_cast<char>(cp);
                        } else if (cp < 0x800) {
                            out += static_cast<char>(0xC0 | (cp >> 6));
                            out += static_cast<char>(0x80 | (cp & 0x3F));
                        } else {
                            out += static_cast<char>(0xE0 | (cp >> 12));
                            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                            out += static_cast<char>(0x80 | (cp & 0x3F));
                        }
                    }
                    break;
                default: out += esc; break;
            }
        } else if (c == '"') {
            outEnd = i;
            return true;
        } else {
            out += c;
        }
    }
    return false;
}

static bool ExtractJsonFieldString(const std::string& json, const std::string& key, std::string& outVal, size_t searchFrom = 0) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, searchFrom);
    if (pos == std::string::npos) return false;
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.size() || json[pos] != ':') return false;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.size() || json[pos] != '"') return false;
    size_t endPos = 0;
    return ReadJsonStringAt(json, pos, outVal, endPos);
}

static bool ExtractJsonFieldSize(const std::string& json, const std::string& key, size_t& outVal, size_t searchFrom = 0) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, searchFrom);
    if (pos == std::string::npos) return false;
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.size() || json[pos] != ':') return false;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    size_t end = pos;
    while (end < json.size() && isdigit(static_cast<unsigned char>(json[end]))) end++;
    if (end <= pos) return false;
    try {
        outVal = static_cast<size_t>(std::stoull(json.substr(pos, end - pos)));
        return true;
    } catch (...) {
        return false;
    }
}

static bool ParseReleaseJson(const std::string& json, UpdateInfo& info) {
    std::string tag, htmlUrl, body;
    if (!ExtractJsonFieldString(json, "tag_name", tag)) return false;
    ExtractJsonFieldString(json, "html_url", htmlUrl);
    ExtractJsonFieldString(json, "body", body);

    info.tagName = Utf8ToWide(tag);
    info.latestVersion = NormalizeVersion(info.tagName);
    info.releaseUrl = htmlUrl.empty() ? APP_RELEASES_URL : Utf8ToWide(htmlUrl);
    info.releaseNotes = Utf8ToWide(body);

    size_t assetsPos = json.find("\"assets\"");
    if (assetsPos != std::string::npos) {
        size_t arrStart = json.find('[', assetsPos);
        if (arrStart != std::string::npos) {
            size_t scan = arrStart + 1;
            bool haveZip = false;
            while (scan < json.size()) {
                size_t objStart = json.find('{', scan);
                size_t arrEnd = json.find(']', scan);
                if (objStart == std::string::npos || (arrEnd != std::string::npos && arrEnd < objStart)) break;
                int depth = 0;
                size_t objEnd = objStart;
                bool inStr = false;
                while (objEnd < json.size()) {
                    char c = json[objEnd++];
                    if (inStr) {
                        if (c == '\\' && objEnd < json.size()) objEnd++;
                        else if (c == '"') inStr = false;
                    } else {
                        if (c == '"') inStr = true;
                        else if (c == '{') depth++;
                        else if (c == '}') {
                            depth--;
                            if (depth == 0) break;
                        }
                    }
                }
                if (objEnd <= objStart) break;
                std::string obj = json.substr(objStart, objEnd - objStart);
                std::string name, dlUrl, digest;
                size_t sz = 0;
                ExtractJsonFieldString(obj, "name", name);
                ExtractJsonFieldString(obj, "browser_download_url", dlUrl);
                ExtractJsonFieldString(obj, "digest", digest);
                ExtractJsonFieldSize(obj, "size", sz);

                std::string lowerName = name;
                std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(),
                               [](unsigned char ch) { return static_cast<char>(tolower(ch)); });
                if (lowerName.size() >= 4 && lowerName.substr(lowerName.size() - 4) == ".zip" && !dlUrl.empty()) {
                    bool isPortable = (lowerName.find("portable") != std::string::npos);
                    if (!haveZip || isPortable) {
                        info.assetName = Utf8ToWide(name);
                        info.downloadUrl = Utf8ToWide(dlUrl);
                        info.assetSize = sz;
                        if (digest.rfind("sha256:", 0) == 0) {
                            info.expectedSha256 = Utf8ToWide(digest.substr(7));
                        } else {
                            info.expectedSha256.clear();
                        }
                        haveZip = true;
                        if (isPortable) break;
                    }
                }
                scan = objEnd;
            }
        }
    }
    return !info.latestVersion.empty();
}

static bool HttpGetBytes(const std::wstring& url, const wchar_t* acceptHeader,
                         DWORD timeoutMs,
                         std::function<void(const char*, DWORD, DWORD64, DWORD64)> onChunk,
                         DWORD& outStatus,
                         std::wstring& outError) {
    outStatus = 0;
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[2048] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = _countof(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = _countof(path);
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &uc)) {
        outError = I18n::Tr(L"Некорректный адрес загрузки.", L"Invalid download URL.");
        return false;
    }

    std::wstring ua = std::wstring(L"ZNumLockCalc/") + APP_VERSION_STR;
    HINTERNET hSession = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        outError = I18n::Tr(L"Не удалось инициализировать WinHTTP.", L"Failed to initialize WinHTTP.");
        return false;
    }
    WinHttpSetTimeouts(hSession, timeoutMs, timeoutMs, timeoutMs, timeoutMs * 3);

    HINTERNET hConnect = WinHttpConnect(hSession, host, uc.nPort, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        outError = I18n::Tr(L"Нет подключения к GitHub.", L"Cannot connect to GitHub.");
        return false;
    }

    DWORD reqFlags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    const wchar_t* acceptTypes[] = { acceptHeader, nullptr };
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path, nullptr,
                                            WINHTTP_NO_REFERER, acceptTypes, reqFlags);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        outError = I18n::Tr(L"Не удалось создать HTTPS-запрос.", L"Failed to create HTTPS request.");
        return false;
    }

    bool ok = false;
    if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(hRequest, nullptr)) {
        DWORD sz = sizeof(outStatus);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &outStatus, &sz, WINHTTP_NO_HEADER_INDEX);
        if (outStatus == 200) {
            DWORD64 totalLen = 0;
            wchar_t clBuf[64] = {};
            DWORD clSz = sizeof(clBuf);
            if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_CONTENT_LENGTH,
                                    WINHTTP_HEADER_NAME_BY_INDEX, clBuf, &clSz, WINHTTP_NO_HEADER_INDEX)) {
                try { totalLen = std::stoull(clBuf); } catch (...) { totalLen = 0; }
            }
            DWORD64 downloaded = 0;
            DWORD avail = 0;
            ok = true;
            while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                std::string chunk(avail, 0);
                DWORD read = 0;
                if (WinHttpReadData(hRequest, &chunk[0], avail, &read) && read > 0) {
                    downloaded += read;
                    onChunk(chunk.data(), read, downloaded, totalLen);
                } else {
                    break;
                }
            }
        } else if (outStatus == 403 || outStatus == 429) {
            outError = I18n::Tr(L"Превышен лимит запросов к GitHub API. Попробуйте позже.",
                                L"GitHub API rate limit reached. Please try again later.");
        } else {
            outError = I18n::TrS(L"Сервер GitHub вернул код ", L"GitHub returned HTTP ") + std::to_wstring(outStatus) + L".";
        }
    } else {
        outError = I18n::Tr(L"Не удалось подключиться к GitHub (нет интернета или прокси).",
                            L"Failed to connect to GitHub (offline or proxy issue).");
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return ok;
}

UpdateInfo CheckLatest() {
    UpdateInfo info;
    info.currentVersion = APP_VERSION_STR;
    info.releaseUrl = APP_RELEASES_URL;

    std::wstring apiUrl = std::wstring(L"https://api.github.com/repos/") +
                          APP_GITHUB_OWNER + L"/" + APP_GITHUB_REPO + L"/releases/latest";

    std::string body;
    DWORD status = 0;
    std::wstring err;
    if (!HttpGetBytes(apiUrl, L"application/vnd.github+json", 4000,
                      [&](const char* data, DWORD len, DWORD64, DWORD64) { body.append(data, len); },
                      status, err)) {
        info.errorMessage = err;
        return info;
    }

    if (!ParseReleaseJson(body, info)) {
        info.errorMessage = I18n::Tr(L"Не удалось разобрать ответ GitHub.",
                                     L"Failed to parse GitHub release response.");
        return info;
    }

    info.success = true;
    info.updateAvailable = CompareVersions(info.currentVersion, info.latestVersion) < 0;
    return info;
}

bool IsInstallDirWritable() {
    std::wstring dir = GetAppDir();
    std::wstring probe = dir + L"\\.znumlock_write_test.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

bool DownloadFile(const std::wstring& url, const std::wstring& destPath,
                  std::function<void(int percent)> onProgress,
                  std::wstring& outError) {
    HANDLE hFile = CreateFileW(destPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        outError = I18n::Tr(L"Не удалось создать временный файл обновления.",
                            L"Failed to create temporary update file.");
        return false;
    }

    DWORD status = 0;
    bool writeOk = true;
    bool httpOk = HttpGetBytes(url, L"application/octet-stream", 10000,
        [&](const char* data, DWORD len, DWORD64 done, DWORD64 total) {
            if (!writeOk) return;
            DWORD written = 0;
            if (!WriteFile(hFile, data, len, &written, nullptr) || written != len) {
                writeOk = false;
                return;
            }
            if (onProgress && total > 0) {
                int pct = static_cast<int>((done * 100) / total);
                onProgress(std::clamp(pct, 0, 100));
            }
        },
        status, outError);

    CloseHandle(hFile);
    if (!httpOk || !writeOk) {
        DeleteFileW(destPath.c_str());
        if (httpOk && !writeOk) {
            outError = I18n::Tr(L"Ошибка записи временного файла.", L"Failed writing temporary file.");
        }
        return false;
    }
    return true;
}

bool ComputeFileSha256(const std::wstring& filePath, std::wstring& outHex) {
    outHex.clear();
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return false;
    if (BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0) != 0) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return false;
    }

    HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return false;
    }

    BYTE buf[16384];
    DWORD read = 0;
    bool ok = true;
    while (ReadFile(hFile, buf, sizeof(buf), &read, nullptr) && read > 0) {
        if (BCryptHashData(hHash, buf, read, 0) != 0) {
            ok = false;
            break;
        }
    }
    CloseHandle(hFile);

    BYTE digest[32] = {};
    if (ok && BCryptFinishHash(hHash, digest, sizeof(digest), 0) == 0) {
        static const wchar_t* hex = L"0123456789abcdef";
        outHex.reserve(64);
        for (BYTE b : digest) {
            outHex += hex[(b >> 4) & 0x0F];
            outHex += hex[b & 0x0F];
        }
    } else {
        ok = false;
    }

    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return ok;
}

static bool RunHiddenWait(const std::wstring& cmdLine, DWORD timeoutMs) {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    std::wstring mutCmd = cmdLine;
    if (!CreateProcessW(nullptr, &mutCmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    DWORD waitRes = WaitForSingleObject(pi.hProcess, timeoutMs);
    DWORD exitCode = 1;
    if (waitRes == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return waitRes == WAIT_OBJECT_0 && exitCode == 0;
}

bool DownloadAndLaunchUpdate(const UpdateInfo& info,
                             std::function<void(const std::wstring& status, int percent)> onProgress,
                             std::wstring& outError) {
    if (info.downloadUrl.empty()) {
        outError = I18n::Tr(L"В релизе не найден .zip архив.", L"No .zip archive found in release.");
        return false;
    }
    if (!IsInstallDirWritable()) {
        outError = I18n::Tr(
            L"Нет прав на запись в папку программы (например, Program Files). Скачайте архив вручную с GitHub.",
            L"No write permission to the program folder (e.g. Program Files). Please download the update manually from GitHub.");
        return false;
    }

    wchar_t tempRoot[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tempRoot);
    std::wstring workDir = std::wstring(tempRoot) + L"ZNumLockUpdate";
    std::wstring extractDir = workDir + L"\\extracted";
    std::wstring zipPath = workDir + L"\\update.zip";
    std::wstring scriptPath = workDir + L"\\apply_update.cmd";

    // Clean stale update dir if present
    RunHiddenWait(L"cmd.exe /c rmdir /s /q \"" + workDir + L"\"", 5000);
    CreateDirectoryW(workDir.c_str(), nullptr);
    CreateDirectoryW(extractDir.c_str(), nullptr);

    if (onProgress) onProgress(I18n::Tr(L"Скачивание обновления...", L"Downloading update..."), 0);
    if (!DownloadFile(info.downloadUrl, zipPath,
                      [&](int pct) {
                          if (onProgress) onProgress(I18n::Tr(L"Скачивание обновления...", L"Downloading update..."), pct);
                      },
                      outError)) {
        return false;
    }

    if (!info.expectedSha256.empty()) {
        if (onProgress) onProgress(I18n::Tr(L"Проверка контрольной суммы SHA-256...", L"Verifying SHA-256 checksum..."), 100);
        std::wstring actual;
        if (!ComputeFileSha256(zipPath, actual)) {
            outError = I18n::Tr(L"Не удалось проверить SHA-256 архива.", L"Failed to compute archive SHA-256.");
            return false;
        }
        std::wstring expLower = info.expectedSha256;
        std::transform(expLower.begin(), expLower.end(), expLower.begin(), ::towlower);
        if (actual != expLower) {
            DeleteFileW(zipPath.c_str());
            outError = I18n::Tr(L"Контрольная сумма SHA-256 не совпала. Обновление отменено.",
                                L"SHA-256 checksum mismatch. Update aborted.");
            return false;
        }
    }

    if (onProgress) onProgress(I18n::Tr(L"Распаковка архива...", L"Extracting archive..."), 100);
    bool extracted = RunHiddenWait(L"tar.exe -xf \"" + zipPath + L"\" -C \"" + extractDir + L"\"", 25000);
    if (!extracted) {
        std::wstring psCmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \"Expand-Archive -LiteralPath '" +
                             zipPath + L"' -DestinationPath '" + extractDir + L"' -Force\"";
        extracted = RunHiddenWait(psCmd, 45000);
    }
    if (!extracted || GetFileAttributesW((extractDir + L"\\ZNumLockCalc.exe").c_str()) == INVALID_FILE_ATTRIBUTES) {
        outError = I18n::Tr(L"Не удалось распаковать архив обновления.", L"Failed to extract update archive.");
        return false;
    }

    std::wstring appDir = GetAppDir();
    std::wstring exePath = appDir + L"\\ZNumLockCalc.exe";
    std::wstring logPath = workDir + L"\\update.log";

    // Avoid tasklist/find pipes (which can hang or be shadowed) and never combine
    // CREATE_NO_WINDOW with DETACHED_PROCESS (Win32 ignores CREATE_NO_WINDOW in that case).
    // Instead, retry copy /Y until the old process exits and releases the exe lock.
    std::wstringstream ss;
    ss << L"@echo off\r\n"
       << L"setlocal EnableExtensions\r\n"
       << L"chcp 65001 >nul\r\n"
       << L"set \"SRC=" << extractDir << L"\"\r\n"
       << L"set \"DST=" << appDir << L"\"\r\n"
       << L"set \"WORK=" << workDir << L"\"\r\n"
       << L"set \"LOG=" << logPath << L"\"\r\n"
       << L"echo [ZNumLock Update] Starting... > \"%LOG%\"\r\n"
       << L"set /a TRIES=0\r\n"
       << L":waitcopy\r\n"
       << L"set /a TRIES+=1\r\n"
       << L"copy /Y \"%SRC%\\ZNumLockCalc.exe\" \"%DST%\\ZNumLockCalc.exe\" >nul 2>>\"%LOG%\"\r\n"
       << L"if errorlevel 1 (\r\n"
       << L"  if %TRIES% GEQ 40 (\r\n"
       << L"    echo [ZNumLock Update] Timed out waiting for exe unlock. >> \"%LOG%\"\r\n"
       << L"    goto relaunch\r\n"
       << L"  )\r\n"
       << L"  ping -n 2 127.0.0.1 >nul\r\n"
       << L"  goto waitcopy\r\n"
       << L")\r\n"
       << L"echo [ZNumLock Update] Exe replaced after %TRIES% attempt(s). >> \"%LOG%\"\r\n"
       << L"if exist \"%SRC%\\README.txt\" copy /Y \"%SRC%\\README.txt\" \"%DST%\\README.txt\" >nul 2>>\"%LOG%\"\r\n"
       << L"if exist \"%SRC%\\Functions\" (\r\n"
       << L"  if not exist \"%DST%\\Functions\" mkdir \"%DST%\\Functions\"\r\n"
       << L"  for %%F in (\"%SRC%\\Functions\\*.udf\") do (\r\n"
       << L"    if /I not \"%%~nxF\"==\"Пользовательские.udf\" copy /Y \"%%F\" \"%DST%\\Functions\\%%~nxF\" >nul 2>>\"%LOG%\"\r\n"
       << L"  )\r\n"
       << L")\r\n"
       << L"if exist \"%SRC%\\Обложки\" (\r\n"
       << L"  xcopy /E /I /Y \"%SRC%\\Обложки\" \"%DST%\\Обложки\" >nul 2>>\"%LOG%\"\r\n"
       << L")\r\n"
       << L":relaunch\r\n"
       << L"echo [ZNumLock Update] Relaunching exe... >> \"%LOG%\"\r\n"
       << L"start \"\" /D \"%DST%\" \"" << exePath << L"\"\r\n"
       << L"rd /s /q \"%SRC%\" >nul 2>nul\r\n"
       << L"del /f /q \"%WORK%\\update.zip\" >nul 2>nul\r\n"
       << L"exit /b 0\r\n";

    std::string scriptUtf8 = WideToUtf8(ss.str());
    HANDLE hScript = CreateFileW(scriptPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hScript == INVALID_HANDLE_VALUE) {
        outError = I18n::Tr(L"Не удалось создать скрипт обновления.", L"Failed to create update script.");
        return false;
    }
    DWORD written = 0;
    WriteFile(hScript, scriptUtf8.data(), static_cast<DWORD>(scriptUtf8.size()), &written, nullptr);
    CloseHandle(hScript);

    if (onProgress) onProgress(I18n::Tr(L"Перезапуск программы...", L"Restarting application..."), 100);

    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::wstring launchCmd = L"cmd.exe /c \"" + scriptPath + L"\"";
    if (!CreateProcessW(nullptr, &launchCmd[0], nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &si, &pi)) {
        outError = I18n::Tr(L"Не удалось запустить скрипт обновления.", L"Failed to launch update script.");
        return false;
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

} // namespace Updater
} // namespace Platform
