#pragma once

#include <LumaKit/Text/String.h>
#include <Windows.h>

namespace LUI
{
    class Clipboard final
    {
    public:
        // CF_UNICODETEXT. True only after Windows accepted ownership of the buffer.
        static bool SetText(HWND owner, const LKT::String& text) noexcept;
    };
}
