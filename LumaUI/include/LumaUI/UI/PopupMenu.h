#pragma once

#include <LumaUI/Graphics/Geometry.h>
#include <LumaUI/Core/Theme.h>
#include <LumaUI/Core/Events.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class Window;
    class UIElement;
    class PopupMenu;
    enum class PopupMenuPlacement
    {
        Top,
        Right,
        Bottom,
        Left
    };

    struct PopupMenuItem
    {
        unsigned int id = 0;
        LKT::String text;
        LKT::String icon;
        LKT::String shortcutText;
        wchar_t accessKey = 0;
        bool enabled = true;
        bool separator = false;
        bool selected = false, danger = false, groupHeading = false, dashed = false;
        PopupMenu* submenu = nullptr;
    };

    // Windowless hierarchical popup menu. Submenus are owned by their parent item and
    // are independently placed/clipped in the same Window popup layer, so no
    // HMENU or extra HWND is required even for deep menu trees.
    class PopupMenu final
    {
    public:
        typedef void (*CommandHandler)(unsigned int commandId, void* context);
        // Optional navigation extensions. Default menus retain their previous behavior.
        typedef void (*PathChangedHandler)(const unsigned int* subMenuIds, int count, void* context);
        typedef void (*RootKeyHandler)(KeyEventArgs& args, void* context);

        void SetPathChangedHandler(PathChangedHandler value, void* context = nullptr) noexcept
        {
            m_pathHandler = value;
            m_pathContext = context;
        }

        void SetRootKeyHandler(RootKeyHandler value, void* context = nullptr) noexcept
        {
            m_rootKey = value;
            m_rootKeyContext = context;
        }

        PathChangedHandler PathHandler() const noexcept
        {
            return m_pathHandler;
        }

        void* PathContext() const noexcept
        {
            return m_pathContext;
        }

        RootKeyHandler RootKey() const noexcept
        {
            return m_rootKey;
        }

        void* RootKeyContext() const noexcept
        {
            return m_rootKeyContext;
        }

        void SetPalette(const ThemePalette& value) noexcept
        {
            m_palette = value;
            m_hasPalette = true;
        }

        void SetLeadingAlignment(bool value) noexcept
        {
            m_leadingAlignment = value;
        }

        bool LeadingAlignment() const noexcept
        {
            return m_leadingAlignment;
        }

        bool HasPalette() const noexcept
        {
            return m_hasPalette;
        }

        const ThemePalette& Palette() const noexcept
        {
            return m_palette;
        }

        void SetSubMenuBehavior(bool click, unsigned int openMs, unsigned int closeMs) noexcept
        {
            m_subMenuClick = click;
            m_openDelay = openMs;
            m_closeDelay = closeMs;
        }

        bool SubMenuClick() const noexcept
        {
            return m_subMenuClick;
        }

        unsigned int SubMenuOpenDelay() const noexcept
        {
            return m_openDelay;
        }

        unsigned int SubMenuCloseDelay() const noexcept
        {
            return m_closeDelay;
        }

        bool SetItemPresentation(
            LKT::usize index, bool selected, bool danger, bool groupHeading = false, bool dashed = false);
        bool AddGroupLabel(const LKT::String& text);

        PopupMenu() = default;
        ~PopupMenu();
        PopupMenu(const PopupMenu&) = delete;
        PopupMenu& operator=(const PopupMenu&) = delete;

        bool AddItem(unsigned int id, const LKT::String& text, bool enabled = true);
        bool AddItem(unsigned int id,
                     const LKT::String& text,
                     const LKT::String& icon,
                     const LKT::String& shortcutText = LKT::String(),
                     bool enabled = true);

        bool AddItem(unsigned int id, const wchar_t* text, bool enabled = true)
        {
            return AddItem(id, LKT::String(text), enabled);
        }

        bool AddItem(unsigned int id,
                     const wchar_t* text,
                     const wchar_t* icon,
                     const wchar_t* shortcutText = L"",
                     bool enabled = true)
        {
            return AddItem(id, LKT::String(text), LKT::String(icon), LKT::String(shortcutText), enabled);
        }

        bool AddSeparator();

        // Creates an owned child menu and returns it for further population.
        // Returns nullptr when allocation/list insertion fails.
        PopupMenu* AddSubMenu(const LKT::String& text, bool enabled = true);

        PopupMenu* AddSubMenu(const wchar_t* text, bool enabled = true)
        {
            return AddSubMenu(LKT::String(text), enabled);
        }

        PopupMenu* AddSubMenu(unsigned int id, const LKT::String& text, bool enabled = true);
        PopupMenu* AddSubMenu(unsigned int id, const LKT::String& text, const LKT::String& icon, bool enabled = true);

        PopupMenu* AddSubMenu(unsigned int id, const wchar_t* text, bool enabled = true)
        {
            return AddSubMenu(id, LKT::String(text), enabled);
        }

        PopupMenu* AddSubMenu(unsigned int id, const wchar_t* text, const wchar_t* icon, bool enabled = true)
        {
            return AddSubMenu(id, LKT::String(text), LKT::String(icon), enabled);
        }

        void Clear();

        LKT::usize ItemCount() const noexcept
        {
            return m_items.Count();
        }

        const PopupMenuItem* ItemAt(LKT::usize index) const noexcept;
        int MaximumDepth() const noexcept;

        // The menu is rendered in the owner's visual popup layer. No HWND/HMENU is created.
        // popupOwner is optional and is used to restore focus when the popup closes.
        // Point-anchored menus open down/right when possible. If that side does not
        // fit, flip up/left with the bottom/right edge on the original point, then
        // clamp only when neither side fits. Only the root menu determines this fit.
        bool ShowAtCursor(Window& owner,
                          CommandHandler handler,
                          void* context = nullptr,
                          UIElement* popupOwner = nullptr) const;
        bool Show(Window& owner,
                  Point clientOrigin,
                  CommandHandler handler,
                  void* context = nullptr,
                  UIElement* popupOwner = nullptr,
                  bool preserveOwnerFocus = false) const;
        // Places the popup adjacent to an anchor rectangle, flips if needed, and stays inside the
        // Window popup layer. Useful for floating Button, context affordances and split buttons.
        bool ShowAdjacent(Window& owner,
                          const Rect& anchor,
                          PopupMenuPlacement placement,
                          CommandHandler handler,
                          void* context = nullptr,
                          UIElement* popupOwner = nullptr,
                          float gap = 8.0f) const;

    private:
        LKT::PointerArray m_items;
        ThemePalette m_palette{};
        bool m_hasPalette = false, m_subMenuClick = false, m_leadingAlignment = false;
        unsigned int m_openDelay = 0, m_closeDelay = 0;
        PathChangedHandler m_pathHandler = nullptr;
        void* m_pathContext = nullptr;
        RootKeyHandler m_rootKey = nullptr;
        void* m_rootKeyContext = nullptr;
    };
}
