#include <LumaUI/Platform/TrayIcon.h>
#include <LumaUI/Core/Application.h>
#include <Shellapi.h>
#include <wchar.h>

#pragma comment(lib, "shell32.lib")

namespace
{
    const wchar_t* TrayClassName = L"LumaUI.TrayIcon.v1187";
}

namespace LUI
{
    TrayIcon::~TrayIcon()
    {
        StopFlashing();
        if (Application::Current())
            Application::Current()->UnregisterTrayIcon(this);
        Remove();
        ClearMenu();
        if (m_window)
            ::DestroyWindow(m_window);
        if (m_ownsIcon && m_icon)
            ::DestroyIcon(m_icon);
        if (m_transparentIcon)
            ::DestroyIcon(m_transparentIcon);
    }

    bool TrayIcon::EnsureWindow()
    {
        if (m_window && ::IsWindow(m_window))
            return true;
        m_window = nullptr;

        HINSTANCE instance = ::GetModuleHandleW(nullptr);
        if (!instance)
            return false;

        WNDCLASSEXW existing{};
        existing.cbSize = sizeof(existing);
        if (!::GetClassInfoExW(instance, TrayClassName, &existing))
        {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = &TrayIcon::StaticWndProc;
            wc.hInstance = instance;
            wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
            wc.lpszClassName = TrayClassName;
            if (!::RegisterClassExW(&wc))
                return false;
        }

        // CreateWindowExW sends WM_NCCREATE/WM_CREATE before it returns. StaticWndProc
        // therefore installs both GWLP_USERDATA and m_window from the real HWND during
        // WM_NCCREATE; do not rely on the assignment below being visible to WndProc yet.
        HWND hwnd = ::CreateWindowExW(
            WS_EX_TOOLWINDOW, TrayClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);
        if (!hwnd)
        {
            m_window = nullptr;
            return false;
        }
        m_window = hwnd;
        return true;
    }

    bool TrayIcon::Create(HICON icon, const LKT::String& toolTip)
    {
        if (!icon || !EnsureWindow())
            return false;
        Remove();
        if (m_ownsIcon && m_icon)
            ::DestroyIcon(m_icon);
        m_icon = icon;
        m_ownsIcon = false;
        m_toolTip = toolTip;
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = 1;
        data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        data.uCallbackMessage = CallbackMessage;
        data.hIcon = m_icon;
        ::wcsncpy_s(data.szTip, m_toolTip.CStr(), _TRUNCATE);
        m_added = ::Shell_NotifyIconW(NIM_ADD, &data) != FALSE;
        if (m_added)
        {
            data.uVersion = NOTIFYICON_VERSION_4;
            ::Shell_NotifyIconW(NIM_SETVERSION, &data);
            if (Application::Current())
                Application::Current()->RegisterTrayIcon(this);
        }
        return m_added;
    }

    bool TrayIcon::CreateFromResource(HINSTANCE instance, int resourceId, const LKT::String& toolTip)
    {
        HICON icon = static_cast<HICON>(::LoadImageW(instance,
                                                     MAKEINTRESOURCEW(resourceId),
                                                     IMAGE_ICON,
                                                     ::GetSystemMetrics(SM_CXSMICON),
                                                     ::GetSystemMetrics(SM_CYSMICON),
                                                     LR_DEFAULTCOLOR));
        if (!icon)
            return false;
        const bool result = Create(icon, toolTip);
        if (result)
            m_ownsIcon = true;
        else
            ::DestroyIcon(icon);
        return result;
    }

    void TrayIcon::Remove()
    {
        StopFlashing();
        if (Application::Current())
            Application::Current()->UnregisterTrayIcon(this);
        if (!m_added || !m_window)
            return;
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = 1;
        ::Shell_NotifyIconW(NIM_DELETE, &data);
        m_added = false;
    }

    bool TrayIcon::SetToolTip(const LKT::String& text)
    {
        m_toolTip = text;
        return Update(NIF_TIP);
    }

    bool TrayIcon::ShowBalloon(const LKT::String& title, const LKT::String& text, unsigned int flags)
    {
        if (!m_added || !m_window)
            return false;
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = 1;
        data.uFlags = NIF_INFO;
        data.dwInfoFlags = flags;
        ::wcsncpy_s(data.szInfoTitle, title.CStr(), _TRUNCATE);
        ::wcsncpy_s(data.szInfo, text.CStr(), _TRUNCATE);
        return ::Shell_NotifyIconW(NIM_MODIFY, &data) != FALSE;
    }

    bool TrayIcon::AddMenuItem(unsigned int id, const LKT::String& text, bool enabled)
    {
        MenuItem* item = new MenuItem();
        item->id = id;
        item->text = text;
        item->enabled = enabled;
        if (!m_menuItems.Add(item))
        {
            delete item;
            return false;
        }
        return true;
    }

    bool TrayIcon::AddMenuSeparator()
    {
        MenuItem* item = new MenuItem();
        item->separator = true;
        if (!m_menuItems.Add(item))
        {
            delete item;
            return false;
        }
        return true;
    }

    void TrayIcon::ClearMenu()
    {
        for (LKT::usize i = 0; i < m_menuItems.Count(); ++i)
            delete static_cast<MenuItem*>(m_menuItems.At(i));
        m_menuItems.Clear();
    }

    bool TrayIcon::ShowMenu()
    {
        if (!m_added || m_menuItems.IsEmpty())
            return false;
        HMENU menu = ::CreatePopupMenu();
        if (!menu)
            return false;
        for (LKT::usize i = 0; i < m_menuItems.Count(); ++i)
        {
            const MenuItem* item = static_cast<const MenuItem*>(m_menuItems.At(i));
            if (!item)
                continue;
            if (item->separator)
                ::AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            else
                ::AppendMenuW(menu, MF_STRING | (item->enabled ? MF_ENABLED : MF_GRAYED), item->id, item->text.CStr());
        }
        POINT point{};
        ::GetCursorPos(&point);
        // Microsoft documents SetForegroundWindow + WM_NULL for notification-area
        // context menus; otherwise the popup can remain stuck after losing focus.
        ::SetForegroundWindow(m_window);
        const UINT command = ::TrackPopupMenu(
            menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, point.x, point.y, 0, m_window, nullptr);
        ::DestroyMenu(menu);
        if (command && m_menuHandler)
            m_menuHandler(*this, command, m_menuContext);
        ::PostMessageW(m_window, WM_NULL, 0, 0);
        return command != 0;
    }

    HICON TrayIcon::EnsureTransparentIcon()
    {
        if (m_transparentIcon)
            return m_transparentIcon;
        const int width = ::GetSystemMetrics(SM_CXSMICON);
        const int height = ::GetSystemMetrics(SM_CYSMICON);
        BITMAPV5HEADER header{};
        header.bV5Size = sizeof(header);
        header.bV5Width = width;
        header.bV5Height = -height;
        header.bV5Planes = 1;
        header.bV5BitCount = 32;
        header.bV5Compression = BI_BITFIELDS;
        header.bV5RedMask = 0x00FF0000;
        header.bV5GreenMask = 0x0000FF00;
        header.bV5BlueMask = 0x000000FF;
        header.bV5AlphaMask = 0xFF000000;
        void* bits = nullptr;
        HDC dc = ::GetDC(nullptr);
        HBITMAP color =
            ::CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &bits, nullptr, 0);
        ::ReleaseDC(nullptr, dc);
        if (!color)
            return nullptr;
        if (bits)
            ::ZeroMemory(bits, static_cast<SIZE_T>(width) * height * 4u);
        HBITMAP mask = ::CreateBitmap(width, height, 1, 1, nullptr);
        ICONINFO info{};
        info.fIcon = TRUE;
        info.hbmColor = color;
        info.hbmMask = mask;
        m_transparentIcon = ::CreateIconIndirect(&info);
        ::DeleteObject(mask);
        ::DeleteObject(color);
        return m_transparentIcon;
    }

    bool TrayIcon::StartFlashing(unsigned int intervalMs, unsigned int cycles)
    {
        if (!m_added || !Application::Current() || !EnsureTransparentIcon())
            return false;
        m_flashIntervalMs = intervalMs < 80u ? 80u : intervalMs;
        m_flashTogglesRemaining = cycles == 0 ? 0u : cycles * 2u;
        m_flashShowingRealIcon = true;
        m_flashDueTick = ::GetTickCount64() + m_flashIntervalMs;
        m_flashing = true;
        Application::Current()->RegisterTrayIcon(this);
        return true;
    }

    void TrayIcon::StopFlashing()
    {
        if (!m_flashing)
            return;
        m_flashing = false;
        m_flashDueTick = 0;
        m_flashTogglesRemaining = 0;
        m_flashShowingRealIcon = true;
        if (m_added && m_icon)
            UpdateIcon(m_icon);
    }

    void TrayIcon::OnMasterTimer(ULONGLONG now)
    {
        if (!m_flashing || !m_added || now < m_flashDueTick)
            return;
        m_flashShowingRealIcon = !m_flashShowingRealIcon;
        UpdateIcon(m_flashShowingRealIcon ? m_icon : EnsureTransparentIcon());
        m_flashDueTick = now + m_flashIntervalMs;
        if (m_flashTogglesRemaining > 0)
        {
            --m_flashTogglesRemaining;
            if (m_flashTogglesRemaining == 0)
                StopFlashing();
        }
    }

    bool TrayIcon::UpdateIcon(HICON icon)
    {
        if (!m_added || !m_window || !icon)
            return false;
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = 1;
        data.uFlags = NIF_ICON;
        data.hIcon = icon;
        return ::Shell_NotifyIconW(NIM_MODIFY, &data) != FALSE;
    }

    bool TrayIcon::Update(unsigned long flags)
    {
        if (!m_added || !m_window)
            return false;
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = 1;
        data.uFlags = flags;
        if (flags & NIF_TIP)
            ::wcsncpy_s(data.szTip, m_toolTip.CStr(), _TRUNCATE);
        if (flags & NIF_ICON)
            data.hIcon = m_icon;
        return ::Shell_NotifyIconW(NIM_MODIFY, &data) != FALSE;
    }

    LRESULT CALLBACK TrayIcon::StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        TrayIcon* self = reinterpret_cast<TrayIcon*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE)
        {
            CREATESTRUCTW* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = create ? static_cast<TrayIcon*>(create->lpCreateParams) : nullptr;
            if (!self)
                return FALSE;

            // CreateWindowExW has not returned yet, therefore EnsureWindow() has not
            // assigned its return value to m_window. Install the real HWND here before
            // any instance WndProc path can call DefWindowProcW(m_window, ...).
            self->m_window = hwnd;
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return TRUE;
        }
        return self ? self->WndProc(message, wParam, lParam) : ::DefWindowProcW(hwnd, message, wParam, lParam);
    }

    LRESULT TrayIcon::WndProc(UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == CallbackMessage)
        {
            const unsigned int mouseMessage = LOWORD(lParam);
            if (mouseMessage == WM_RBUTTONUP && !m_menuItems.IsEmpty())
                ShowMenu();
            if (m_handler)
                m_handler(*this, mouseMessage, m_context);
            return 0;
        }
        if (message == WM_NCDESTROY)
        {
            HWND hwnd = m_window;
            const LRESULT result = hwnd ? ::DefWindowProcW(hwnd, message, wParam, lParam) : 0;
            if (hwnd)
                ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            if (m_window == hwnd)
                m_window = nullptr;
            return result;
        }
        return m_window ? ::DefWindowProcW(m_window, message, wParam, lParam) : 0;
    }
}
