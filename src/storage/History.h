#pragma once

#include <string>
#include <vector>

namespace Storage {

struct HistoryItem {
    std::wstring expression;
    std::wstring result;
    std::wstring timestamp;
    std::wstring comment;
};

class History {
public:
    static const size_t MAX_ITEMS = 500;

    History();

    void Add(const std::wstring& expr, const std::wstring& res);
    void SetComment(size_t index, const std::wstring& comment);
    void Clear();
    size_t Size() const { return m_items.size(); }
    const std::vector<HistoryItem>& GetItems() const { return m_items; }

    bool NavigateUp(std::wstring& outExpr);
    bool NavigateDown(std::wstring& outExpr);
    void ResetNavigation();

    bool Load(const std::wstring& filePath);
    bool Save(const std::wstring& filePath);
    bool ExportToFile(const std::wstring& filePath) const;
    bool ExportToCsv(const std::wstring& filePath) const;
    static std::wstring GetDefaultHistoryPath();

private:
    std::vector<HistoryItem> m_items;
    int m_navIndex = -1;
};

} // namespace Storage
