#include <LumaUI/UI/RadioGroup.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    RadioGroup::RadioGroup()
    {
        SetBackColor(Color::Transparent());
    }

    LKT::usize RadioGroup::RadioCount() const noexcept
    {
        LKT::usize count = 0;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
            if (dynamic_cast<const RadioButton*>(ChildAt(i)))
                ++count;
        return count;
    }

    void RadioGroup::ApplyChildSettings()
    {
        // v1.15: Radio has two supported presentations only:
        // classic radio marks and Block segmented buttons.
        const RadioVariant desiredVariant = m_block ? RadioVariant::Button : RadioVariant::Radio;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* radio = dynamic_cast<RadioButton*>(ChildAt(i));
            if (!radio)
                continue;
            if (radio->VariantMode() != desiredVariant)
                radio->SetRadioVariant(desiredVariant);
            if (m_block && radio->RadioStyle() != RadioButtonStyle::Solid)
                radio->SetRadioButtonStyle(RadioButtonStyle::Solid);
            if (m_sizeExplicit && radio->SizeMode() != m_size)
                radio->SetButtonSize(m_size);
        }
    }

    bool RadioGroup::UsesButtonPresentation() const noexcept
    {
        return m_block;
    }

    bool RadioGroup::IsFirstRadio(const RadioButton* radio) const noexcept
    {
        if (!radio)
            return false;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            const RadioButton* current = dynamic_cast<const RadioButton*>(ChildAt(i));
            if (current)
                return current == radio;
        }
        return false;
    }

    bool RadioGroup::IsLastRadio(const RadioButton* radio) const noexcept
    {
        if (!radio)
            return false;
        for (LKT::usize i = ChildCount(); i > 0; --i)
        {
            const RadioButton* current = dynamic_cast<const RadioButton*>(ChildAt(i - 1));
            if (current)
                return current == radio;
        }
        return false;
    }

    void RadioGroup::SelectRadio(RadioButton* radio)
    {
        if (!CheckAccess() || !radio)
            return;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* current = dynamic_cast<RadioButton*>(ChildAt(i));
            if (current)
                current->SetChecked(current == radio);
        }
        InvalidateVisual();
    }

    Size RadioGroup::MeasureOverride(const Size& availableSize)
    {
        ApplyChildSettings();
        Size desired{};
        const bool buttonPresentation = UsesButtonPresentation();
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure(availableSize);
            const Size childSize = child->DesiredSize();
            if (m_orientation == Orientation::Horizontal)
            {
                desired.width += childSize.width;
                desired.height = LKT::Max(desired.height, childSize.height);
            }
            else
            {
                desired.width = LKT::Max(desired.width, childSize.width);
                desired.height += childSize.height;
            }
        }
        if (m_block)
            desired.width = availableSize.width;
        if (buttonPresentation && m_orientation == Orientation::Horizontal && RadioCount() == 0)
            desired.width = 0.0f;
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void RadioGroup::ArrangeOverride(const Size& finalSize)
    {
        ApplyChildSettings();
        const Rect bounds = Bounds();
        const bool buttonPresentation = UsesButtonPresentation();
        if (m_orientation == Orientation::Horizontal)
        {
            float naturalWidth = 0.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (child)
                    naturalWidth += child->DesiredSize().width;
            }
            const bool stretch = m_block || Width() >= 0.0f;
            const float contentWidth = stretch ? finalSize.width : LKT::Min(finalSize.width, naturalWidth);
            m_contentBounds = {bounds.x, bounds.y, contentWidth, finalSize.height};

            const LKT::usize radioCount = RadioCount();
            const float equalWidth = (m_block && buttonPresentation && radioCount > 0)
                                         ? contentWidth / static_cast<float>(radioCount)
                                         : 0.0f;
            float x = bounds.x;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (!child)
                    continue;
                const bool isRadio = dynamic_cast<RadioButton*>(child) != nullptr;
                const float width = equalWidth > 0.0f && isRadio ? equalWidth : child->DesiredSize().width;
                child->Arrange(
                    {x, bounds.y, LKT::Max(0.0f, LKT::Min(width, bounds.x + contentWidth - x)), finalSize.height});
                x += width;
            }
        }
        else
        {
            float naturalWidth = 0.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (child)
                    naturalWidth = LKT::Max(naturalWidth, child->DesiredSize().width);
            }
            const bool stretch = m_block || Width() >= 0.0f;
            const float contentWidth = stretch ? finalSize.width : LKT::Min(finalSize.width, naturalWidth);
            m_contentBounds = {bounds.x, bounds.y, contentWidth, finalSize.height};
            float y = bounds.y;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (!child)
                    continue;
                const float height = child->DesiredSize().height;
                child->Arrange(
                    {bounds.x, y, contentWidth, LKT::Max(0.0f, LKT::Min(height, bounds.y + finalSize.height - y))});
                y += height;
            }
        }
    }

    void RadioGroup::OnRender(RenderContext& context)
    {
        ApplyChildSettings();
        if (!UsesButtonPresentation())
        {
            Panel::OnRender(context);
            return;
        }

        const Rect b = m_contentBounds.width > 0.0f && m_contentBounds.height > 0.0f ? m_contentBounds : Bounds();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30, 41, 59));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100, 116, 139));
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        context.FillRoundedRectangle(b, m_cornerRadius, surface);
        Panel::OnRender(context);
        context.DrawRoundedRectangle(b, m_cornerRadius, border, 1.0f);

        RadioButton* previous = nullptr;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* current = dynamic_cast<RadioButton*>(ChildAt(i));
            if (!current)
                continue;
            if (previous)
            {
                const Color separator = (previous->IsChecked() || current->IsChecked()) ? accent : border;
                if (m_orientation == Orientation::Horizontal)
                    context.DrawLine(
                        {current->Bounds().x, b.y}, {current->Bounds().x, b.y + b.height}, separator, 1.0f);
                else
                    context.DrawLine({b.x, current->Bounds().y}, {b.x + b.width, current->Bounds().y}, separator, 1.0f);
            }
            previous = current;
        }
    }
}
