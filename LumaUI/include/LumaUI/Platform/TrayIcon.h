#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>
#include <Windows.h>

namespace LUI
{
    class Application;

    class TrayIcon final : private LKT::NonCopyable
    {
    public:
        typedef void (*EventHandler)(TrayIcon& sender, unsigned int mouseMessage, void* context);
        typedef void (*MenuCommandHandler)(TrayIcon& sender, unsigned int commandId, void* context);

        TrayIcon() = default;
        ~TrayIcon();

        bool Create(HICON icon, const LKT::String& toolTip);
        bool CreateFromResource(HINSTANCE instance, int resourceId, const LKT::String& toolTip);
        void Remove();
        bool SetToolTip(const LKT::String& text);
        bool ShowBalloon(const LKT::String& title, const LKT::String& text, unsigned int flags = 1);

        void SetEventHandler(EventHandler handler, void* context = nullptr) noexcept
        {
            m_handler = handler;
            m_context = context;
        }

        bool IsCreated() const noexcept
        {
            return m_added;
        }

        // Built-in tray context menu. A populated menu is shown automatically on right-click.
        bool AddMenuItem(unsigned int id, const LKT::String& text, bool enabled = true);

        bool AddMenuItem(unsigned int id, const wchar_t* text, bool enabled = true)
        {
            return AddMenuItem(id, LKT::String(text), enabled);
        }

        bool AddMenuSeparator();
        void ClearMenu();

        void SetMenuCommandHandler(MenuCommandHandler handler, void* context = nullptr) noexcept
        {
            m_menuHandler = handler;
            m_menuContext = context;
        }

        bool ShowMenu();

        // Flashes by alternating the real tray icon with a transparent icon. Uses the
        // application's existing 10 ms Master Timer; no private Win32 timer is created.
        bool StartFlashing(unsigned int intervalMs = 420, unsigned int cycles = 0);
        void StopFlashing();

        bool IsFlashing() const noexcept
        {
            return m_flashing;
        }

    private:
        friend class Application;

        struct MenuItem
        {
            unsigned int id = 0;
            LKT::String text;
            bool enabled = true;
            bool separator = false;
        };

        static const unsigned int CallbackMessage = WM_APP + 0x51;
        static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
        LRESULT WndProc(UINT message, WPARAM wParam, LPARAM lParam);
        bool EnsureWindow();
        bool Update(unsigned long flags);
        bool UpdateIcon(HICON icon);
        HICON EnsureTransparentIcon();
        void OnMasterTimer(ULONGLONG now);

        HWND m_window = nullptr;
        HICON m_icon = nullptr;
        HICON m_transparentIcon = nullptr;
        bool m_ownsIcon = false;
        bool m_added = false;
        LKT::String m_toolTip;
        EventHandler m_handler = nullptr;
        void* m_context = nullptr;
        LKT::PointerArray m_menuItems;
        MenuCommandHandler m_menuHandler = nullptr;
        void* m_menuContext = nullptr;
        bool m_flashing = false;
        bool m_flashShowingRealIcon = true;
        unsigned int m_flashIntervalMs = 420;
        unsigned int m_flashTogglesRemaining = 0;
        ULONGLONG m_flashDueTick = 0;
    };
}
