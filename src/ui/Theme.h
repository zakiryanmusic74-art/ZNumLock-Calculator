#pragma once

#include <windows.h>
#include "../storage/Settings.h"

namespace UI {

struct ThemeColors {
    COLORREF bgMain;
    COLORREF bgPanel;
    COLORREF bgEdit;
    COLORREF textPrimary;
    COLORREF textSecondary;
    COLORREF textResult;
    COLORREF textAccent;
    COLORREF btnNormal;     // Numeric keys
    COLORREF btnHover;
    COLORREF btnPress;
    COLORREF btnOperator;
    COLORREF btnFunction;
    COLORREF btnEnter;
    COLORREF border;
};

class Theme {
public:
    static ThemeColors GetColors(Storage::ThemeType type) {
        ThemeColors c = {};
        switch (type) {
            case Storage::ThemeType::DarkEngineering:
                c.bgMain = RGB(24, 27, 34);          // Deep sleek slate
                c.bgPanel = RGB(30, 35, 45);
                c.bgEdit = RGB(16, 19, 25);          // Seamless dark display
                c.textPrimary = RGB(245, 248, 252);
                c.textSecondary = RGB(140, 152, 170);
                c.textResult = RGB(0, 230, 168);     // Emerald glow
                c.textAccent = RGB(56, 189, 248);
                c.btnNormal = RGB(38, 44, 56);
                c.btnHover = RGB(50, 58, 74);
                c.btnPress = RGB(65, 75, 96);
                c.btnOperator = RGB(28, 52, 78);
                c.btnFunction = RGB(25, 36, 52);
                c.btnEnter = RGB(0, 150, 110);
                c.border = RGB(45, 52, 68);
                break;

            case Storage::ThemeType::SlateBlue:
                c.bgMain = RGB(20, 26, 38);
                c.bgPanel = RGB(26, 34, 50);
                c.bgEdit = RGB(15, 20, 30);
                c.textPrimary = RGB(240, 246, 254);
                c.textSecondary = RGB(130, 150, 180);
                c.textResult = RGB(52, 211, 153);
                c.textAccent = RGB(56, 189, 248);
                c.btnNormal = RGB(36, 48, 70);
                c.btnHover = RGB(48, 64, 92);
                c.btnPress = RGB(60, 80, 114);
                c.btnOperator = RGB(28, 38, 56);
                c.btnFunction = RGB(24, 32, 48);
                c.btnEnter = RGB(14, 165, 233);
                c.border = RGB(40, 54, 80);
                break;

            case Storage::ThemeType::ClassicAuthentic:
            default:
                // Authentic Windows NumLock Calculator colors
                c.bgMain = RGB(236, 233, 216);      // Classic warm ButtonFace
                c.bgPanel = RGB(245, 244, 238);
                c.bgEdit = RGB(255, 255, 255);       // Pure white edit box
                c.textPrimary = RGB(0, 0, 0);        // Deep crisp black
                c.textSecondary = RGB(70, 70, 80);
                c.textResult = RGB(0, 0, 160);       // Classic blue result
                c.textAccent = RGB(0, 50, 130);
                c.btnNormal = RGB(245, 245, 245);
                c.btnHover = RGB(230, 240, 255);
                c.btnPress = RGB(210, 225, 245);
                c.btnOperator = RGB(235, 240, 248);
                c.btnFunction = RGB(235, 238, 245);
                c.btnEnter = RGB(220, 235, 255);
                c.border = RGB(160, 165, 175);
                break;
        }
        return c;
    }
};

} // namespace UI
