#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaUI/UI/UIElement.h>

namespace LUI
{
    namespace
    {
        const wchar_t* SystemMenuIcon(unsigned int command) noexcept
        {
            switch (command)
            {
                case SC_RESTORE: return L"WindowRestore";
                case SC_MINIMIZE: return L"WindowMinimize";
                case SC_MAXIMIZE: return L"WindowMaximize";
                case SC_CLOSE: return L"Close";
                default: return L"";
            }
        }

        bool SystemCommandAvailable(const Window& window, unsigned int command) noexcept
        {
            const LONG_PTR style = ::GetWindowLongPtrW(window.Handle(), GWL_STYLE);
            const bool minimized = window.IsWindowMinimized();
            const bool maximized = window.IsWindowMaximized();
            switch (command)
            {
                case SC_RESTORE: return minimized || maximized;
                case SC_MOVE: return !minimized && !maximized;
                case SC_SIZE: return !minimized && !maximized && (style & WS_THICKFRAME) != 0;
                case SC_MINIMIZE: return !minimized && (style & WS_MINIMIZEBOX) != 0;
                case SC_MAXIMIZE: return !maximized && (style & WS_MAXIMIZEBOX) != 0;
                default: return true;
            }
        }

        void RefreshSystemMenuState(const Window& window, HMENU nativeMenu)
        {
            const unsigned int commands[] = {SC_RESTORE, SC_MOVE, SC_SIZE, SC_MINIMIZE, SC_MAXIMIZE};
            for (unsigned int command : commands)
                ::EnableMenuItem(nativeMenu, command,
                                 MF_BYCOMMAND | (SystemCommandAvailable(window, command) ? MF_ENABLED : MF_GRAYED));
            // SC_CLOSE and application-added entries retain the application's policy.
        }

        bool CopySystemMenu(PopupMenu& destination, HMENU source, int depth)
        {
            // Match the existing windowless presenter's supported hierarchy depth.
            if (depth >= 16)
                return false;
            const int count = ::GetMenuItemCount(source);
            if (count < 0)
                return false;
            for (int index = 0; index < count; ++index)
            {
                MENUITEMINFOW info{};
                info.cbSize = sizeof(info);
                info.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_STRING;
                if (!::GetMenuItemInfoW(source, static_cast<UINT>(index), TRUE, &info))
                    return false;
                if ((info.fType & MFT_SEPARATOR) != 0)
                {
                    if (!destination.AddSeparator())
                        return false;
                    continue;
                }

                LKT::String text;
                text.Resize(info.cch);
                info.dwTypeData = text.Data();
                ++info.cch;
                if (!::GetMenuItemInfoW(source, static_cast<UINT>(index), TRUE, &info))
                    return false;
                text.Resize(info.cch);
                // Native owner-drawn/bitmap-only items have no portable text representation.
                // Text-bearing custom items remain fully usable in the LumaUI presenter.
                if (text.IsEmpty())
                    continue;
                LKT::String shortcut;
                for (LKT::usize character = 0; character < text.Length(); ++character)
                {
                    if (text[character] != L'\t')
                        continue;
                    shortcut = text.SubString(character + 1);
                    text.Resize(character);
                    break;
                }

                const bool enabled = (info.fState & (MFS_DISABLED | MFS_GRAYED)) == 0;
                const bool checked = (info.fState & MFS_CHECKED) != 0;
                const wchar_t* icon = checked ? L"Check" : SystemMenuIcon(info.wID);
                if (info.hSubMenu)
                {
                    PopupMenu* child = destination.AddSubMenu(info.wID, text, icon, enabled);
                    if (!child || !CopySystemMenu(*child, info.hSubMenu, depth + 1))
                        return false;
                }
                else if (!destination.AddItem(info.wID, text, icon, shortcut, enabled))
                    return false;
                destination.SetItemPresentation(destination.ItemCount() - 1, checked, false);
            }
            return true;
        }

        bool SystemMenuCommandEnabled(HMENU source, unsigned int command, int depth)
        {
            if (!source || depth >= 16)
                return false;
            const int count = ::GetMenuItemCount(source);
            for (int index = 0; index < count; ++index)
            {
                MENUITEMINFOW info{};
                info.cbSize = sizeof(info);
                info.fMask = MIIM_STATE | MIIM_ID | MIIM_SUBMENU;
                if (!::GetMenuItemInfoW(source, static_cast<UINT>(index), TRUE, &info))
                    return false;
                const bool enabled = (info.fState & (MFS_DISABLED | MFS_GRAYED)) == 0;
                if (!info.hSubMenu && info.wID == command)
                    return enabled;
                if (enabled && info.hSubMenu && SystemMenuCommandEnabled(info.hSubMenu, command, depth + 1))
                    return true;
            }
            return false;
        }

        bool ContainsSystemMenuOwner(UIElement* root, const UIElement* owner)
        {
            if (root == owner)
                return true;
            if (!root)
                return false;
            for (LKT::usize index = 0; index < root->AutomationChildCount(); ++index)
                if (ContainsSystemMenuOwner(root->AutomationChildAt(index), owner))
                    return true;
            return false;
        }

        bool SystemMenuOwnerAttached(const Window& window, const UIElement* owner)
        {
            for (LKT::usize index = 0; index < window.AutomationRootCount(); ++index)
                if (ContainsSystemMenuOwner(window.AutomationRootAt(index), owner))
                    return true;
            return false;
        }

        void InvokeSystemMenuCommand(unsigned int command, void* context)
        {
            Window* window = static_cast<Window*>(context);
            if (!window || !window->CheckAccess() || !window->Handle() || !::IsWindow(window->Handle()) ||
                window->HasModal() ||
                (::GetWindowLongPtrW(window->Handle(), GWL_STYLE) & WS_SYSMENU) == 0 ||
                !SystemCommandAvailable(*window, command))
                return;
            HMENU nativeMenu = ::GetSystemMenu(window->Handle(), FALSE);
            if (!SystemMenuCommandEnabled(nativeMenu, command, 0))
                return;
            // PopupMenu queues its own close before this callback. The standard command
            // runs afterward, with no nested native menu loop and no borrowed stack state.
            ::PostMessageW(window->Handle(), WM_SYSCOMMAND, static_cast<WPARAM>(command), 0);
        }
    }

    void Window::ShowSystemMenu()
    {
        ShowSystemMenu({0.0f, CaptionHeight()}, nullptr);
    }

    void Window::ShowSystemMenu(Point clientPosition)
    {
        ShowSystemMenu(clientPosition, nullptr);
    }

    void Window::ShowSystemMenu(Point clientPosition, UIElement* owner)
    {
        if (!CheckAccess() || !m_hwnd || TopModalPanel() ||
            (::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_SYSMENU) == 0 ||
            (owner && owner->OwningWindow() != this))
            return;
        // A previous popup cannot be the lifetime owner of its replacement.
        for (UIElement* node = owner; node; node = node->Parent())
        {
            if (node == m_popup)
            {
                owner = nullptr;
                break;
            }
        }
        if (m_popup)
            ClosePopupNow(true);
        if (m_popup)
            return; // Preserve a popup opened by the previous owner's close notification.
        CancelToolTip();
        CancelPointerCapture();
        if (::GetCapture() == m_hwnd)
            ::ReleaseCapture();

        HMENU nativeMenu = ::GetSystemMenu(m_hwnd, FALSE);
        if (!nativeMenu)
            return;
        RefreshSystemMenuState(*this, nativeMenu);
        // These notifications preserve application updates to its system-menu data;
        // only LumaUI renders the resulting snapshot.
        ::SendMessageW(m_hwnd, WM_INITMENU, reinterpret_cast<WPARAM>(nativeMenu), 0);
        if (!m_hwnd || !::IsWindow(m_hwnd) || TopModalPanel() || m_popup)
            return;
        nativeMenu = ::GetSystemMenu(m_hwnd, FALSE);
        if (!nativeMenu)
            return;
        ::SendMessageW(m_hwnd, WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(nativeMenu), MAKELPARAM(0, TRUE));
        if (!m_hwnd || !::IsWindow(m_hwnd) || TopModalPanel() || m_popup)
            return;
        nativeMenu = ::GetSystemMenu(m_hwnd, FALSE);
        PopupMenu menu;
        if (!nativeMenu || !CopySystemMenu(menu, nativeMenu, 0) || menu.ItemCount() == 0)
            return;
        ::SetForegroundWindow(m_hwnd);
        // Initialization callbacks may replace the visual tree or change focus.
        // Compare identities in the live tree before dereferencing a requested owner.
        if (owner && !SystemMenuOwnerAttached(*this, owner))
            return;
        if (!owner)
            owner = m_focused;
        menu.Show(*this, clientPosition, &InvokeSystemMenuCommand, this, owner);
        RequestPointerRefresh();
    }
}
