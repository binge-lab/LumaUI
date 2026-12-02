#include <LumaUI/Platform/ToolTip.h>
#include <CommCtrl.h>

#pragma comment(lib, "comctl32.lib")

namespace LUI
{
    ToolTip::~ToolTip()
    {
        if (m_tooltip)
            ::DestroyWindow(m_tooltip);
    }

    bool ToolTip::Initialize(HWND owner)
    {
        if (m_tooltip)
            return true;
        if (!owner)
            return false;
        INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_WIN95_CLASSES};
        ::InitCommonControlsEx(&controls);
        m_owner = owner;
        m_tooltip = ::CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                                      TOOLTIPS_CLASSW,
                                      nullptr,
                                      WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      owner,
                                      nullptr,
                                      ::GetModuleHandleW(nullptr),
                                      nullptr);
        if (!m_tooltip)
            return false;
        ::SetWindowPos(m_tooltip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        return true;
    }

    void ToolTip::Show(const LKT::String& text, int screenX, int screenY)
    {
        if (!m_tooltip || !m_owner)
            return;
        Hide();
        if (text.IsEmpty())
            return;
        TOOLINFOW tool{};
        // A host without a Common-Controls v6 manifest uses the legacy control.
        // All fields needed by tracking tips fit the v2 structure; using the
        // newest SDK sizeof(TOOLINFOW) can make legacy TTM_ADDTOOLW fail.
        tool.cbSize = TTTOOLINFOW_V2_SIZE;
        tool.uFlags = TTF_TRACK | TTF_ABSOLUTE;
        tool.hwnd = m_owner;
        tool.uId = 1;
        ::SendMessageW(m_tooltip, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
        m_text = text;
        tool.lpszText = const_cast<wchar_t*>(m_text.CStr());
        if (!::SendMessageW(m_tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool)))
            return;
        ::SendMessageW(m_tooltip, TTM_TRACKPOSITION, 0, MAKELPARAM(screenX + 14, screenY + 20));
        ::SendMessageW(m_tooltip, TTM_TRACKACTIVATE, TRUE, reinterpret_cast<LPARAM>(&tool));
    }

    void ToolTip::Hide()
    {
        if (!m_tooltip || !m_owner)
            return;
        TOOLINFOW tool{};
        tool.cbSize = TTTOOLINFOW_V2_SIZE;
        tool.uFlags = TTF_TRACK | TTF_ABSOLUTE;
        tool.hwnd = m_owner;
        tool.uId = 1;
        ::SendMessageW(m_tooltip, TTM_TRACKACTIVATE, FALSE, reinterpret_cast<LPARAM>(&tool));
    }
}
