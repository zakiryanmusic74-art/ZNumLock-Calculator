#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include "Theme.h"
#include "../storage/Settings.h"

namespace UI {

enum class ButtonType {
    Numeric,
    Operator,
    Function,
    Memory,
    Command,
    Enter
};

struct KeyButton {
    int id = 0;
    std::wstring caption;
    std::wstring invCaption;
    std::wstring hypCaption;
    std::wstring invHypCaption;
    std::wstring actionText;
    int tag = 0; // 0=insert, 1=function, 2=post-op, 3/5=op, 4=command
    ButtonType type = ButtonType::Numeric;
    std::wstring tooltip;
    RECT rect = {0, 0, 0, 0};
    bool active = false;
};

class Keypad {
public:
    Keypad();

    void SetView(Storage::ViewMode view, float scale = 1.25f);
    Storage::ViewMode GetView() const { return m_view; }
    float GetScale() const { return m_scale; }

    const KeyButton* HitTest(int x, int y) const;
    void SetHover(int id);
    int GetHover() const { return m_hoverId; }
    void SetPressed(int id);
    int GetPressed() const { return m_pressedId; }

    void Draw(HDC hdc, const ThemeColors& colors, HFONT hFont, bool inv, bool hyp, 
              bool autoInsert, bool autoClip, bool autoExec);

    std::wstring GetDisplayCaption(const KeyButton& btn, bool inv, bool hyp) const;
    const std::vector<KeyButton>& GetButtons() const { return m_buttons; }

private:
    void InitEngineeringWithHistory();
    void InitEngineering();
    void InitSimple();
    void InitProgrammer();
    void InitStatistical();
    void InitFinancial();
    void InitConverter();

    Storage::ViewMode m_view = Storage::ViewMode::EngineeringWithHistory;
    float m_scale = 1.25f;
    std::vector<KeyButton> m_buttons;
    int m_hoverId = -1;
    int m_pressedId = -1;
};

} // namespace UI
