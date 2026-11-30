#pragma once

#include <LumaUI/UI/Panel.h>

namespace LUI
{
    enum class Orientation
    {
        Vertical,
        Horizontal
    };

    class StackPanel : public Panel
    {
    public:
        void SetPadding(const Thickness& value) noexcept
        {
            if (!CheckAccess())
                return;
            m_layoutPadding = value;
            InvalidateLayout();
            InvalidateVisual();
        }

        const Thickness& Padding() const noexcept
        {
            return m_layoutPadding;
        }

        void SetOrientation(Orientation value) noexcept
        {
            if (CheckAccess())
                m_orientation = value;
        }

        Orientation GetOrientation() const noexcept
        {
            return m_orientation;
        }

        void SetSpacing(float value) noexcept
        {
            if (CheckAccess())
                m_spacing = value < 0.0f ? 0.0f : value;
        }

        float Spacing() const noexcept
        {
            return m_spacing;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;

    private:
        Thickness m_layoutPadding{};
        Orientation m_orientation = Orientation::Vertical;
        float m_spacing = 0.0f;
    };
}
