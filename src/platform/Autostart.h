#pragma once

#include <string>

namespace Platform {

class Autostart {
public:
    static bool IsEnabled();
    static bool SetEnabled(bool enable, std::wstring& outError);
};

} // namespace Platform
