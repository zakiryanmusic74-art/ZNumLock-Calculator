#include "Autostart.h"
#include "../core/I18n.h"
#include <windows.h>

namespace Platform {

static const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* kValueName = L"ZNumLockCalculator";

bool Autostart::IsEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD size = sizeof(buf);
    DWORD type = 0;
    LSTATUS st = RegQueryValueExW(hKey, kValueName, nullptr, &type, reinterpret_cast<LPBYTE>(buf), &size);
    RegCloseKey(hKey);
    return st == ERROR_SUCCESS && type == REG_SZ && buf[0] != L'\0';
}

bool Autostart::SetEnabled(bool enable, std::wstring& outError) {
    outError.clear();
    HKEY hKey = nullptr;
    LSTATUS openRes = RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &hKey);
    if (openRes != ERROR_SUCCESS) {
        outError = I18n::Tr(
            L"Windows запретила изменение автозагрузки (возможна блокировка политикой администратора).",
            L"Windows denied modifying autostart (it may be blocked by administrator policy).");
        return false;
    }

    LSTATUS res = ERROR_SUCCESS;
    if (enable) {
        wchar_t exePath[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring cmd = L"\"" + std::wstring(exePath) + L"\"";
        DWORD bytes = static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t));
        res = RegSetValueExW(hKey, kValueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()), bytes);
    } else {
        res = RegDeleteValueW(hKey, kValueName);
        if (res == ERROR_FILE_NOT_FOUND) res = ERROR_SUCCESS;
    }
    RegCloseKey(hKey);

    if (res != ERROR_SUCCESS) {
        outError = I18n::TrS(
            L"Не удалось обновить запись автозагрузки (код ошибки: ",
            L"Failed to update autostart entry (error code: ") + std::to_wstring(res) + L").";
        return false;
    }
    return true;
}

} // namespace Platform
