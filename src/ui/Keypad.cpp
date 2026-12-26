#include "Keypad.h"
#include <cmath>

namespace UI {

Keypad::Keypad() {
    SetView(Storage::ViewMode::EngineeringWithHistory, 1.25f);
}

void Keypad::SetView(Storage::ViewMode view, float scale) {
    m_view = view;
    m_scale = (scale > 0.5f && scale < 4.0f) ? scale : 1.25f;

    if (m_view == Storage::ViewMode::Simple) {
        InitSimple();
    } else if (m_view == Storage::ViewMode::Engineering) {
        InitEngineering();
    } else if (m_view == Storage::ViewMode::Programmer) {
        InitProgrammer();
    } else if (m_view == Storage::ViewMode::Statistical) {
        InitStatistical();
    } else if (m_view == Storage::ViewMode::Financial) {
        InitFinancial();
    } else if (m_view == Storage::ViewMode::Converter) {
        InitConverter();
    } else {
        InitEngineeringWithHistory();
    }
}

void Keypad::InitEngineeringWithHistory() {
    m_buttons.clear();
    int idCounter = 1;

    auto addBtn = [&](const std::wstring& cap, const std::wstring& invCap, 
                      const std::wstring& hypCap, const std::wstring& invHypCap,
                      const std::wstring& action, int tag, ButtonType type, 
                      int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.invCaption = invCap;
        b.hypCaption = hypCap;
        b.invHypCaption = invHypCap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        int sx = (int)std::round(x * m_scale);
        int sy = (int)std::round((y + 18) * m_scale);
        int sw = (int)std::round(w * m_scale);
        int sh = (int)std::round(h * m_scale);
        b.rect = { sx, sy, sx + sw, sy + sh };
        m_buttons.push_back(b);
    };

    // 1. Toolbar (Top=133, Height=22)
    addBtn(L"MC", L"", L"", L"", L"CMD_MC", 4, ButtonType::Memory, 8, 133, 40, 22, L"Очистить память");
    addBtn(L"In&v", L"In&v*", L"", L"", L"CMD_INV", 4, ButtonType::Command, 51, 133, 70, 22, L"Обратные функции");
    addBtn(L"&Hyp", L"&Hyp*", L"", L"", L"CMD_HYP", 4, ButtonType::Command, 122, 133, 70, 22, L"Гиперболические функции");
    addBtn(L"P", L"", L"", L"", L"CMD_PASTE", 4, ButtonType::Command, 196, 133, 23, 22, L"Вставить из буфера");
    addBtn(L"C", L"", L"", L"", L"CMD_COPY", 4, ButtonType::Command, 220, 133, 26, 22, L"Копировать в буфер");
    addBtn(L"Clip", L"", L"", L"", L"CMD_ACLIP", 4, ButtonType::Command, 247, 133, 37, 22, L"Автокопирование в буфер");
    addBtn(L"Ins", L"", L"", L"", L"CMD_AINSERT", 4, ButtonType::Command, 285, 133, 32, 22, L"Автовставка в документ");
    addBtn(L"Auto", L"", L"", L"", L"CMD_AEXEC", 4, ButtonType::Command, 318, 133, 40, 22, L"Автовыполнение функций");

    // 2. Memory Column (Left=8, Width=40)
    addBtn(L"M&R", L"", L"", L"", L"CMD_MR", 4, ButtonType::Memory, 8, 162, 40, 30, L"Вставить из памяти");
    addBtn(L"&MS", L"", L"", L"", L"CMD_MS", 4, ButtonType::Memory, 8, 194, 40, 30, L"Сохранить в память");
    addBtn(L"M&+", L"", L"", L"", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 226, 40, 30, L"Прибавить к памяти");
    addBtn(L"M&-", L"", L"", L"", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 258, 40, 30, L"Вычесть из памяти");

    // 3. Functions Column 1 (Left=51, Width=70)
    addBtn(L"&pi", L"e", L"", L"", L"pi", 0, ButtonType::Function, 51, 162, 70, 21, L"Число Пи / e");
    addBtn(L"&cos", L"arc&cos", L"&cosh", L"arc&cosh", L"cos", 1, ButtonType::Function, 51, 184, 70, 20, L"Косинус");
    addBtn(L"&sin", L"arc&sin", L"&sinh", L"arc&sinh", L"sin", 1, ButtonType::Function, 51, 205, 70, 20, L"Синус");
    addBtn(L"&tan", L"arc&tan", L"&tanh", L"arc&tanh", L"tan", 1, ButtonType::Function, 51, 226, 70, 20, L"Тангенс");
    addBtn(L"s&ec", L"arcs&ec", L"", L"", L"sec", 1, ButtonType::Function, 51, 247, 70, 20, L"Секанс");
    addBtn(L"c&osec", L"arcc&osec", L"", L"", L"cosec", 1, ButtonType::Function, 51, 268, 70, 20, L"Косеканс");

    // 4. Functions Column 2 (Left=122, Width=70)
    addBtn(L"s&qrt", L"s&qr", L"", L"", L"sqrt", 1, ButtonType::Function, 122, 162, 70, 21, L"Квадратный корень / Квадрат");
    addBtn(L"e&xp", L"l&n", L"", L"", L"exp", 1, ButtonType::Function, 122, 184, 70, 20, L"Экспонента / Натуральный логарифм");
    addBtn(L"&10^X", L"log&10", L"", L"", L"10^", 1, ButtonType::Function, 122, 205, 70, 20, L"10 в степени x / Десятичный логарифм");
    addBtn(L"&degtorad", L"radto&deg", L"", L"", L"degtorad", 1, ButtonType::Function, 122, 226, 70, 20, L"Градусы в радианы");
    addBtn(L"gr&adtorad", L"r&adtograd", L"", L"", L"gradtorad", 1, ButtonType::Function, 122, 247, 70, 20, L"Грады в радианы");
    addBtn(L"dmstode&g", L"de&gtodms", L"", L"", L"dmstodeg", 1, ButtonType::Function, 122, 268, 70, 20, L"DMS в градусы");

    // 5. Numeric Keypad & Operators
    // Row 0 (Top=162)
    addBtn(L"7", L"", L"", L"", L"7", 0, ButtonType::Numeric, 196, 162, 30, 30, L"7");
    addBtn(L"8", L"", L"", L"", L"8", 0, ButtonType::Numeric, 228, 162, 30, 30, L"8");
    addBtn(L"9", L"", L"", L"", L"9", 0, ButtonType::Numeric, 260, 162, 30, 30, L"9");
    addBtn(L"BS", L"", L"", L"", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 162, 30, 25, L"Удалить символ");
    addBtn(L"C", L"", L"", L"", L"CMD_CLEAR", 4, ButtonType::Command, 329, 162, 30, 25, L"Очистить (Esc)");

    // Row 1 (Top=194)
    addBtn(L"4", L"", L"", L"", L"4", 0, ButtonType::Numeric, 196, 194, 30, 30, L"4");
    addBtn(L"5", L"", L"", L"", L"5", 0, ButtonType::Numeric, 228, 194, 30, 30, L"5");
    addBtn(L"6", L"", L"", L"", L"6", 0, ButtonType::Numeric, 260, 194, 30, 30, L"6");
    addBtn(L"/", L"", L"", L"", L"/", 5, ButtonType::Operator, 297, 194, 30, 22, L"Деление");
    addBtn(L"x^y", L"", L"", L"", L"^", 5, ButtonType::Operator, 329, 194, 30, 22, L"Степень x^y");

    // Row 2 (Top=226 / 218)
    addBtn(L"1", L"", L"", L"", L"1", 0, ButtonType::Numeric, 196, 226, 30, 30, L"1");
    addBtn(L"2", L"", L"", L"", L"2", 0, ButtonType::Numeric, 228, 226, 30, 30, L"2");
    addBtn(L"3", L"", L"", L"", L"3", 0, ButtonType::Numeric, 260, 226, 30, 30, L"3");
    addBtn(L"*", L"", L"", L"", L"*", 5, ButtonType::Operator, 297, 218, 30, 22, L"Умножение");
    addBtn(L"\'", L"", L"", L"", L"\'", 5, ButtonType::Operator, 329, 218, 30, 22, L"Минуты и секунды");

    // Row 3 (Top=242 / 258)
    addBtn(L"-", L"", L"", L"", L"-", 5, ButtonType::Operator, 297, 242, 30, 22, L"Вычитание");
    addBtn(L"D", L"", L"", L"", L"D", 5, ButtonType::Operator, 329, 242, 30, 22, L"Градусы");
    addBtn(L"0", L"", L"", L"", L"0", 0, ButtonType::Numeric, 196, 258, 30, 30, L"0");
    addBtn(L".", L"", L"", L"", L".", 0, ButtonType::Numeric, 228, 258, 19, 30, L"Точка");
    addBtn(L"(", L"", L"", L"", L"(", 0, ButtonType::Operator, 250, 258, 19, 30, L"Скобка (");
    addBtn(L")", L"", L"", L"", L")", 0, ButtonType::Operator, 271, 258, 19, 30, L"Скобка )");

    // Row 4 (Top=266)
    addBtn(L"+", L"", L"", L"", L"+", 5, ButtonType::Operator, 297, 266, 30, 22, L"Сложение");
    addBtn(L"=", L"", L"", L"", L"CMD_ENTER", 4, ButtonType::Enter, 329, 266, 30, 22, L"Вычислить (Enter)");
}

void Keypad::InitEngineering() {
    m_buttons.clear();
    int idCounter = 1;

    auto addBtn = [&](const std::wstring& cap, const std::wstring& invCap, 
                      const std::wstring& hypCap, const std::wstring& invHypCap,
                      const std::wstring& action, int tag, ButtonType type, 
                      int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.invCaption = invCap;
        b.hypCaption = hypCap;
        b.invHypCaption = invHypCap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        int sx = (int)std::round(x * m_scale);
        int sy = (int)std::round((y + 18) * m_scale);
        int sw = (int)std::round(w * m_scale);
        int sh = (int)std::round(h * m_scale);
        b.rect = { sx, sy, sx + sw, sy + sh };
        m_buttons.push_back(b);
    };

    // 1. Toolbar (Top=83)
    addBtn(L"MC", L"", L"", L"", L"CMD_MC", 4, ButtonType::Memory, 8, 83, 40, 22, L"Очистить память");
    addBtn(L"In&v", L"In&v*", L"", L"", L"CMD_INV", 4, ButtonType::Command, 51, 83, 70, 22, L"Обратные функции");
    addBtn(L"&Hyp", L"&Hyp*", L"", L"", L"CMD_HYP", 4, ButtonType::Command, 122, 83, 70, 22, L"Гиперболические функции");
    addBtn(L"P", L"", L"", L"", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, L"Вставить из буфера");
    addBtn(L"C", L"", L"", L"", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, L"Копировать в буфер");
    addBtn(L"Clip", L"", L"", L"", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, L"Автокопирование в буфер");
    addBtn(L"Ins", L"", L"", L"", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, L"Автовставка в документ");
    addBtn(L"Auto", L"", L"", L"", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, L"Автовыполнение функций");

    // 2. Memory Column (Left=8)
    addBtn(L"M&R", L"", L"", L"", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, L"Вставить из памяти");
    addBtn(L"&MS", L"", L"", L"", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, L"Сохранить в память");
    addBtn(L"M&+", L"", L"", L"", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, L"Прибавить к памяти");
    addBtn(L"M&-", L"", L"", L"", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 208, 40, 30, L"Вычесть из памяти");

    // 3. Functions Column 1 (Left=51)
    addBtn(L"&pi", L"e", L"", L"", L"pi", 0, ButtonType::Function, 51, 112, 70, 21, L"Число Пи / e");
    addBtn(L"&cos", L"arc&cos", L"&cosh", L"arc&cosh", L"cos", 1, ButtonType::Function, 51, 134, 70, 20, L"Косинус");
    addBtn(L"&sin", L"arc&sin", L"&sinh", L"arc&sinh", L"sin", 1, ButtonType::Function, 51, 155, 70, 20, L"Синус");
    addBtn(L"&tan", L"arc&tan", L"&tanh", L"arc&tanh", L"tan", 1, ButtonType::Function, 51, 176, 70, 20, L"Тангенс");
    addBtn(L"s&ec", L"arcs&ec", L"", L"", L"sec", 1, ButtonType::Function, 51, 197, 70, 20, L"Секанс");
    addBtn(L"c&osec", L"arcc&osec", L"", L"", L"cosec", 1, ButtonType::Function, 51, 218, 70, 20, L"Косеканс");

    // 4. Functions Column 2 (Left=122)
    addBtn(L"s&qrt", L"s&qr", L"", L"", L"sqrt", 1, ButtonType::Function, 122, 112, 70, 21, L"Квадратный корень / Квадрат");
    addBtn(L"e&xp", L"l&n", L"", L"", L"exp", 1, ButtonType::Function, 122, 134, 70, 20, L"Экспонента / Натуральный логарифм");
    addBtn(L"&10^X", L"log&10", L"", L"", L"10^", 1, ButtonType::Function, 122, 155, 70, 20, L"10 в степени x / Десятичный логарифм");
    addBtn(L"&degtorad", L"radto&deg", L"", L"", L"degtorad", 1, ButtonType::Function, 122, 176, 70, 20, L"Градусы в радианы");
    addBtn(L"gr&adtorad", L"r&adtograd", L"", L"", L"gradtorad", 1, ButtonType::Function, 122, 197, 70, 20, L"Грады в радианы");
    addBtn(L"dmstode&g", L"de&gtodms", L"", L"", L"dmstodeg", 1, ButtonType::Function, 122, 218, 70, 20, L"DMS в градусы");

    // 5. Numeric Keypad & Operators
    // Row 0
    addBtn(L"7", L"", L"", L"", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"", L"", L"", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"", L"", L"", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"", L"", L"", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, L"Удалить символ");
    addBtn(L"C", L"", L"", L"", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, L"Очистить (Esc)");

    // Row 1
    addBtn(L"4", L"", L"", L"", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"", L"", L"", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"", L"", L"", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"", L"", L"", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, L"Деление");
    addBtn(L"x^y", L"", L"", L"", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, L"Степень x^y");

    // Row 2
    addBtn(L"1", L"", L"", L"", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"", L"", L"", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"", L"", L"", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"", L"", L"", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, L"Умножение");
    addBtn(L"\'", L"", L"", L"", L"\'", 5, ButtonType::Operator, 329, 168, 30, 22, L"Минуты и секунды");

    // Row 3
    addBtn(L"-", L"", L"", L"", L"-", 5, ButtonType::Operator, 297, 192, 30, 22, L"Вычитание");
    addBtn(L"D", L"", L"", L"", L"D", 5, ButtonType::Operator, 329, 192, 30, 22, L"Градусы");
    addBtn(L"0", L"", L"", L"", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L"", L"", L"", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, L"Точка");
    addBtn(L"(", L"", L"", L"", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, L"Скобка (");
    addBtn(L")", L"", L"", L"", L")", 0, ButtonType::Operator, 271, 208, 19, 30, L"Скобка )");

    // Row 4
    addBtn(L"+", L"", L"", L"", L"+", 5, ButtonType::Operator, 297, 216, 30, 22, L"Сложение");
    addBtn(L"=", L"", L"", L"", L"CMD_ENTER", 4, ButtonType::Enter, 329, 216, 30, 22, L"Вычислить (Enter)");
}

void Keypad::InitSimple() {
    m_buttons.clear();
    int idCounter = 1;

    auto addBtn = [&](const std::wstring& cap, const std::wstring& action, 
                      int tag, ButtonType type, int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        int sx = (int)std::round(x * m_scale);
        int sy = (int)std::round((y + 18) * m_scale);
        int sw = (int)std::round(w * m_scale);
        int sh = (int)std::round(h * m_scale);
        b.rect = { sx, sy, sx + sw, sy + sh };
        m_buttons.push_back(b);
    };

    // Format & Action line (Top=58)
    addBtn(L"DEC", L"CMD_EXPFORMAT", 4, ButtonType::Command, 7, 58, 44, 22, L"Формат ввода");
    addBtn(L"DEC", L"CMD_RESFORMAT", 4, ButtonType::Command, 55, 58, 44, 22, L"Формат результата");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 165, 58, 34, 22, L"Удалить символ");
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 201, 58, 34, 22, L"Очистить (Esc)");

    // Left toolbar (Left=7)
    addBtn(L"Paste", L"CMD_PASTE", 4, ButtonType::Command, 7, 84, 44, 24, L"Вставить из буфера");
    addBtn(L"Copy", L"CMD_COPY", 4, ButtonType::Command, 7, 110, 44, 24, L"Копировать в буфер");
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 7, 136, 44, 24, L"Автокопирование");
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 7, 162, 44, 24, L"Автовставка в документ");
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 7, 188, 44, 24, L"Автовыполнение");

    // Memory column (Left=55)
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 55, 84, 44, 24, L"Очистить память");
    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 55, 110, 44, 24, L"Вставить из памяти");
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 55, 136, 44, 24, L"Сохранить в память");
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 55, 162, 44, 24, L"Прибавить к памяти");
    addBtn(L"M-", L"CMD_MMINUS", 4, ButtonType::Memory, 55, 188, 44, 24, L"Вычесть из памяти");

    // Numeric keypad (Left=104..235)
    // Row 0
    addBtn(L"/", L"/", 5, ButtonType::Operator, 104, 84, 24, 24, L"Деление");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 130, 84, 24, 24, L"Умножение");
    addBtn(L"-", L"-", 5, ButtonType::Operator, 156, 84, 24, 24, L"Вычитание");
    addBtn(L"(", L"(", 0, ButtonType::Operator, 182, 84, 24, 24, L"Скобка (");
    addBtn(L")", L")", 0, ButtonType::Operator, 208, 84, 24, 24, L"Скобка )");

    // Row 1
    addBtn(L"7", L"7", 0, ButtonType::Numeric, 104, 110, 24, 24, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 130, 110, 24, 24, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 156, 110, 24, 24, L"9");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 182, 110, 24, 50, L"Сложение");
    addBtn(L"^", L"^", 5, ButtonType::Operator, 208, 110, 24, 24, L"Степень");

    // Row 2
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 104, 136, 24, 24, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 130, 136, 24, 24, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 156, 136, 24, 24, L"6");
    addBtn(L"%", L"%", 2, ButtonType::Operator, 208, 136, 24, 24, L"Процент");

    // Row 3
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 104, 162, 24, 24, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 130, 162, 24, 24, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 156, 162, 24, 24, L"3");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 182, 162, 24, 50, L"Вычислить");
    addBtn(L"1/x", L"1/", 1, ButtonType::Function, 208, 162, 24, 24, L"1/x");

    // Row 4
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 104, 188, 50, 24, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 156, 188, 24, 24, L"Точка");
}

void Keypad::InitProgrammer() {
    m_buttons.clear();
    int idCounter = 1;
    auto addBtn = [&](const std::wstring& cap, const std::wstring& action,
                      int tag, ButtonType type, int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        b.rect = { (int)std::round(x * m_scale), (int)std::round((y + 18) * m_scale),
                   (int)std::round((x + w) * m_scale), (int)std::round((y + 18 + h) * m_scale) };
        m_buttons.push_back(b);
    };
    // Shift down by +34 inside y for the live HEX/DEC/OCT/BIN strip
    const int dy = 20;
    addBtn(L"AND", L" and ", 5, ButtonType::Function, 8, 83 + dy, 44, 22, L"Побитовое И (AND)");
    addBtn(L"OR", L" or ", 5, ButtonType::Function, 54, 83 + dy, 44, 22, L"Побитовое ИЛИ (OR)");
    addBtn(L"XOR", L" xor ", 5, ButtonType::Function, 100, 83 + dy, 44, 22, L"Исключающее ИЛИ (XOR)");
    addBtn(L"NOT", L"not(", 1, ButtonType::Function, 146, 83 + dy, 44, 22, L"Побитовое НЕ (NOT)");
    addBtn(L"shl", L" shl ", 5, ButtonType::Command, 196, 83 + dy, 38, 22, L"Сдвиг влево (<<)");
    addBtn(L"shr", L" shr ", 5, ButtonType::Command, 236, 83 + dy, 38, 22, L"Сдвиг вправо (>>)");
    addBtn(L"mod", L" mod ", 5, ButtonType::Command, 276, 83 + dy, 40, 22, L"Остаток от деления (mod)");
    addBtn(L"div", L" div ", 5, ButtonType::Command, 318, 83 + dy, 40, 22, L"Целочисленное деление (div)");

    // Hex digits A-F
    addBtn(L"A", L"A", 0, ButtonType::Numeric, 8, 112 + dy, 44, 28, L"Шестнадцатеричная цифра A (10)");
    addBtn(L"B", L"B", 0, ButtonType::Numeric, 54, 112 + dy, 44, 28, L"Шестнадцатеричная цифра B (11)");
    addBtn(L"C", L"C", 0, ButtonType::Numeric, 8, 144 + dy, 44, 28, L"Шестнадцатеричная цифра C (12)");
    addBtn(L"D", L"D", 0, ButtonType::Numeric, 54, 144 + dy, 44, 28, L"Шестнадцатеричная цифра D (13)");
    addBtn(L"E", L"E", 0, ButtonType::Numeric, 8, 176 + dy, 44, 28, L"Шестнадцатеричная цифра E (14)");
    addBtn(L"F", L"F", 0, ButtonType::Numeric, 54, 176 + dy, 44, 28, L"Шестнадцатеричная цифра F (15)");
    addBtn(L"0x", L"0x", 0, ButtonType::Command, 8, 208 + dy, 44, 28, L"Префикс 16-ричного числа (0x)");
    addBtn(L"0b", L"0b", 0, ButtonType::Command, 54, 208 + dy, 44, 28, L"Префикс двоичного числа (0b)");

    // Memory / clipboard shortcuts
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 108, 112 + dy, 38, 28, L"Очистить память");
    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 148, 112 + dy, 38, 28, L"Вставить из памяти");
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 108, 144 + dy, 38, 28, L"Сохранить в память");
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 148, 144 + dy, 38, 28, L"Прибавить к памяти");
    addBtn(L"Copy", L"CMD_COPY", 4, ButtonType::Command, 108, 176 + dy, 78, 28, L"Копировать результат");
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 108, 208 + dy, 78, 28, L"Автокопирование в буфер");

    // Numeric pad
    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112 + dy, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112 + dy, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112 + dy, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112 + dy, 30, 25, L"Удалить символ");
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112 + dy, 30, 25, L"Очистить (Esc)");
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144 + dy, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144 + dy, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144 + dy, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144 + dy, 30, 22, L"Деление");
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144 + dy, 30, 22, L"Степень");
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176 + dy, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176 + dy, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176 + dy, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168 + dy, 30, 22, L"Умножение");
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168 + dy, 30, 22, L"Вычитание");
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208 + dy, 30, 30, L"0");
    addBtn(L"(", L"(", 0, ButtonType::Operator, 228, 208 + dy, 30, 30, L"Скобка (");
    addBtn(L")", L")", 0, ButtonType::Operator, 260, 208 + dy, 30, 30, L"Скобка )");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192 + dy, 30, 46, L"Сложение");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192 + dy, 30, 46, L"Вычислить (Enter)");
}

void Keypad::InitStatistical() {
    m_buttons.clear();
    int idCounter = 1;
    auto addBtn = [&](const std::wstring& cap, const std::wstring& action,
                      int tag, ButtonType type, int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        b.rect = { (int)std::round(x * m_scale), (int)std::round((y + 18) * m_scale),
                   (int)std::round((x + w) * m_scale), (int)std::round((y + 18 + h) * m_scale) };
        m_buttons.push_back(b);
    };

    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 8, 83, 40, 22, L"Очистить память");
    addBtn(L"Sum", L"Sum", 1, ButtonType::Function, 51, 83, 70, 22, L"Сумма аргументов: Sum(1; 2; 3)");
    addBtn(L"Avg", L"Avg", 1, ButtonType::Function, 122, 83, 70, 22, L"Среднее арифметическое: Avg(1; 2; 3)");
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, L"Вставить из буфера");
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, L"Копировать");
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, L"Автобуфер");
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, L"Автовставка");
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, L"Автовычисление");

    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, L"Вставить из памяти");
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, L"Сохранить в память");
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, L"Прибавить к памяти");
    addBtn(L"M-", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 208, 40, 30, L"Вычесть из памяти");

    addBtn(L"Min", L"Min", 1, ButtonType::Function, 51, 112, 70, 21, L"Минимум из набора чисел");
    addBtn(L"Max", L"Max", 1, ButtonType::Function, 51, 134, 70, 20, L"Максимум из набора чисел");
    addBtn(L"Count", L"Count", 1, ButtonType::Function, 51, 155, 70, 20, L"Количество аргументов");
    addBtn(L"SumSQ", L"SumSQ", 1, ButtonType::Function, 51, 176, 70, 20, L"Сумма квадратов чисел");
    addBtn(L"Norm", L"Norm", 1, ButtonType::Function, 51, 197, 70, 20, L"Норма вектора sqrt(SumSQ)");
    addBtn(L"Excel", L"CMD_OFFICE_COL", 4, ButtonType::Command, 51, 218, 70, 20, L"Анализ столбца чисел из буфера Excel");

    addBtn(L"Std", L"Std", 1, ButtonType::Function, 122, 112, 70, 21, L"Стандартное отклонение (выборка)");
    addBtn(L"StdP", L"StdP", 1, ButtonType::Function, 122, 134, 70, 20, L"Стандартное отклонение (ген. совоку.)");
    addBtn(L"VarS", L"VarS", 1, ButtonType::Function, 122, 155, 70, 20, L"Дисперсия выборки");
    addBtn(L"VarP", L"VarP", 1, ButtonType::Function, 122, 176, 70, 20, L"Дисперсия ген. совокупности");
    addBtn(L"fact", L"fact", 1, ButtonType::Function, 122, 197, 70, 20, L"Факториал n!");
    addBtn(L";", L"; ", 0, ButtonType::Operator, 122, 218, 70, 20, L"Разделитель аргументов (;)");

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, L"Удалить символ");
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, L"Очистить (Esc)");
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, L"Деление");
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, L"Степень");
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, L"Умножение");
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, L"Вычитание");
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, L"Точка");
    addBtn(L"(", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, L"Скобка (");
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, L"Скобка )");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, L"Сложение");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, L"Вычислить (Enter)");
}

void Keypad::InitFinancial() {
    m_buttons.clear();
    int idCounter = 1;
    auto addBtn = [&](const std::wstring& cap, const std::wstring& action,
                      int tag, ButtonType type, int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        b.rect = { (int)std::round(x * m_scale), (int)std::round((y + 18) * m_scale),
                   (int)std::round((x + w) * m_scale), (int)std::round((y + 18 + h) * m_scale) };
        m_buttons.push_back(b);
    };

    addBtn(L"Курсы", L"CMD_CURRENCY", 4, ButtonType::Command, 8, 83, 44, 22, L"Онлайн-курсы валют и конвертер");
    addBtn(L"+НДС", L"CMD_VAT_ADD", 4, ButtonType::Command, 54, 83, 66, 22, L"Начислить НДС по ставке из настроек");
    addBtn(L"−НДС", L"CMD_VAT_SUB", 4, ButtonType::Command, 122, 83, 70, 22, L"Выделить сумму без НДС");
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, L"Вставить из буфера");
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, L"Копировать");
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, L"Автобуфер");
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, L"Автовставка");
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, L"Автовычисление");

    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, L"Вставить из памяти");
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, L"Сохранить в память");
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, L"Прибавить к памяти");
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 8, 208, 40, 30, L"Очистить память");

    addBtn(L"SLN", L"SLN", 1, ButtonType::Function, 51, 112, 70, 21, L"Прямолинейная амортизация: SLN(стоим; ост; срок)");
    addBtn(L"DDB", L"DDB", 1, ButtonType::Function, 51, 134, 70, 20, L"Ускоренная амортизация DDB");
    addBtn(L"SYD", L"SYD", 1, ButtonType::Function, 51, 155, 70, 20, L"Амортизация по сумме лет SYD");
    addBtn(L"FVal", L"FVal", 1, ButtonType::Function, 51, 176, 70, 20, L"Будущая стоимость инвестиции FVal");
    addBtn(L"PVal", L"PVal", 1, ButtonType::Function, 51, 197, 70, 20, L"Текущая стоимость PVal");
    addBtn(L"NPV", L"NPV", 1, ButtonType::Function, 51, 218, 70, 20, L"Чистая приведённая стоимость NPV");

    addBtn(L"NPer", L"NPer", 1, ButtonType::Function, 122, 112, 70, 21, L"Число периодов выплат NPer");
    addBtn(L"Paymt", L"Paymt", 1, ButtonType::Function, 122, 134, 70, 20, L"Периодический платёж Paymt");
    addBtn(L"IPaymt", L"IPaymt", 1, ButtonType::Function, 122, 155, 70, 20, L"Проценты в платеже IPaymt");
    addBtn(L"PPaymt", L"PPaymt", 1, ButtonType::Function, 122, 176, 70, 20, L"Тело долга в платеже PPaymt");
    addBtn(L"IRR", L"IRR", 1, ButtonType::Function, 122, 197, 70, 20, L"Внутренняя норма доходности IRR");
    addBtn(L"IRate", L"IRate", 1, ButtonType::Function, 122, 218, 70, 20, L"Процентная ставка IRate");

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, L"Удалить символ");
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, L"Очистить (Esc)");
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, L"Деление");
    addBtn(L"%", L"%", 2, ButtonType::Operator, 329, 144, 30, 22, L"Процент (%)");
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, L"Умножение");
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, L"Вычитание");
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, L"Точка");
    addBtn(L";", L"; ", 0, ButtonType::Operator, 250, 208, 19, 30, L"Разделитель ;");
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, L"Скобка )");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, L"Сложение");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, L"Вычислить (Enter)");
}

void Keypad::InitConverter() {
    m_buttons.clear();
    int idCounter = 1;
    auto addBtn = [&](const std::wstring& cap, const std::wstring& action,
                      int tag, ButtonType type, int x, int y, int w, int h, const std::wstring& tip) {
        KeyButton b;
        b.id = idCounter++;
        b.caption = cap;
        b.actionText = action.empty() ? cap : action;
        b.tag = tag;
        b.type = type;
        b.tooltip = tip;
        b.rect = { (int)std::round(x * m_scale), (int)std::round((y + 18) * m_scale),
                   (int)std::round((x + w) * m_scale), (int)std::round((y + 18 + h) * m_scale) };
        m_buttons.push_back(b);
    };

    addBtn(L"Все .udf", L"CMD_FUNCS", 4, ButtonType::Command, 8, 83, 66, 22, L"Открыть полную библиотеку конвертеров");
    addBtn(L"Валюты", L"CMD_CURRENCY", 4, ButtonType::Command, 76, 83, 60, 22, L"Открыть конвертер валют (онлайн + кэш)");
    addBtn(L"Блокнот", L"CMD_NOTEPAD", 4, ButtonType::Command, 138, 83, 54, 22, L"Мини-блокнот расчётов");
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, L"Вставить из буфера");
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, L"Копировать");
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, L"Автобуфер");
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, L"Автовставка");
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, L"Автовычисление");

    addBtn(L"дюйм→см", L"InchToCm", 1, ButtonType::Function, 8, 112, 90, 21, L"Дюймы в сантиметры (× 2.54)");
    addBtn(L"см→дюйм", L"CmToInch", 1, ButtonType::Function, 100, 112, 92, 21, L"Сантиметры в дюймы");
    addBtn(L"фут→м", L"FootToM", 1, ButtonType::Function, 8, 134, 90, 20, L"Футы в метры");
    addBtn(L"м→фут", L"MToFoot", 1, ButtonType::Function, 100, 134, 92, 20, L"Метры в футы");
    addBtn(L"миля→км", L"MileToKm", 1, ButtonType::Function, 8, 155, 90, 20, L"Сухопутные мили в километры");
    addBtn(L"км→миля", L"KmToMile", 1, ButtonType::Function, 100, 155, 92, 20, L"Километры в мили");
    addBtn(L"фунт→кг", L"LbToKg", 1, ButtonType::Function, 8, 176, 90, 20, L"Фунты (lb) в килограммы");
    addBtn(L"кг→фунт", L"KgToLb", 1, ButtonType::Function, 100, 176, 92, 20, L"Килограммы в фунты");
    addBtn(L"°C→°F", L"CelsToFahr", 1, ButtonType::Function, 8, 197, 90, 20, L"Градусы Цельсия в Фаренгейт");
    addBtn(L"°F→°C", L"FahrToCels", 1, ButtonType::Function, 100, 197, 92, 20, L"Градусы Фаренгейта в Цельсий");
    addBtn(L"л.с.→кВт", L"HPToKW", 1, ButtonType::Function, 8, 218, 90, 20, L"Лошадиные силы в киловатты");
    addBtn(L"кВт→л.с.", L"KWToHP", 1, ButtonType::Function, 100, 218, 92, 20, L"Киловатты в лошадиные силы");

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, L"Удалить символ");
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, L"Очистить (Esc)");
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, L"Деление");
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, L"Степень");
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, L"Умножение");
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, L"Вычитание");
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, L"Точка");
    addBtn(L"(", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, L"Скобка (");
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, L"Скобка )");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, L"Сложение");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, L"Вычислить (Enter)");
}

const KeyButton* Keypad::HitTest(int x, int y) const {
    POINT pt = { x, y };
    for (const auto& btn : m_buttons) {
        if (PtInRect(&btn.rect, pt)) {
            return &btn;
        }
    }
    return nullptr;
}

void Keypad::SetHover(int id) {
    m_hoverId = id;
}

void Keypad::SetPressed(int id) {
    m_pressedId = id;
}

std::wstring Keypad::GetDisplayCaption(const KeyButton& btn, bool inv, bool hyp) const {
    if (inv && hyp && !btn.invHypCaption.empty()) return btn.invHypCaption;
    if (inv && !btn.invCaption.empty()) return btn.invCaption;
    if (hyp && !btn.hypCaption.empty()) return btn.hypCaption;
    return btn.caption;
}

void Keypad::Draw(HDC hdc, const ThemeColors& colors, HFONT hFont, bool inv, bool hyp, 
                  bool autoInsert, bool autoClip, bool autoExec) {
    HFONT oldFont = (HFONT)SelectObject(hdc, hFont);
    SetBkMode(hdc, TRANSPARENT);

    bool isClassic = (colors.bgMain == RGB(236, 233, 216));

    for (const auto& btn : m_buttons) {
        COLORREF bg = colors.btnNormal;
        bool isActiveToggle = false;

        if (btn.caption == L"In&v" || btn.caption == L"Inv") {
            isActiveToggle = inv;
        } else if (btn.caption == L"&Hyp" || btn.caption == L"Hyp") {
            isActiveToggle = hyp;
        } else if (btn.actionText == L"CMD_AINSERT") {
            isActiveToggle = autoInsert;
        } else if (btn.actionText == L"CMD_ACLIP") {
            isActiveToggle = autoClip;
        } else if (btn.actionText == L"CMD_AEXEC") {
            isActiveToggle = autoExec;
        }

        bool isPressed = (btn.id == m_pressedId) || isActiveToggle;

        if (isActiveToggle) {
            bg = isClassic ? RGB(216, 226, 240) : colors.btnEnter;
        } else if (btn.id == m_pressedId) {
            bg = colors.btnPress;
        } else if (btn.id == m_hoverId) {
            bg = colors.btnHover;
        } else if (btn.type == ButtonType::Enter) {
            bg = colors.btnEnter;
        } else if (btn.type == ButtonType::Operator) {
            bg = colors.btnOperator;
        } else if (btn.type == ButtonType::Function || btn.type == ButtonType::Memory) {
            bg = colors.btnFunction;
        } else if (btn.caption == L"C") {
            bg = isClassic ? RGB(255, 235, 235) : RGB(55, 35, 38);
        }

        RECT r = btn.rect;
        HBRUSH hBrush = CreateSolidBrush(bg);
        FillRect(hdc, &r, hBrush);
        DeleteObject(hBrush);

        if (isClassic) {
            // Authentic classic 3D Windows button edge
            UINT edge = isPressed ? (BDR_SUNKENINNER | BDR_SUNKENOUTER) : (BDR_RAISEDINNER | BDR_RAISEDOUTER);
            DrawEdge(hdc, &r, edge, BF_RECT);
        } else {
            // Modern flat bordered button
            HPEN hPen = CreatePen(PS_SOLID, 1, isPressed ? colors.textAccent : colors.border);
            HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH nullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, nullBrush);

            RoundRect(hdc, r.left, r.top, r.right, r.bottom, 4, 4);

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(hPen);
        }

        // Text
        std::wstring text = GetDisplayCaption(btn, inv, hyp);
        std::wstring cleanText;
        for (wchar_t ch : text) {
            if (ch != L'&') cleanText += ch;
        }

        COLORREF txtColor = colors.textPrimary;
        int bgLum = (GetRValue(bg) * 299 + GetGValue(bg) * 587 + GetBValue(bg) * 114) / 1000;
        if (!isClassic) {
            txtColor = (bgLum < 135) ? RGB(250, 250, 255) : RGB(15, 15, 20);
        } else if (bgLum < 110) {
            txtColor = RGB(250, 250, 255);
        }

        SetTextColor(hdc, txtColor);
        RECT rText = r;
        if (isClassic && isPressed) {
            OffsetRect(&rText, 1, 1);
        }
        DrawTextW(hdc, cleanText.c_str(), -1, &rText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SelectObject(hdc, oldFont);
}

} // namespace UI
