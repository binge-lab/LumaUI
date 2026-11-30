#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class Navigation;
    enum class NavigationItemType
    {
        Item,
        SubMenu,
        Group,
        Divider
    };
    enum class NavigationTheme
    {
        Inherit,
        Light,
        Dark
    };

    // Data, not an HWND or a visual child. Owned exclusively by Navigation.
    // Keys are immutable and unique within one Navigation. All mutation is UI-thread-only.
    class NavigationItem final
    {
    public:
        const LKT::String& Key() const noexcept
        {
            return m_key;
        }

        const LKT::String& Label() const noexcept
        {
            return m_label;
        }

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        const LKT::String& Extra() const noexcept
        {
            return m_extra;
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        NavigationItemType Type() const noexcept
        {
            return m_type;
        }

        NavigationItem* Parent() const noexcept
        {
            return m_parent;
        }

        LKT::usize ChildCount() const noexcept
        {
            return m_children.Count();
        }

        const NavigationItem* ChildAt(LKT::usize index) const noexcept;

        bool Enabled() const noexcept
        {
            return m_enabled;
        }

        bool Danger() const noexcept
        {
            return m_danger;
        }

        bool Selectable() const noexcept
        {
            return m_selectable;
        }

        bool Selected() const noexcept
        {
            return m_selected;
        }

        bool Dashed() const noexcept
        {
            return m_dashed;
        }

        NavigationTheme Theme() const noexcept
        {
            return m_theme;
        }

        void SetLabel(const LKT::String& value);
        void SetIcon(const LKT::String& value);
        void SetExtra(const LKT::String& value);
        void SetTitle(const LKT::String& value);
        void SetEnabled(bool value);
        void SetDanger(bool value);
        void SetSelectable(bool value);
        void SetDashed(bool value);
        void SetTheme(NavigationTheme value);

    private:
        friend class Navigation;
        NavigationItem() = default;
        ~NavigationItem() = default;
        NavigationItem(const NavigationItem&) = delete;
        NavigationItem& operator=(const NavigationItem&) = delete;
        bool CanEdit() const noexcept;
        void Changed(bool layout);
        Navigation* m_owner = nullptr;
        NavigationItem* m_parent = nullptr;
        LKT::PointerArray m_children; // borrowed pointers; owner has the single owning array
        LKT::String m_key, m_label, m_icon, m_extra, m_title;
        NavigationItemType m_type = NavigationItemType::Item;
        NavigationTheme m_theme = NavigationTheme::Inherit;
        unsigned int m_command = 0;
        wchar_t m_accessKey = 0;
        bool m_enabled = true, m_danger = false, m_selectable = true;
        bool m_selected = false, m_open = false, m_dashed = false;
    };
}
