#include "UdfEngine.h"
#include "I18n.h"
#include "MathEngine.h"
#include "Parser.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <windows.h>

namespace Core {

UdfEngine::UdfEngine(MathEngine& engine) : m_engine(engine) {
    // Provide standard engineering physical constants
    m_engine.SetVariable(L"pst", Value(0.00000785)); // Плотность стали (кг/мм3)
    m_engine.SetVariable(L"nup", Value(1.0));        // Коэффициент запаса
}

std::wstring UdfEngine::ToLower(const std::wstring& s) const {
    std::wstring res = s;
    std::transform(res.begin(), res.end(), res.begin(), ::towlower);
    return res;
}

static std::wstring ConvertToWString(const std::string& bytes) {
    if (bytes.empty()) return L"";

    // Try UTF-8 first
    int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    if (wlen > 0) {
        std::wstring wstr(wlen, 0);
        MultiByteToWideChar(CP_UTF8, 0, bytes.data(), static_cast<int>(bytes.size()), &wstr[0], wlen);
        return wstr;
    }

    // Fallback to Windows-1251
    wlen = MultiByteToWideChar(1251, 0, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    if (wlen > 0) {
        std::wstring wstr(wlen, 0);
        MultiByteToWideChar(1251, 0, bytes.data(), static_cast<int>(bytes.size()), &wstr[0], wlen);
        return wstr;
    }

    // Default ANSI fallback
    wlen = MultiByteToWideChar(CP_ACP, 0, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    std::wstring wstr(wlen, 0);
    MultiByteToWideChar(CP_ACP, 0, bytes.data(), static_cast<int>(bytes.size()), &wstr[0], wlen);
    return wstr;
}

bool UdfEngine::LoadFile(const std::wstring& filePath, const std::wstring& category) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::wstring wcontent = ConvertToWString(content);

    std::wstringstream wss(wcontent);
    std::wstring line;
    std::wstring currentCat = category;
    while (std::getline(wss, line)) {
        // Strip trailing CR
        if (!line.empty() && line.back() == L'\r') line.pop_back();

        size_t s = 0;
        while (s < line.size() && iswspace(line[s])) s++;
        if (s < line.size() && line[s] == L';') {
            std::wstring comment = line.substr(s + 1);
            while (!comment.empty() && (comment.front() == L'*' || iswspace(comment.front()))) comment.erase(comment.begin());
            while (!comment.empty() && (comment.back() == L'*' || iswspace(comment.back()))) comment.pop_back();
            if (comment.size() >= 3 && comment.find(L"Для просмотра") == std::wstring::npos && 
                comment.find(L"настройки") == std::wstring::npos && comment.find(L"Комментарий") == std::wstring::npos) {
                if (comment.find(L"длины") != std::wstring::npos) currentCat = L"Конвертация: Длина";
                else if (comment.find(L"площади") != std::wstring::npos && category == L"Конвертация") currentCat = L"Конвертация: Площадь";
                else if (comment.find(L"массы") != std::wstring::npos) currentCat = L"Конвертация: Масса и Объем";
                else if (comment.find(L"температуры") != std::wstring::npos) currentCat = L"Конвертация: Температура";
                else if (comment.find(L"мощности") != std::wstring::npos) currentCat = L"Конвертация: Мощность";
                else if (comment.find(L"Компьютерные") != std::wstring::npos) currentCat = L"Конвертация: Данные (байты)";
                else if (comment.find(L"Пользовательские") != std::wstring::npos) currentCat = L"Строительные расчеты (металл, трубы)";
                else if (comment.find(L"Площади фигур") != std::wstring::npos) currentCat = L"Геометрия (площади фигур)";
                else if (comment.find(L"Математические") != std::wstring::npos) currentCat = L"Математические функции";
                else if (comment.find(L"Константы") != std::wstring::npos) currentCat = L"Константы";
                else if (comment.find(L"Внутренние") != std::wstring::npos) currentCat = L"Встроенные функции";
                else if (comment.find(L"Бизнес и торговля") != std::wstring::npos) currentCat = L"Бизнес и торговля";
                else if (comment.find(L"Проценты и доли") != std::wstring::npos) currentCat = L"Проценты и доли";
                else if (comment.find(L"Кредиты и проценты") != std::wstring::npos) currentCat = L"Кредиты и проценты";
                else if (comment.find(L"Строительство и ремонт") != std::wstring::npos) currentCat = L"Строительство и ремонт";
                else if (comment.find(L"Быт и авто") != std::wstring::npos) currentCat = L"Быт и авто";
                else if (comment.find(L"Здоровье и учёба") != std::wstring::npos) currentCat = L"Здоровье и учёба";
            }
            continue;
        }

        ParseLine(line, currentCat);
    }

    return true;
}

bool UdfEngine::LoadDirectory(const std::wstring& dirPath) {
    m_dirPath = dirPath;
    std::wstring searchPattern = dirPath + L"\\*.udf";
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(searchPattern.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    std::wstring userFile;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            std::wstring fileName = fd.cFileName;
            if (ToLower(fileName) == L"пользовательские.udf") {
                userFile = fileName;
                continue;
            }
            std::wstring cat = fileName;
            size_t dot = cat.rfind(L'.');
            if (dot != std::wstring::npos) cat = cat.substr(0, dot);
            m_loadingUserFile = false;
            LoadFile(dirPath + L"\\" + fileName, cat);
        }
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);

    if (!userFile.empty()) {
        m_loadingUserFile = true;
        LoadFile(dirPath + L"\\" + userFile, L"Пользовательские");
        m_loadingUserFile = false;
    }
    return true;
}

bool UdfEngine::Reload() {
    if (m_dirPath.empty()) return false;
    m_funcMap.clear();
    m_allFunctions.clear();
    return LoadDirectory(m_dirPath);
}

std::wstring UdfEngine::GetUserFilePath() const {
    if (m_dirPath.empty()) return L"Functions\\Пользовательские.udf";
    return m_dirPath + L"\\Пользовательские.udf";
}

static bool WriteUserFileUtf8(const std::wstring& path, const std::vector<UdfFunction>& funcs) {
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    DWORD written = 0;
    WriteFile(hFile, bom, 3, &written, nullptr);

    std::wstring content = L";Пользовательские формулы ZNumLock Calculator\r\n";
    for (const auto& fn : funcs) {
        if (!fn.isUserDefined) continue;
        content += fn.name;
        if (!fn.params.empty()) {
            content += L"(";
            for (size_t i = 0; i < fn.params.size(); ++i) {
                if (i > 0) content += L"; ";
                content += fn.params[i];
            }
            content += L")";
        }
        content += L"=" + fn.formula;
        if (!fn.description.empty()) {
            content += L" //" + fn.description;
        }
        content += L"\r\n";
    }

    int len = WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len > 1) {
        std::string utf8(len - 1, 0);
        WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, &utf8[0], len - 1, nullptr, nullptr);
        WriteFile(hFile, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
    }
    CloseHandle(hFile);
    return true;
}

bool UdfEngine::SaveUserFunction(const std::wstring& name, const std::vector<std::wstring>& params,
                                 const std::wstring& formula, const std::wstring& description,
                                 std::wstring& outError) {
    outError.clear();
    if (name.empty() || formula.empty()) {
        outError = I18n::Tr(L"Имя и формула не могут быть пустыми.", L"Name and formula cannot be empty.");
        return false;
    }

    if (!m_dirPath.empty()) {
        CreateDirectoryW(m_dirPath.c_str(), nullptr);
    }

    UdfFunction nf;
    nf.name = name;
    nf.params = params;
    nf.formula = formula;
    nf.description = description;
    nf.category = L"Пользовательские";
    nf.isUserDefined = true;

    std::wstring lower = ToLower(name);
    auto it = m_funcMap.find(lower);
    if (it != m_funcMap.end()) {
        if (m_allFunctions[it->second].isInternal) {
            outError = I18n::Tr(L"Нельзя перезаписать встроенную функцию ядра.", L"Cannot overwrite a built-in core function.");
            return false;
        }
        m_allFunctions[it->second] = nf;
    } else {
        m_funcMap[lower] = m_allFunctions.size();
        m_allFunctions.push_back(nf);
    }

    if (!WriteUserFileUtf8(GetUserFilePath(), m_allFunctions)) {
        outError = I18n::Tr(L"Не удалось записать файл Пользовательские.udf.", L"Failed to write Пользовательские.udf.");
        return false;
    }
    return true;
}

bool UdfEngine::DeleteUserFunction(const std::wstring& name, std::wstring& outError) {
    outError.clear();
    std::wstring lower = ToLower(name);
    auto it = m_funcMap.find(lower);
    if (it == m_funcMap.end()) {
        outError = I18n::Tr(L"Функция не найдена.", L"Function not found.");
        return false;
    }
    if (!m_allFunctions[it->second].isUserDefined) {
        outError = I18n::Tr(L"Удалять можно только пользовательские функции.", L"Only user-defined functions can be deleted.");
        return false;
    }

    std::vector<UdfFunction> remaining;
    for (size_t i = 0; i < m_allFunctions.size(); ++i) {
        if (i != it->second) remaining.push_back(m_allFunctions[i]);
    }
    if (!WriteUserFileUtf8(GetUserFilePath(), remaining)) {
        outError = I18n::Tr(L"Не удалось обновить файл Пользовательские.udf.", L"Failed to update Пользовательские.udf.");
        return false;
    }
    Reload();
    return true;
}

void UdfEngine::ParseLine(const std::wstring& line, const std::wstring& category) {
    // Trim leading whitespace
    size_t start = 0;
    while (start < line.size() && iswspace(line[start])) start++;
    if (start >= line.size()) return;

    // Comment line
    if (line[start] == L';') return;

    std::wstring workLine = line.substr(start);

    // Extract comment '//'
    std::wstring desc;
    size_t commentPos = workLine.find(L"//");
    if (commentPos != std::wstring::npos) {
        desc = workLine.substr(commentPos + 2);
        workLine = workLine.substr(0, commentPos);
        // Trim desc
        while (!desc.empty() && iswspace(desc.front())) desc.erase(desc.begin());
        while (!desc.empty() && iswspace(desc.back())) desc.pop_back();
    }

    // Find '='
    size_t eqPos = workLine.find(L'=');
    if (eqPos == std::wstring::npos) return;

    std::wstring header = workLine.substr(0, eqPos);
    std::wstring formula = workLine.substr(eqPos + 1);

    // Trim header & formula
    auto trim = [](std::wstring& s) {
        while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
        while (!s.empty() && iswspace(s.back())) s.pop_back();
    };
    trim(header);
    trim(formula);

    if (header.empty()) return;

    UdfFunction fn;
    fn.description = desc;
    fn.category = category;
    fn.formula = formula;
    fn.isUserDefined = m_loadingUserFile;

    // Check if header has arguments: Name(Arg1; Arg2)
    size_t lp = header.find(L'(');
    size_t rp = header.find(L')');

    if (lp != std::wstring::npos && rp != std::wstring::npos && rp > lp) {
        fn.name = header.substr(0, lp);
        trim(fn.name);

        std::wstring argsStr = header.substr(lp + 1, rp - lp - 1);
        std::wstringstream ass(argsStr);
        std::wstring argName;
        while (std::getline(ass, argName, L';')) {
            trim(argName);
            if (!argName.empty()) {
                fn.params.push_back(ToLower(argName));
            }
        }
    } else {
        fn.name = header;
    }

    std::wstring lowerFormula = ToLower(formula);
    if (lowerFormula == L"internal") {
        fn.isInternal = true;
    }

    if (fn.description.empty()) {
        std::wstring ln = ToLower(fn.name);
        if (ln == L"func1") fn.description = L"Служебный пример: инициализация ячейки памяти M99 значением 1";
        else if (ln == L"func2") fn.description = L"Служебный пример: задание/чтение процентной ставки в ячейке M99";
        else if (ln == L"func3") fn.description = L"Служебный пример: расчёт процента от X по ставке из M99";
        else if (ln == L"func4") fn.description = L"Служебный пример: возвращает переданное значение X без изменений";
    }

    std::wstring lowerName = ToLower(fn.name);
    auto it = m_funcMap.find(lowerName);
    if (it != m_funcMap.end()) {
        m_allFunctions[it->second] = fn;
    } else {
        m_funcMap[lowerName] = m_allFunctions.size();
        m_allFunctions.push_back(fn);
    }
}

bool UdfEngine::HasFunction(const std::wstring& name) const {
    return m_funcMap.find(ToLower(name)) != m_funcMap.end();
}

const UdfFunction* UdfEngine::GetFunction(const std::wstring& name) const {
    auto it = m_funcMap.find(ToLower(name));
    if (it != m_funcMap.end()) {
        return &m_allFunctions[it->second];
    }
    return nullptr;
}

Value UdfEngine::Execute(const std::wstring& name, const std::vector<Value>& args) {
    const UdfFunction* fn = GetFunction(name);
    if (!fn) return Value::MakeError(I18n::TrS(L"Функция не найдена: ", L"Function not found: ") + name);

    if (fn->isInternal) {
        return m_engine.CallFunction(name, args);
    }

    // Check parameter count
    if (args.size() != fn->params.size()) {
        std::wstringstream wss;
        wss << I18n::Tr(L"Функция ", L"Function ") << fn->name << I18n::Tr(L" ожидает ", L" expects ") << fn->params.size()
            << I18n::Tr(L" аргументов, получено ", L" argument(s), got ") << args.size();
        return Value::MakeError(wss.str());
    }

    // Bind parameters to local context
    std::unordered_map<std::wstring, Value> localVars;
    for (size_t i = 0; i < fn->params.size(); ++i) {
        localVars[fn->params[i]] = args[i];
    }

    // Evaluate formula
    Parser parser(fn->formula, m_engine, this);
    return parser.EvaluateWithContext(localVars);
}

} // namespace Core
