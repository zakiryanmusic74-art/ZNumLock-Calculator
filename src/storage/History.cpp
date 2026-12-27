#include "History.h"
#include "../core/I18n.h"
#include <fstream>
#include <sstream>
#include <windows.h>
#include <iomanip>

namespace Storage {

History::History() = default;

static std::wstring GetCurrentTimeString() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[32];
    swprintf_s(buf, L"%02d.%02d.%04d %02d:%02d:%02d", 
               st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

std::wstring History::GetDefaultHistoryPath() {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring s = path;
    size_t pos = s.rfind(L'\\');
    if (pos != std::wstring::npos) {
        return s.substr(0, pos) + L"\\history.txt";
    }
    return L"history.txt";
}

void History::Add(const std::wstring& expr, const std::wstring& res) {
    if (expr.empty()) return;
    
    // Don't add duplicate if last expression is the same
    if (!m_items.empty() && m_items.back().expression == expr) {
        m_items.back().result = res;
        m_items.back().timestamp = GetCurrentTimeString();
        m_navIndex = -1;
        return;
    }

    HistoryItem item;
    item.expression = expr;
    item.result = res;
    item.timestamp = GetCurrentTimeString();

    m_items.push_back(item);
    if (m_items.size() > MAX_ITEMS) {
        m_items.erase(m_items.begin());
    }
    m_navIndex = -1;
}

void History::SetComment(size_t index, const std::wstring& comment) {
    if (index < m_items.size()) {
        m_items[index].comment = comment;
    }
}

void History::Clear() {
    m_items.clear();
    m_navIndex = -1;
}

void History::ResetNavigation() {
    m_navIndex = -1;
}

bool History::NavigateUp(std::wstring& outExpr) {
    if (m_items.empty()) return false;
    if (m_navIndex == -1) {
        m_navIndex = static_cast<int>(m_items.size()) - 1;
    } else if (m_navIndex > 0) {
        m_navIndex--;
    }
    outExpr = m_items[m_navIndex].expression;
    return true;
}

bool History::NavigateDown(std::wstring& outExpr) {
    if (m_items.empty() || m_navIndex == -1) return false;
    if (m_navIndex < static_cast<int>(m_items.size()) - 1) {
        m_navIndex++;
        outExpr = m_items[m_navIndex].expression;
        return true;
    } else {
        m_navIndex = -1;
        outExpr = L"";
        return true;
    }
}

bool History::Load(const std::wstring& filePath) {
    std::wifstream wifs(filePath);
    if (!wifs.is_open()) return false;

    m_items.clear();
    std::wstring line;
    while (std::getline(wifs, line)) {
        if (line.empty()) continue;
        size_t sep1 = line.find(L'\t');
        if (sep1 == std::wstring::npos) continue;
        size_t sep2 = line.find(L'\t', sep1 + 1);

        HistoryItem item;
        item.timestamp = line.substr(0, sep1);
        if (sep2 != std::wstring::npos) {
            item.expression = line.substr(sep1 + 1, sep2 - sep1 - 1);
            size_t sep3 = line.find(L'\t', sep2 + 1);
            if (sep3 != std::wstring::npos) {
                item.result = line.substr(sep2 + 1, sep3 - sep2 - 1);
                item.comment = line.substr(sep3 + 1);
            } else {
                item.result = line.substr(sep2 + 1);
            }
        } else {
            item.expression = line.substr(sep1 + 1);
        }
        m_items.push_back(item);
    }
    m_navIndex = -1;
    return true;
}

bool History::Save(const std::wstring& filePath) {
    std::wofstream wofs(filePath);
    if (!wofs.is_open()) return false;

    for (const auto& item : m_items) {
        wofs << item.timestamp << L"\t" << item.expression << L"\t" << item.result;
        if (!item.comment.empty()) {
            wofs << L"\t" << item.comment;
        }
        wofs << L"\n";
    }
    return true;
}

bool History::ExportToFile(const std::wstring& filePath) const {
    HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    // UTF-8 BOM
    unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    DWORD written = 0;
    WriteFile(hFile, bom, 3, &written, nullptr);

    std::wstring header = I18n::TrS(
        L"=== История вычислений ZNumLock Calculator ===\r\nДата экспорта: ",
        L"=== ZNumLock Calculator History ===\r\nExport date: ") + GetCurrentTimeString() +
        I18n::TrS(L"\r\nВсего записей: ", L"\r\nTotal entries: ") + std::to_wstring(m_items.size()) +
        L"\r\n==============================================\r\n\r\n";

    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, header.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (utf8Len > 0) {
        std::string utf8Str(utf8Len - 1, 0);
        WideCharToMultiByte(CP_UTF8, 0, header.c_str(), -1, &utf8Str[0], utf8Len - 1, nullptr, nullptr);
        WriteFile(hFile, utf8Str.data(), (DWORD)utf8Str.size(), &written, nullptr);
    }

    for (const auto& item : m_items) {
        std::wstring line = L"[" + item.timestamp + L"]  " + item.expression + L"  =  " + item.result;
        if (!item.comment.empty()) line += L"  // " + item.comment;
        line += L"\r\n";
        utf8Len = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, nullptr, 0, nullptr, nullptr);
        if (utf8Len > 0) {
            std::string utf8Str(utf8Len - 1, 0);
            WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, &utf8Str[0], utf8Len - 1, nullptr, nullptr);
            WriteFile(hFile, utf8Str.data(), (DWORD)utf8Str.size(), &written, nullptr);
        }
    }

    CloseHandle(hFile);
    return true;
}

bool History::ExportToCsv(const std::wstring& filePath) const {
    HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    DWORD written = 0;
    WriteFile(hFile, bom, 3, &written, nullptr);

    auto writeUtf8 = [&](const std::wstring& ws) {
        int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
        if (len > 1) {
            std::string s(len - 1, 0);
            WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &s[0], len - 1, nullptr, nullptr);
            WriteFile(hFile, s.data(), (DWORD)s.size(), &written, nullptr);
        }
    };

    auto escCsv = [](const std::wstring& field) {
        std::wstring res = L"\"";
        for (wchar_t c : field) {
            if (c == L'"') res += L"\"\"";
            else res += c;
        }
        res += L"\"";
        return res;
    };

    writeUtf8(I18n::Tr(L"Дата;Выражение;Результат;Комментарий\r\n", L"Date;Expression;Result;Comment\r\n"));
    for (const auto& item : m_items) {
        writeUtf8(escCsv(item.timestamp) + L";" + escCsv(item.expression) + L";" + escCsv(item.result) + L";" + escCsv(item.comment) + L"\r\n");
    }

    CloseHandle(hFile);
    return true;
}

} // namespace Storage
