#include <LumaUI/UI/StackPanel.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    Size StackPanel::MeasureOverride(const Size& availableSize)
    {
        const Size inner = Deflate(availableSize, m_layoutPadding);
        Size desired{};
        const float spacingTotal = ChildCount() > 1 ? m_spacing * static_cast<float>(ChildCount() - 1) : 0.0f;

        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            child->Measure(inner);
            const Size childSize = child->DesiredSize();
            if (m_orientation == Orientation::Vertical)
            {
                desired.width = LKT::Max(desired.width, childSize.width);
                desired.height += childSize.height;
            }
            else
            {
                desired.width += childSize.width;
                desired.height = LKT::Max(desired.height, childSize.height);
            }
        }

        if (m_orientation == Orientation::Vertical)
            desired.height += spacingTotal;
        else
            desired.width += spacingTotal;

        if (Width() < 0.0f && m_orientation == Orientation::Vertical)
            desired.width = inner.width;
        if (Height() < 0.0f && m_orientation == Orientation::Horizontal)
            desired.height = inner.height;
        desired.width += m_layoutPadding.left + m_layoutPadding.right;
        desired.height += m_layoutPadding.top + m_layoutPadding.bottom;
        return desired;
    }

    void StackPanel::ArrangeOverride(const Size& finalSize)
    {
        float cursor = 0.0f;
        const Size inner = Deflate(finalSize, m_layoutPadding);
        Rect bounds = Bounds();
        bounds.x += m_layoutPadding.left;
        bounds.y += m_layoutPadding.top;

        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            const Size desired = child->DesiredSize();
            if (m_orientation == Orientation::Vertical)
            {
                const float height = LKT::Min(desired.height, LKT::Max(0.0f, inner.height - cursor));
                child->Arrange({bounds.x, bounds.y + cursor, inner.width, height});
                cursor += desired.height + m_spacing;
            }
            else
            {
                const float width = LKT::Min(desired.width, LKT::Max(0.0f, inner.width - cursor));
                child->Arrange({bounds.x + cursor, bounds.y, width, inner.height});
                cursor += desired.width + m_spacing;
            }
        }
    }
}
