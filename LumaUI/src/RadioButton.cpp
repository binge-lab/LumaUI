#include <LumaUI/UI/RadioButton.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/UI/RadioGroup.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    namespace
    {
        void FillRadioGroupSegment(RenderContext& context,
                                   const Rect& rect,
                                   float radius,
                                   bool first,
                                   bool last,
                                   Orientation orientation,
                                   const Color& color)
        {
            if (first && last)
            {
                context.FillRoundedRectangle(rect, radius, color);
                return;
            }
            if (!first && !last)
            {
                context.FillRectangle(rect, color);
                return;
            }

            const float r = LKT::Min(radius, LKT::Min(rect.width, rect.height) * 0.5f);
            context.FillRoundedRectangle(rect, r, color);
            if (orientation == Orientation::Horizontal)
            {
                if (first)
                    context.FillRectangle({rect.x + r, rect.y, LKT::Max(0.0f, rect.width - r), rect.height}, color);
                else
                    context.FillRectangle({rect.x, rect.y, LKT::Max(0.0f, rect.width - r), rect.height}, color);
            }
            else
            {
                if (first)
                    context.FillRectangle({rect.x, rect.y + r, rect.width, LKT::Max(0.0f, rect.height - r)}, color);
                else
                    context.FillRectangle({rect.x, rect.y, rect.width, LKT::Max(0.0f, rect.height - r)}, color);
            }
        }
    }

    RadioButton::RadioButton()
    {
        SetText(L"RadioButton");
        SetBackColor(Color::Transparent());
        SetPadding(Thickness(0.0f));
        SetButtonSize(ButtonSize::Middle);
    }

    bool RadioButton::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        const Rect b = Bounds();
        if (m_variant == RadioVariant::Button)
        {
            rect = b;
            if (const RadioGroup* group = dynamic_cast<const RadioGroup*>(Parent()))
                cornerRadius = group->IsFirstRadio(this) && group->IsLastRadio(this) ? group->CornerRadius() : 0.0f;
            else
                cornerRadius = 7.0f;
            return Focusable() && !IsControlDisabled() && b.width > 0.0f && b.height > 0.0f;
        }
        const float d = SizeMode() == ButtonSize::Small ? 16.0f : (SizeMode() == ButtonSize::Large ? 20.0f : 18.0f);
        rect = {b.x + 1.0f, b.y + (b.height - d) * 0.5f, d, d};
        cornerRadius = d * 0.5f;
        return Focusable() && !IsControlDisabled() && b.width > 0.0f && b.height > 0.0f;
    }

    void RadioButton::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);
        if (m_variant == RadioVariant::Radio &&
            state.visualState == ControlVisualState::Focused && HasExplicitFocusBackColor())
        {
            // Classic focus belongs to the circular indicator. Keep normal Back
            // under the label, including its brush and opaque-coverage semantics.
            state.backVisible = m_backBrush != nullptr || m_backColorExplicit || m_borderEnabled;
            state.useBackBrush = m_backBrush != nullptr;
            state.backBrush = m_backBrush;
            state.backColor = m_backColorExplicit ? m_backColor
                : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        }
    }

    void RadioButton::OnRenderBorder(RenderContext& context)
    {
        if (m_variant == RadioVariant::Button)
        {
            // Block radios are segmented buttons without a separate circle.
            Button::OnRenderBorder(context);
            return;
        }
        if (!IsFocused() || IsControlDisabled() || !Focusable())
        {
            Control::OnRenderBorder(context);
            return;
        }
        Rect focus{};
        float radius = 0.0f;
        if (!GetFocusVisual(focus, radius))
            return;
        Color color{};
        float thickness = 0.0f;
        StrokeStyle style = StrokeStyle::Solid;
        GetFocusVisualStyle(color, thickness, style);
        thickness = LKT::Min(thickness, LKT::Min(focus.width, focus.height));
        if (thickness <= 0.0f)
            return;
        const float inset = thickness * 0.5f;
        focus.x += inset;
        focus.y += inset;
        focus.width = LKT::Max(0.0f, focus.width - thickness);
        focus.height = LKT::Max(0.0f, focus.height - thickness);
        context.DrawRoundedRectangle(focus, LKT::Max(0.0f, radius - inset), color, thickness, style);
    }

    Size RadioButton::MeasureOverride(const Size& availableSize)
    {
        const float font = FontSize();
        const float h = SizeMode() == ButtonSize::Small ? 28.0f : (SizeMode() == ButtonSize::Large ? 40.0f : 34.0f);
        const float textWidth = static_cast<float>(Text().Length()) * font * 0.58f;
        const float w = m_variant == RadioVariant::Button ? LKT::Max(70.0f, textWidth + 30.0f) : textWidth + 34.0f;
        return {LKT::Min(availableSize.width, w), LKT::Min(availableSize.height, h)};
    }

    void RadioButton::OnRender(RenderContext& context)
    {
        const Rect b = Bounds();
        Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100, 116, 139));
        Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30, 41, 59));
        Color text = EffectiveForeground();
        if (!IsEnabled())
        {
            accent.a *= 0.45f;
            border.a *= 0.45f;
            surface.a *= 0.55f;
            text.a *= 0.45f;
        }

        if (m_variant == RadioVariant::Button)
        {
            const bool checked = IsChecked();
            const bool solid = m_buttonStyle == RadioButtonStyle::Solid;
            const Color fill =
                checked && solid ? accent : (checked ? ResolveThemeColor(ThemeColorRole::Selection, surface) : surface);
            if (const RadioGroup* group = dynamic_cast<const RadioGroup*>(Parent()))
            {
                if (checked)
                    FillRadioGroupSegment(context,
                                          b,
                                          group->CornerRadius(),
                                          group->IsFirstRadio(this),
                                          group->IsLastRadio(this),
                                          group->GetOrientation(),
                                          fill);
                context.DrawText(Text(),
                                 b,
                                 FontSize(),
                                 checked && solid ? ResolveThemeColor(ThemeColorRole::WindowBack, Color::White())
                                                  : (checked ? accent : text),
                                 DWRITE_TEXT_ALIGNMENT_CENTER,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                return;
            }
            context.FillRoundedRectangle(b, 7.0f, fill);
            context.DrawRoundedRectangle(b, 7.0f, checked ? accent : border, checked ? 1.5f : 1.0f);
            context.DrawText(Text(),
                             b,
                             FontSize(),
                             checked && solid ? ResolveThemeColor(ThemeColorRole::WindowBack, Color::White())
                                              : (checked ? accent : text),
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            return;
        }

        const float d = SizeMode() == ButtonSize::Small ? 16.0f : (SizeMode() == ButtonSize::Large ? 20.0f : 18.0f);
        const Rect box{b.x + 1.0f, b.y + (b.height - d) * 0.5f, d, d};
        const Point c{box.x + d * 0.5f, box.y + d * 0.5f};
        const bool focusBack = IsFocused() && !IsControlDisabled() && !IsPressed() && HasExplicitFocusBackColor();
        context.FillRoundedRectangle(box, d * 0.5f, focusBack ? m_focusBackColor : surface);
        context.DrawRoundedRectangle(box, d * 0.5f, IsChecked() ? accent : border, IsChecked() ? 1.8f : 1.0f);
        if (IsChecked())
        {
            const float inner = d * 0.46f;
            context.FillRoundedRectangle({c.x - inner * 0.5f, c.y - inner * 0.5f, inner, inner}, inner * 0.5f, accent);
        }
        context.DrawText(Text(),
                         {b.x + d + 10.0f, b.y, LKT::Max(0.0f, b.width - d - 10.0f), b.height},
                         FontSize(),
                         text,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void RadioButton::OnClick()
    {
        if (!IsEnabled() || IsChecked())
            return;
        if (RadioGroup* group = dynamic_cast<RadioGroup*>(Parent()))
        {
            group->SelectRadio(this);
        }
        else if (Panel* panel = dynamic_cast<Panel*>(Parent()))
        {
            for (LKT::usize i = 0; i < panel->ChildCount(); ++i)
            {
                RadioButton* radio = dynamic_cast<RadioButton*>(panel->ChildAt(i));
                if (radio && radio != this && radio->GroupName() == m_groupName)
                    radio->SetChecked(false);
            }
            SetChecked(true);
        }
        else
        {
            SetChecked(true);
        }
        Button::OnClick();
    }
}
