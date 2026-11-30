#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaKit/Text/String.h>
#include <Windows.h>

namespace LUI
{
    class ToolTip final : private LKT::NonCopyable
    {
    public:
        ToolTip() = default;
        ~ToolTip();
        bool Initialize(HWND owner);
        void Show(const LKT::String& text, int screenX, int screenY);
        void Hide();

    private:
        HWND m_owner = nullptr;
        HWND m_tooltip = nullptr;
        LKT::String m_text;
    };
}
