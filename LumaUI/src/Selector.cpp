#include <LumaUI/UI/Selector.h>

namespace LUI
{
    bool Selector::SetSelectedIndex(int index)
    {
        if (!CheckAccess())
            return false;
        if (index < -1 || index >= static_cast<int>(m_items.Count()))
            return false;
        if (m_selectedIndex == index)
            return true;
        const int oldIndex = m_selectedIndex;
        m_selectedIndex = index;
        NotifyPropertyChanged(L"SelectedIndex");
        NotifyPropertyChanged(L"SelectedItem");
        InvalidateVisual();
        if (m_selectionChanged)
            m_selectionChanged(*this, oldIndex, m_selectedIndex, m_selectionContext);
        return true;
    }

    const LKT::String* Selector::SelectedItem() const noexcept
    {
        return m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_items.Count())
                   ? &m_items[static_cast<LKT::usize>(m_selectedIndex)]
                   : nullptr;
    }
}
