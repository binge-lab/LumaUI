#include <LumaUI/UI/NavigationItem.h>
#include <LumaUI/UI/Navigation.h>
#include "MenuText.h"

namespace LUI
{
    const NavigationItem* NavigationItem::ChildAt(LKT::usize index) const noexcept
    {
        return static_cast<const NavigationItem*>(m_children.At(index));
    }

    bool NavigationItem::CanEdit() const noexcept
    {
        return m_owner && m_owner->CheckAccess();
    }

    void NavigationItem::Changed(bool layout)
    {
        if (m_owner)
            m_owner->ItemChanged(layout);
    }

    void NavigationItem::SetLabel(const LKT::String& value)
    {
        if (!CanEdit())
            return;
        LKT::String text;
        const wchar_t key = MenuText::ParseMenuText(value, text);
        if (m_label == text && m_accessKey == key)
            return;
        m_label = text;
        m_accessKey = key;
        Changed(true);
    }

    void NavigationItem::SetIcon(const LKT::String& value)
    {
        if (!CanEdit() || m_icon == value)
            return;
        m_icon = value;
        Changed(true);
    }

    void NavigationItem::SetExtra(const LKT::String& value)
    {
        if (!CanEdit() || m_extra == value)
            return;
        m_extra = value;
        Changed(true);
    }

    void NavigationItem::SetTitle(const LKT::String& value)
    {
        if (!CanEdit() || m_title == value)
            return;
        m_title = value;
        Changed(false);
    }

    void NavigationItem::SetEnabled(bool value)
    {
        if (!CanEdit() || m_enabled == value)
            return;
        m_enabled = value;
        Changed(false);
    }

    void NavigationItem::SetDanger(bool value)
    {
        if (!CanEdit() || m_danger == value)
            return;
        m_danger = value;
        Changed(false);
    }

    void NavigationItem::SetSelectable(bool value)
    {
        if (!CanEdit() || m_selectable == value)
            return;
        const bool wasSelected = m_selected;
        Navigation* owner = m_owner;
        m_selectable = value;
        if (!value)
            m_selected = false;
        Changed(false);
        if (wasSelected && !value)
            owner->NotifySelection();
    }

    void NavigationItem::SetDashed(bool value)
    {
        if (!CanEdit() || m_dashed == value)
            return;
        m_dashed = value;
        Changed(false);
    }

    void NavigationItem::SetTheme(NavigationTheme value)
    {
        if (!CanEdit() || m_theme == value)
            return;
        m_theme = value;
        Changed(false);
    }
}
