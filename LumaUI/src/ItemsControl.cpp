#include <LumaUI/UI/ItemsControl.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    void ItemsControl::AddItem(const LKT::String& text)
    {
        if (!CheckAccess())
            return;
        m_items.PushBack(text);
        InvalidateVisual();
    }

    void ItemsControl::ClearItems()
    {
        if (!CheckAccess())
            return;
        m_items.Clear();
        InvalidateVisual();
    }

    const LKT::String& ItemsControl::ItemAt(LKT::usize index) const noexcept
    {
        static const LKT::String empty;
        return index < m_items.Count() ? m_items[index] : empty;
    }

    Size ItemsControl::MeasureOverride(const Size& availableSize)
    {
        const float desiredHeight =
            static_cast<float>(m_items.Count()) * m_itemHeight + m_padding.top + m_padding.bottom;
        const float desiredWidth = 180.0f + m_padding.left + m_padding.right;
        return {LKT::Min(availableSize.width, desiredWidth), LKT::Min(availableSize.height, desiredHeight)};
    }
}
