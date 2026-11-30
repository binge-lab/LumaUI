#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/StringArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class ItemsControl : public Control
    {
    public:
        ItemsControl() = default;
        ~ItemsControl() override = default;

        void AddItem(const LKT::String& text);

        void AddItem(const wchar_t* text)
        {
            AddItem(LKT::String(text));
        }

        void ClearItems();

        LKT::usize ItemCount() const noexcept
        {
            return m_items.Count();
        }

        const LKT::String& ItemAt(LKT::usize index) const noexcept;

        void SetItemHeight(float value) noexcept
        {
            if (!CheckAccess())
                return;
            if (value > 8.0f)
                m_itemHeight = value;
            InvalidateVisual();
            NotifyPropertyChanged(L"ItemHeight");
        }

        void SetFontSize(float value) noexcept
        {
            if (!CheckAccess())
                return;
            if (value > 0.0f)
                m_fontSize = value;
            InvalidateVisual();
            NotifyPropertyChanged(L"FontSize");
        }

        float ItemHeight() const noexcept
        {
            return m_itemHeight;
        }

        float FontSize() const noexcept
        {
            return m_fontSize;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        LKT::StringArray m_items;
        float m_itemHeight = 30.0f;
        float m_fontSize = 14.0f;
    };
}
