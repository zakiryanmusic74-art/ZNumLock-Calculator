#include "Keypad.h"
#include "../core/I18n.h"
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
    addBtn(L"MC", L"", L"", L"", L"CMD_MC", 4, ButtonType::Memory, 8, 133, 40, 22, I18n::Tr(L"Очистить память", L"Clear memory"));
    addBtn(L"In&v", L"In&v*", L"", L"", L"CMD_INV", 4, ButtonType::Command, 51, 133, 70, 22, I18n::Tr(L"Обратные функции", L"Inverse functions"));
    addBtn(L"&Hyp", L"&Hyp*", L"", L"", L"CMD_HYP", 4, ButtonType::Command, 122, 133, 70, 22, I18n::Tr(L"Гиперболические функции", L"Hyperbolic functions"));
    addBtn(L"P", L"", L"", L"", L"CMD_PASTE", 4, ButtonType::Command, 196, 133, 23, 22, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"C", L"", L"", L"", L"CMD_COPY", 4, ButtonType::Command, 220, 133, 26, 22, I18n::Tr(L"Копировать в буфер", L"Copy to clipboard"));
    addBtn(L"Clip", L"", L"", L"", L"CMD_ACLIP", 4, ButtonType::Command, 247, 133, 37, 22, I18n::Tr(L"Автокопирование в буфер", L"Auto-copy to clipboard"));
    addBtn(L"Ins", L"", L"", L"", L"CMD_AINSERT", 4, ButtonType::Command, 285, 133, 32, 22, I18n::Tr(L"Автовставка в документ", L"Auto-insert into document"));
    addBtn(L"Auto", L"", L"", L"", L"CMD_AEXEC", 4, ButtonType::Command, 318, 133, 40, 22, I18n::Tr(L"Автовыполнение функций", L"Auto-execute functions"));

    // 2. Memory Column (Left=8, Width=40)
    addBtn(L"M&R", L"", L"", L"", L"CMD_MR", 4, ButtonType::Memory, 8, 162, 40, 30, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"&MS", L"", L"", L"", L"CMD_MS", 4, ButtonType::Memory, 8, 194, 40, 30, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M&+", L"", L"", L"", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 226, 40, 30, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"M&-", L"", L"", L"", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 258, 40, 30, I18n::Tr(L"Вычесть из памяти", L"Subtract from memory"));

    // 3. Functions Column 1 (Left=51, Width=70)
    addBtn(L"&pi", L"e", L"", L"", L"pi", 0, ButtonType::Function, 51, 162, 70, 21, I18n::Tr(L"Число Пи / e", L"Pi / e constant"));
    addBtn(L"&cos", L"arc&cos", L"&cosh", L"arc&cosh", L"cos", 1, ButtonType::Function, 51, 184, 70, 20, I18n::Tr(L"Косинус", L"Cosine"));
    addBtn(L"&sin", L"arc&sin", L"&sinh", L"arc&sinh", L"sin", 1, ButtonType::Function, 51, 205, 70, 20, I18n::Tr(L"Синус", L"Sine"));
    addBtn(L"&tan", L"arc&tan", L"&tanh", L"arc&tanh", L"tan", 1, ButtonType::Function, 51, 226, 70, 20, I18n::Tr(L"Тангенс", L"Tangent"));
    addBtn(L"s&ec", L"arcs&ec", L"", L"", L"sec", 1, ButtonType::Function, 51, 247, 70, 20, I18n::Tr(L"Секанс", L"Secant"));
    addBtn(L"c&osec", L"arcc&osec", L"", L"", L"cosec", 1, ButtonType::Function, 51, 268, 70, 20, I18n::Tr(L"Косеканс", L"Cosecant"));

    // 4. Functions Column 2 (Left=122, Width=70)
    addBtn(L"s&qrt", L"s&qr", L"", L"", L"sqrt", 1, ButtonType::Function, 122, 162, 70, 21, I18n::Tr(L"Квадратный корень / Квадрат", L"Square root / Square"));
    addBtn(L"e&xp", L"l&n", L"", L"", L"exp", 1, ButtonType::Function, 122, 184, 70, 20, I18n::Tr(L"Экспонента / Натуральный логарифм", L"Exponential / Natural log"));
    addBtn(L"&10^X", L"log&10", L"", L"", L"10^", 1, ButtonType::Function, 122, 205, 70, 20, I18n::Tr(L"10 в степени x / Десятичный логарифм", L"10^x / Log10"));
    addBtn(L"&degtorad", L"radto&deg", L"", L"", L"degtorad", 1, ButtonType::Function, 122, 226, 70, 20, I18n::Tr(L"Градусы в радианы", L"Degrees to radians"));
    addBtn(L"gr&adtorad", L"r&adtograd", L"", L"", L"gradtorad", 1, ButtonType::Function, 122, 247, 70, 20, I18n::Tr(L"Грады в радианы", L"Gradians to radians"));
    addBtn(L"dmstode&g", L"de&gtodms", L"", L"", L"dmstodeg", 1, ButtonType::Function, 122, 268, 70, 20, I18n::Tr(L"DMS в градусы", L"DMS to degrees"));

    // 5. Numeric Keypad & Operators
    // Row 0 (Top=162)
    addBtn(L"7", L"", L"", L"", L"7", 0, ButtonType::Numeric, 196, 162, 30, 30, L"7");
    addBtn(L"8", L"", L"", L"", L"8", 0, ButtonType::Numeric, 228, 162, 30, 30, L"8");
    addBtn(L"9", L"", L"", L"", L"9", 0, ButtonType::Numeric, 260, 162, 30, 30, L"9");
    addBtn(L"BS", L"", L"", L"", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 162, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"", L"", L"", L"CMD_CLEAR", 4, ButtonType::Command, 329, 162, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));

    // Row 1 (Top=194)
    addBtn(L"4", L"", L"", L"", L"4", 0, ButtonType::Numeric, 196, 194, 30, 30, L"4");
    addBtn(L"5", L"", L"", L"", L"5", 0, ButtonType::Numeric, 228, 194, 30, 30, L"5");
    addBtn(L"6", L"", L"", L"", L"6", 0, ButtonType::Numeric, 260, 194, 30, 30, L"6");
    addBtn(L"/", L"", L"", L"", L"/", 5, ButtonType::Operator, 297, 194, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"x^y", L"", L"", L"", L"^", 5, ButtonType::Operator, 329, 194, 30, 22, I18n::Tr(L"Степень x^y", L"Power x^y"));

    // Row 2 (Top=226 / 218)
    addBtn(L"1", L"", L"", L"", L"1", 0, ButtonType::Numeric, 196, 226, 30, 30, L"1");
    addBtn(L"2", L"", L"", L"", L"2", 0, ButtonType::Numeric, 228, 226, 30, 30, L"2");
    addBtn(L"3", L"", L"", L"", L"3", 0, ButtonType::Numeric, 260, 226, 30, 30, L"3");
    addBtn(L"*", L"", L"", L"", L"*", 5, ButtonType::Operator, 297, 218, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"\'", L"", L"", L"", L"\'", 5, ButtonType::Operator, 329, 218, 30, 22, I18n::Tr(L"Минуты и секунды", L"Minutes / seconds"));

    // Row 3 (Top=242 / 258)
    addBtn(L"-", L"", L"", L"", L"-", 5, ButtonType::Operator, 297, 242, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"D", L"", L"", L"", L"D", 5, ButtonType::Operator, 329, 242, 30, 22, I18n::Tr(L"Градусы", L"Degrees"));
    addBtn(L"0", L"", L"", L"", L"0", 0, ButtonType::Numeric, 196, 258, 30, 30, L"0");
    addBtn(L".", L"", L"", L"", L".", 0, ButtonType::Numeric, 228, 258, 19, 30, I18n::Tr(L"Точка", L"Decimal point"));
    addBtn(L"(", L"", L"", L"", L"(", 0, ButtonType::Operator, 250, 258, 19, 30, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L"", L"", L"", L")", 0, ButtonType::Operator, 271, 258, 19, 30, I18n::Tr(L"Скобка )", L"Right paren )"));

    // Row 4 (Top=266)
    addBtn(L"+", L"", L"", L"", L"+", 5, ButtonType::Operator, 297, 266, 30, 22, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"", L"", L"", L"CMD_ENTER", 4, ButtonType::Enter, 329, 266, 30, 22, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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
    addBtn(L"MC", L"", L"", L"", L"CMD_MC", 4, ButtonType::Memory, 8, 83, 40, 22, I18n::Tr(L"Очистить память", L"Clear memory"));
    addBtn(L"In&v", L"In&v*", L"", L"", L"CMD_INV", 4, ButtonType::Command, 51, 83, 70, 22, I18n::Tr(L"Обратные функции", L"Inverse functions"));
    addBtn(L"&Hyp", L"&Hyp*", L"", L"", L"CMD_HYP", 4, ButtonType::Command, 122, 83, 70, 22, I18n::Tr(L"Гиперболические функции", L"Hyperbolic functions"));
    addBtn(L"P", L"", L"", L"", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"C", L"", L"", L"", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, I18n::Tr(L"Копировать в буфер", L"Copy to clipboard"));
    addBtn(L"Clip", L"", L"", L"", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, I18n::Tr(L"Автокопирование в буфер", L"Auto-copy to clipboard"));
    addBtn(L"Ins", L"", L"", L"", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, I18n::Tr(L"Автовставка в документ", L"Auto-insert into document"));
    addBtn(L"Auto", L"", L"", L"", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, I18n::Tr(L"Автовыполнение функций", L"Auto-execute functions"));

    // 2. Memory Column (Left=8)
    addBtn(L"M&R", L"", L"", L"", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"&MS", L"", L"", L"", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M&+", L"", L"", L"", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"M&-", L"", L"", L"", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 208, 40, 30, I18n::Tr(L"Вычесть из памяти", L"Subtract from memory"));

    // 3. Functions Column 1 (Left=51)
    addBtn(L"&pi", L"e", L"", L"", L"pi", 0, ButtonType::Function, 51, 112, 70, 21, I18n::Tr(L"Число Пи / e", L"Pi / e constant"));
    addBtn(L"&cos", L"arc&cos", L"&cosh", L"arc&cosh", L"cos", 1, ButtonType::Function, 51, 134, 70, 20, I18n::Tr(L"Косинус", L"Cosine"));
    addBtn(L"&sin", L"arc&sin", L"&sinh", L"arc&sinh", L"sin", 1, ButtonType::Function, 51, 155, 70, 20, I18n::Tr(L"Синус", L"Sine"));
    addBtn(L"&tan", L"arc&tan", L"&tanh", L"arc&tanh", L"tan", 1, ButtonType::Function, 51, 176, 70, 20, I18n::Tr(L"Тангенс", L"Tangent"));
    addBtn(L"s&ec", L"arcs&ec", L"", L"", L"sec", 1, ButtonType::Function, 51, 197, 70, 20, I18n::Tr(L"Секанс", L"Secant"));
    addBtn(L"c&osec", L"arcc&osec", L"", L"", L"cosec", 1, ButtonType::Function, 51, 218, 70, 20, I18n::Tr(L"Косеканс", L"Cosecant"));

    // 4. Functions Column 2 (Left=122)
    addBtn(L"s&qrt", L"s&qr", L"", L"", L"sqrt", 1, ButtonType::Function, 122, 112, 70, 21, I18n::Tr(L"Квадратный корень / Квадрат", L"Square root / Square"));
    addBtn(L"e&xp", L"l&n", L"", L"", L"exp", 1, ButtonType::Function, 122, 134, 70, 20, I18n::Tr(L"Экспонента / Натуральный логарифм", L"Exponential / Natural log"));
    addBtn(L"&10^X", L"log&10", L"", L"", L"10^", 1, ButtonType::Function, 122, 155, 70, 20, I18n::Tr(L"10 в степени x / Десятичный логарифм", L"10^x / Log10"));
    addBtn(L"&degtorad", L"radto&deg", L"", L"", L"degtorad", 1, ButtonType::Function, 122, 176, 70, 20, I18n::Tr(L"Градусы в радианы", L"Degrees to radians"));
    addBtn(L"gr&adtorad", L"r&adtograd", L"", L"", L"gradtorad", 1, ButtonType::Function, 122, 197, 70, 20, I18n::Tr(L"Грады в радианы", L"Gradians to radians"));
    addBtn(L"dmstode&g", L"de&gtodms", L"", L"", L"dmstodeg", 1, ButtonType::Function, 122, 218, 70, 20, I18n::Tr(L"DMS в градусы", L"DMS to degrees"));

    // 5. Numeric Keypad & Operators
    // Row 0
    addBtn(L"7", L"", L"", L"", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"", L"", L"", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"", L"", L"", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"", L"", L"", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"", L"", L"", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));

    // Row 1
    addBtn(L"4", L"", L"", L"", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"", L"", L"", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"", L"", L"", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"", L"", L"", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"x^y", L"", L"", L"", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, I18n::Tr(L"Степень x^y", L"Power x^y"));

    // Row 2
    addBtn(L"1", L"", L"", L"", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"", L"", L"", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"", L"", L"", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"", L"", L"", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"\'", L"", L"", L"", L"\'", 5, ButtonType::Operator, 329, 168, 30, 22, I18n::Tr(L"Минуты и секунды", L"Minutes / seconds"));

    // Row 3
    addBtn(L"-", L"", L"", L"", L"-", 5, ButtonType::Operator, 297, 192, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"D", L"", L"", L"", L"D", 5, ButtonType::Operator, 329, 192, 30, 22, I18n::Tr(L"Градусы", L"Degrees"));
    addBtn(L"0", L"", L"", L"", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L"", L"", L"", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, I18n::Tr(L"Точка", L"Decimal point"));
    addBtn(L"(", L"", L"", L"", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L"", L"", L"", L")", 0, ButtonType::Operator, 271, 208, 19, 30, I18n::Tr(L"Скобка )", L"Right paren )"));

    // Row 4
    addBtn(L"+", L"", L"", L"", L"+", 5, ButtonType::Operator, 297, 216, 30, 22, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"", L"", L"", L"CMD_ENTER", 4, ButtonType::Enter, 329, 216, 30, 22, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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
    addBtn(L"DEC", L"CMD_EXPFORMAT", 4, ButtonType::Command, 7, 58, 44, 22, I18n::Tr(L"Формат ввода", L"Input base"));
    addBtn(L"DEC", L"CMD_RESFORMAT", 4, ButtonType::Command, 55, 58, 44, 22, I18n::Tr(L"Формат результата", L"Result format"));
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 165, 58, 34, 22, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 201, 58, 34, 22, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));

    // Left toolbar (Left=7)
    addBtn(L"Paste", L"CMD_PASTE", 4, ButtonType::Command, 7, 84, 44, 24, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"Copy", L"CMD_COPY", 4, ButtonType::Command, 7, 110, 44, 24, I18n::Tr(L"Копировать в буфер", L"Copy to clipboard"));
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 7, 136, 44, 24, I18n::Tr(L"Автокопирование", L"Auto-copy"));
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 7, 162, 44, 24, I18n::Tr(L"Автовставка в документ", L"Auto-insert"));
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 7, 188, 44, 24, I18n::Tr(L"Автовыполнение", L"Auto-execute"));

    // Memory column (Left=55)
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 55, 84, 44, 24, I18n::Tr(L"Очистить память", L"Clear memory"));
    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 55, 110, 44, 24, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 55, 136, 44, 24, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 55, 162, 44, 24, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"M-", L"CMD_MMINUS", 4, ButtonType::Memory, 55, 188, 44, 24, I18n::Tr(L"Вычесть из памяти", L"Subtract from memory"));

    // Numeric keypad (Left=104..235)
    // Row 0
    addBtn(L"/", L"/", 5, ButtonType::Operator, 104, 84, 24, 24, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"*", L"*", 5, ButtonType::Operator, 130, 84, 24, 24, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"-", L"-", 5, ButtonType::Operator, 156, 84, 24, 24, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"(", L"(", 0, ButtonType::Operator, 182, 84, 24, 24, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L")", 0, ButtonType::Operator, 208, 84, 24, 24, I18n::Tr(L"Скобка )", L"Right paren )"));

    // Row 1
    addBtn(L"7", L"7", 0, ButtonType::Numeric, 104, 110, 24, 24, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 130, 110, 24, 24, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 156, 110, 24, 24, L"9");
    addBtn(L"+", L"+", 5, ButtonType::Operator, 182, 110, 24, 50, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"^", L"^", 5, ButtonType::Operator, 208, 110, 24, 24, I18n::Tr(L"Степень", L"Power"));

    // Row 2
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 104, 136, 24, 24, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 130, 136, 24, 24, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 156, 136, 24, 24, L"6");
    addBtn(L"%", L"%", 2, ButtonType::Operator, 208, 136, 24, 24, I18n::Tr(L"Процент", L"Percent"));

    // Row 3
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 104, 162, 24, 24, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 130, 162, 24, 24, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 156, 162, 24, 24, L"3");
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 182, 162, 24, 50, I18n::Tr(L"Вычислить", L"Evaluate"));
    addBtn(L"1/x", L"1/", 1, ButtonType::Function, 208, 162, 24, 24, L"1/x");

    // Row 4
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 104, 188, 50, 24, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 156, 188, 24, 24, I18n::Tr(L"Точка", L"Decimal point"));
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
    addBtn(L"AND", L" and ", 5, ButtonType::Function, 8, 83 + dy, 44, 22, I18n::Tr(L"Побитовое И (AND)", L"Bitwise AND"));
    addBtn(L"OR", L" or ", 5, ButtonType::Function, 54, 83 + dy, 44, 22, I18n::Tr(L"Побитовое ИЛИ (OR)", L"Bitwise OR"));
    addBtn(L"XOR", L" xor ", 5, ButtonType::Function, 100, 83 + dy, 44, 22, I18n::Tr(L"Исключающее ИЛИ (XOR)", L"Bitwise XOR"));
    addBtn(L"NOT", L"not(", 1, ButtonType::Function, 146, 83 + dy, 44, 22, I18n::Tr(L"Побитовое НЕ (NOT)", L"Bitwise NOT"));
    addBtn(L"shl", L" shl ", 5, ButtonType::Command, 196, 83 + dy, 38, 22, I18n::Tr(L"Сдвиг влево (<<)", L"Shift left (<<)"));
    addBtn(L"shr", L" shr ", 5, ButtonType::Command, 236, 83 + dy, 38, 22, I18n::Tr(L"Сдвиг вправо (>>)", L"Shift right (>>)"));
    addBtn(L"mod", L" mod ", 5, ButtonType::Command, 276, 83 + dy, 40, 22, I18n::Tr(L"Остаток от деления (mod)", L"Modulo (mod)"));
    addBtn(L"div", L" div ", 5, ButtonType::Command, 318, 83 + dy, 40, 22, I18n::Tr(L"Целочисленное деление (div)", L"Integer division (div)"));

    // Hex digits A-F
    addBtn(L"A", L"A", 0, ButtonType::Numeric, 8, 112 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра A (10)", L"Hex digit A (10)"));
    addBtn(L"B", L"B", 0, ButtonType::Numeric, 54, 112 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра B (11)", L"Hex digit B (11)"));
    addBtn(L"C", L"C", 0, ButtonType::Numeric, 8, 144 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра C (12)", L"Hex digit C (12)"));
    addBtn(L"D", L"D", 0, ButtonType::Numeric, 54, 144 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра D (13)", L"Hex digit D (13)"));
    addBtn(L"E", L"E", 0, ButtonType::Numeric, 8, 176 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра E (14)", L"Hex digit E (14)"));
    addBtn(L"F", L"F", 0, ButtonType::Numeric, 54, 176 + dy, 44, 28, I18n::Tr(L"Шестнадцатеричная цифра F (15)", L"Hex digit F (15)"));
    addBtn(L"0x", L"0x", 0, ButtonType::Command, 8, 208 + dy, 44, 28, I18n::Tr(L"Префикс 16-ричного числа (0x)", L"Hex prefix (0x)"));
    addBtn(L"0b", L"0b", 0, ButtonType::Command, 54, 208 + dy, 44, 28, I18n::Tr(L"Префикс двоичного числа (0b)", L"Binary prefix (0b)"));

    // Memory / clipboard shortcuts
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 108, 112 + dy, 38, 28, I18n::Tr(L"Очистить память", L"Clear memory"));
    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 148, 112 + dy, 38, 28, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 108, 144 + dy, 38, 28, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 148, 144 + dy, 38, 28, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"Copy", L"CMD_COPY", 4, ButtonType::Command, 108, 176 + dy, 78, 28, I18n::Tr(L"Копировать результат", L"Copy result"));
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 108, 208 + dy, 78, 28, I18n::Tr(L"Автокопирование в буфер", L"Auto-copy to clipboard"));

    // Numeric pad
    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112 + dy, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112 + dy, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112 + dy, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112 + dy, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112 + dy, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144 + dy, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144 + dy, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144 + dy, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144 + dy, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144 + dy, 30, 22, I18n::Tr(L"Степень", L"Power"));
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176 + dy, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176 + dy, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176 + dy, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168 + dy, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168 + dy, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208 + dy, 30, 30, L"0");
    addBtn(L"(", L"(", 0, ButtonType::Operator, 228, 208 + dy, 30, 30, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L")", 0, ButtonType::Operator, 260, 208 + dy, 30, 30, I18n::Tr(L"Скобка )", L"Right paren )"));
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192 + dy, 30, 46, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192 + dy, 30, 46, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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

    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 8, 83, 40, 22, I18n::Tr(L"Очистить память", L"Clear memory"));
    addBtn(L"Sum", L"Sum", 1, ButtonType::Function, 51, 83, 70, 22, I18n::Tr(L"Сумма аргументов: Sum(1; 2; 3)", L"Sum: Sum(1; 2; 3)"));
    addBtn(L"Avg", L"Avg", 1, ButtonType::Function, 122, 83, 70, 22, I18n::Tr(L"Среднее арифметическое: Avg(1; 2; 3)", L"Average: Avg(1; 2; 3)"));
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, I18n::Tr(L"Копировать", L"Copy"));
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, I18n::Tr(L"Автобуфер", L"Auto-copy"));
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, I18n::Tr(L"Автовставка", L"Auto-insert"));
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, I18n::Tr(L"Автовычисление", L"Auto-execute"));

    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"M-", L"CMD_MMINUS", 4, ButtonType::Memory, 8, 208, 40, 30, I18n::Tr(L"Вычесть из памяти", L"Subtract from memory"));

    addBtn(L"Min", L"Min", 1, ButtonType::Function, 51, 112, 70, 21, I18n::Tr(L"Минимум из набора чисел", L"Minimum value"));
    addBtn(L"Max", L"Max", 1, ButtonType::Function, 51, 134, 70, 20, I18n::Tr(L"Максимум из набора чисел", L"Maximum value"));
    addBtn(L"Count", L"Count", 1, ButtonType::Function, 51, 155, 70, 20, I18n::Tr(L"Количество аргументов", L"Count of arguments"));
    addBtn(L"SumSQ", L"SumSQ", 1, ButtonType::Function, 51, 176, 70, 20, I18n::Tr(L"Сумма квадратов чисел", L"Sum of squares"));
    addBtn(L"Norm", L"Norm", 1, ButtonType::Function, 51, 197, 70, 20, I18n::Tr(L"Норма вектора sqrt(SumSQ)", L"Euclidean norm sqrt(SumSQ)"));
    addBtn(L"Excel", L"CMD_OFFICE_COL", 4, ButtonType::Command, 51, 218, 70, 20, I18n::Tr(L"Анализ столбца чисел из буфера Excel", L"Analyze column of numbers from clipboard"));

    addBtn(L"Std", L"Std", 1, ButtonType::Function, 122, 112, 70, 21, I18n::Tr(L"Стандартное отклонение (выборка)", L"Sample std deviation"));
    addBtn(L"StdP", L"StdP", 1, ButtonType::Function, 122, 134, 70, 20, I18n::Tr(L"Стандартное отклонение (ген. совоку.)", L"Population std deviation"));
    addBtn(L"VarS", L"VarS", 1, ButtonType::Function, 122, 155, 70, 20, I18n::Tr(L"Дисперсия выборки", L"Sample variance"));
    addBtn(L"VarP", L"VarP", 1, ButtonType::Function, 122, 176, 70, 20, I18n::Tr(L"Дисперсия ген. совокупности", L"Population variance"));
    addBtn(L"fact", L"fact", 1, ButtonType::Function, 122, 197, 70, 20, I18n::Tr(L"Факториал n!", L"Factorial n!"));
    addBtn(L";", L"; ", 0, ButtonType::Operator, 122, 218, 70, 20, I18n::Tr(L"Разделитель аргументов (;)", L"Argument separator (;)"));

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, I18n::Tr(L"Степень", L"Power"));
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, I18n::Tr(L"Точка", L"Decimal point"));
    addBtn(L"(", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, I18n::Tr(L"Скобка )", L"Right paren )"));
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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

    addBtn(I18n::Tr(L"Курсы", L"Rates"), L"CMD_CURRENCY", 4, ButtonType::Command, 8, 83, 44, 22, I18n::Tr(L"Онлайн-курсы валют и конвертер", L"Live exchange rates & converter"));
    addBtn(I18n::Tr(L"+НДС", L"+VAT"), L"CMD_VAT_ADD", 4, ButtonType::Command, 54, 83, 66, 22, I18n::Tr(L"Начислить НДС по ставке из настроек", L"Add VAT using configured rate"));
    addBtn(I18n::Tr(L"−НДС", L"−VAT"), L"CMD_VAT_SUB", 4, ButtonType::Command, 122, 83, 70, 22, I18n::Tr(L"Выделить сумму без НДС", L"Remove VAT (get net amount)"));
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, I18n::Tr(L"Копировать", L"Copy"));
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, I18n::Tr(L"Автобуфер", L"Auto-copy"));
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, I18n::Tr(L"Автовставка", L"Auto-insert"));
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, I18n::Tr(L"Автовычисление", L"Auto-execute"));

    addBtn(L"MR", L"CMD_MR", 4, ButtonType::Memory, 8, 112, 40, 30, I18n::Tr(L"Вставить из памяти", L"Recall memory"));
    addBtn(L"MS", L"CMD_MS", 4, ButtonType::Memory, 8, 144, 40, 30, I18n::Tr(L"Сохранить в память", L"Store in memory"));
    addBtn(L"M+", L"CMD_MPLUS", 4, ButtonType::Memory, 8, 176, 40, 30, I18n::Tr(L"Прибавить к памяти", L"Add to memory"));
    addBtn(L"MC", L"CMD_MC", 4, ButtonType::Memory, 8, 208, 40, 30, I18n::Tr(L"Очистить память", L"Clear memory"));

    addBtn(L"SLN", L"SLN", 1, ButtonType::Function, 51, 112, 70, 21, I18n::Tr(L"Прямолинейная амортизация: SLN(стоим; ост; срок)", L"Straight-line depreciation: SLN(cost; salvage; life)"));
    addBtn(L"DDB", L"DDB", 1, ButtonType::Function, 51, 134, 70, 20, I18n::Tr(L"Ускоренная амортизация DDB", L"Double-declining balance DDB"));
    addBtn(L"SYD", L"SYD", 1, ButtonType::Function, 51, 155, 70, 20, I18n::Tr(L"Амортизация по сумме лет SYD", L"Sum-of-years-digits SYD"));
    addBtn(L"FVal", L"FVal", 1, ButtonType::Function, 51, 176, 70, 20, I18n::Tr(L"Будущая стоимость инвестиции FVal", L"Future value FVal"));
    addBtn(L"PVal", L"PVal", 1, ButtonType::Function, 51, 197, 70, 20, I18n::Tr(L"Текущая стоимость PVal", L"Present value PVal"));
    addBtn(L"NPV", L"NPV", 1, ButtonType::Function, 51, 218, 70, 20, I18n::Tr(L"Чистая приведённая стоимость NPV", L"Net present value NPV"));

    addBtn(L"NPer", L"NPer", 1, ButtonType::Function, 122, 112, 70, 21, I18n::Tr(L"Число периодов выплат NPer", L"Number of periods NPer"));
    addBtn(L"Paymt", L"Paymt", 1, ButtonType::Function, 122, 134, 70, 20, I18n::Tr(L"Периодический платёж Paymt", L"Periodic payment Paymt"));
    addBtn(L"IPaymt", L"IPaymt", 1, ButtonType::Function, 122, 155, 70, 20, I18n::Tr(L"Проценты в платеже IPaymt", L"Interest portion IPaymt"));
    addBtn(L"PPaymt", L"PPaymt", 1, ButtonType::Function, 122, 176, 70, 20, I18n::Tr(L"Тело долга в платеже PPaymt", L"Principal portion PPaymt"));
    addBtn(L"IRR", L"IRR", 1, ButtonType::Function, 122, 197, 70, 20, I18n::Tr(L"Внутренняя норма доходности IRR", L"Internal rate of return IRR"));
    addBtn(L"IRate", L"IRate", 1, ButtonType::Function, 122, 218, 70, 20, I18n::Tr(L"Процентная ставка IRate", L"Interest rate IRate"));

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"%", L"%", 2, ButtonType::Operator, 329, 144, 30, 22, I18n::Tr(L"Процент (%)", L"Percent (%)"));
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, I18n::Tr(L"Точка", L"Decimal point"));
    addBtn(L";", L"; ", 0, ButtonType::Operator, 250, 208, 19, 30, I18n::Tr(L"Разделитель ;", L"Separator ;"));
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, I18n::Tr(L"Скобка )", L"Right paren )"));
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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

    addBtn(I18n::Tr(L"Все .udf", L"All .udf"), L"CMD_FUNCS", 4, ButtonType::Command, 8, 83, 66, 22, I18n::Tr(L"Открыть полную библиотеку конвертеров", L"Open full converter library"));
    addBtn(I18n::Tr(L"Валюты", L"Currency"), L"CMD_CURRENCY", 4, ButtonType::Command, 76, 83, 60, 22, I18n::Tr(L"Открыть конвертер валют (онлайн + кэш)", L"Open currency converter (online + cache)"));
    addBtn(I18n::Tr(L"Блокнот", L"Notepad"), L"CMD_NOTEPAD", 4, ButtonType::Command, 138, 83, 54, 22, I18n::Tr(L"Мини-блокнот расчётов", L"Calculation notepad"));
    addBtn(L"P", L"CMD_PASTE", 4, ButtonType::Command, 196, 83, 23, 22, I18n::Tr(L"Вставить из буфера", L"Paste from clipboard"));
    addBtn(L"C", L"CMD_COPY", 4, ButtonType::Command, 220, 83, 26, 22, I18n::Tr(L"Копировать", L"Copy"));
    addBtn(L"Clip", L"CMD_ACLIP", 4, ButtonType::Command, 247, 83, 37, 22, I18n::Tr(L"Автобуфер", L"Auto-copy"));
    addBtn(L"Ins", L"CMD_AINSERT", 4, ButtonType::Command, 285, 83, 32, 22, I18n::Tr(L"Автовставка", L"Auto-insert"));
    addBtn(L"Auto", L"CMD_AEXEC", 4, ButtonType::Command, 318, 83, 40, 22, I18n::Tr(L"Автовычисление", L"Auto-execute"));

    addBtn(I18n::Tr(L"дюйм→см", L"in→cm"), L"InchToCm", 1, ButtonType::Function, 8, 112, 90, 21, I18n::Tr(L"Дюймы в сантиметры (× 2.54)", L"Inches to centimeters (× 2.54)"));
    addBtn(I18n::Tr(L"см→дюйм", L"cm→in"), L"CmToInch", 1, ButtonType::Function, 100, 112, 92, 21, I18n::Tr(L"Сантиметры в дюймы", L"Centimeters to inches"));
    addBtn(I18n::Tr(L"фут→м", L"ft→m"), L"FootToM", 1, ButtonType::Function, 8, 134, 90, 20, I18n::Tr(L"Футы в метры", L"Feet to meters"));
    addBtn(I18n::Tr(L"м→фут", L"m→ft"), L"MToFoot", 1, ButtonType::Function, 100, 134, 92, 20, I18n::Tr(L"Метры в футы", L"Meters to feet"));
    addBtn(I18n::Tr(L"миля→км", L"mi→km"), L"MileToKm", 1, ButtonType::Function, 8, 155, 90, 20, I18n::Tr(L"Сухопутные мили в километры", L"Miles to kilometers"));
    addBtn(I18n::Tr(L"км→миля", L"km→mi"), L"KmToMile", 1, ButtonType::Function, 100, 155, 92, 20, I18n::Tr(L"Километры в мили", L"Kilometers to miles"));
    addBtn(I18n::Tr(L"фунт→кг", L"lb→kg"), L"LbToKg", 1, ButtonType::Function, 8, 176, 90, 20, I18n::Tr(L"Фунты (lb) в килограммы", L"Pounds (lb) to kilograms"));
    addBtn(I18n::Tr(L"кг→фунт", L"kg→lb"), L"KgToLb", 1, ButtonType::Function, 100, 176, 92, 20, I18n::Tr(L"Килограммы в фунты", L"Kilograms to pounds"));
    addBtn(L"°C→°F", L"CelsToFahr", 1, ButtonType::Function, 8, 197, 90, 20, I18n::Tr(L"Градусы Цельсия в Фаренгейт", L"Celsius to Fahrenheit"));
    addBtn(L"°F→°C", L"FahrToCels", 1, ButtonType::Function, 100, 197, 92, 20, I18n::Tr(L"Градусы Фаренгейта в Цельсий", L"Fahrenheit to Celsius"));
    addBtn(I18n::Tr(L"л.с.→кВт", L"HP→kW"), L"HPToKW", 1, ButtonType::Function, 8, 218, 90, 20, I18n::Tr(L"Лошадиные силы в киловатты", L"Horsepower to kilowatts"));
    addBtn(I18n::Tr(L"кВт→л.с.", L"kW→HP"), L"KWToHP", 1, ButtonType::Function, 100, 218, 92, 20, I18n::Tr(L"Киловатты в лошадиные силы", L"Kilowatts to horsepower"));

    addBtn(L"7", L"7", 0, ButtonType::Numeric, 196, 112, 30, 30, L"7");
    addBtn(L"8", L"8", 0, ButtonType::Numeric, 228, 112, 30, 30, L"8");
    addBtn(L"9", L"9", 0, ButtonType::Numeric, 260, 112, 30, 30, L"9");
    addBtn(L"BS", L"CMD_BACKSPACE", 4, ButtonType::Command, 297, 112, 30, 25, I18n::Tr(L"Удалить символ", L"Backspace"));
    addBtn(L"C", L"CMD_CLEAR", 4, ButtonType::Command, 329, 112, 30, 25, I18n::Tr(L"Очистить (Esc)", L"Clear (Esc)"));
    addBtn(L"4", L"4", 0, ButtonType::Numeric, 196, 144, 30, 30, L"4");
    addBtn(L"5", L"5", 0, ButtonType::Numeric, 228, 144, 30, 30, L"5");
    addBtn(L"6", L"6", 0, ButtonType::Numeric, 260, 144, 30, 30, L"6");
    addBtn(L"/", L"/", 5, ButtonType::Operator, 297, 144, 30, 22, I18n::Tr(L"Деление", L"Divide"));
    addBtn(L"^", L"^", 5, ButtonType::Operator, 329, 144, 30, 22, I18n::Tr(L"Степень", L"Power"));
    addBtn(L"1", L"1", 0, ButtonType::Numeric, 196, 176, 30, 30, L"1");
    addBtn(L"2", L"2", 0, ButtonType::Numeric, 228, 176, 30, 30, L"2");
    addBtn(L"3", L"3", 0, ButtonType::Numeric, 260, 176, 30, 30, L"3");
    addBtn(L"*", L"*", 5, ButtonType::Operator, 297, 168, 30, 22, I18n::Tr(L"Умножение", L"Multiply"));
    addBtn(L"-", L"-", 5, ButtonType::Operator, 329, 168, 30, 22, I18n::Tr(L"Вычитание", L"Subtract"));
    addBtn(L"0", L"0", 0, ButtonType::Numeric, 196, 208, 30, 30, L"0");
    addBtn(L".", L".", 0, ButtonType::Numeric, 228, 208, 19, 30, I18n::Tr(L"Точка", L"Decimal point"));
    addBtn(L"(", L"(", 0, ButtonType::Operator, 250, 208, 19, 30, I18n::Tr(L"Скобка (", L"Left paren ("));
    addBtn(L")", L")", 0, ButtonType::Operator, 271, 208, 19, 30, I18n::Tr(L"Скобка )", L"Right paren )"));
    addBtn(L"+", L"+", 5, ButtonType::Operator, 297, 192, 30, 46, I18n::Tr(L"Сложение", L"Add"));
    addBtn(L"=", L"CMD_ENTER", 4, ButtonType::Enter, 329, 192, 30, 46, I18n::Tr(L"Вычислить (Enter)", L"Evaluate (Enter)"));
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
