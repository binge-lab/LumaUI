#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    CheckBox::CheckBox()
    {
        SetText(L"CheckBox");
        SetBackColor(Color::Transparent());
        SetPadding(Thickness(0.0f));
        SetCornerRadius(4.0f);
    }

    void CheckBox::RaiseStateChanged()
    {
        NotifyPropertyChanged(L"CheckState");
        NotifyPropertyChanged(L"IsIndeterminate");
        if (m_stateChanged)
            m_stateChanged(*this, State(), m_stateContext);
    }

    void CheckBox::SetState(CheckState value)
    {
        if (!CheckAccess() || State() == value)
            return;
        if (value == CheckState::Indeterminate)
        {
            m_indeterminate = true;
            ToggleButton::SetChecked(false);
        }
        else
        {
            m_indeterminate = false;
            ToggleButton::SetChecked(value == CheckState::Checked);
        }
        InvalidateVisual();
        RaiseStateChanged();
    }

    void CheckBox::SetIndeterminate(bool value)
    {
        if (!CheckAccess() || m_indeterminate == value)
            return;
        m_indeterminate = value;
        if (value)
            ToggleButton::SetChecked(false);
        InvalidateVisual();
        RaiseStateChanged();
    }

    void CheckBox::OnClick()
    {
        if (m_threeState)
        {
            const CheckState state = State();
            if (state == CheckState::Unchecked)
                SetState(CheckState::Checked);
            else if (state == CheckState::Checked)
                SetState(CheckState::Indeterminate);
            else
                SetState(CheckState::Unchecked);
            Button::OnClick();
            return;
        }
        if (m_indeterminate)
        {
            SetState(CheckState::Checked);
            Button::OnClick();
            return;
        }
        ToggleButton::OnClick();
        RaiseStateChanged();
    }

    bool CheckBox::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        const Rect bounds = Bounds();
        rect = {bounds.x, bounds.y + (bounds.height - 20.0f) * 0.5f, 20.0f, 20.0f};
        cornerRadius = 4.0f;
        return Focusable() && !IsControlDisabled() && bounds.width > 0.0f && bounds.height > 0.0f;
    }

    void CheckBox::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);
        if (state.visualState == ControlVisualState::Focused && HasExplicitFocusBackColor())
        {
            // FocusBack belongs to the indicator. Keep the label's normal Back here;
            // this also keeps the opaque-coverage calculation faithful to what is painted.
            state.backVisible = m_backBrush != nullptr || m_backColorExplicit || m_borderEnabled;
            state.useBackBrush = m_backBrush != nullptr;
            state.backBrush = m_backBrush;
            state.backColor = m_backColorExplicit ? m_backColor
                : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        }
    }

    void CheckBox::OnRenderBorder(RenderContext& context)
    {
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

    Size CheckBox::MeasureOverride(const Size& availableSize)
    {
        const float desiredWidth = 24.0f + 8.0f + static_cast<float>(Text().Length()) * FontSize() * 0.58f;
        const float desiredHeight = LKT::Max(24.0f, FontSize() * 1.5f);
        return {LKT::Min(availableSize.width, desiredWidth), LKT::Min(availableSize.height, desiredHeight)};
    }

    void CheckBox::OnRender(RenderContext& context)
    {
        const Rect bounds = Bounds();
        Rect box{bounds.x, bounds.y + (bounds.height - 20.0f) * 0.5f, 20.0f, 20.0f};
        const bool active = IsChecked() || m_indeterminate;
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(31, 41, 55));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(107, 114, 128));
        const Color mark = ResolveThemeColor(ThemeColorRole::WindowBack, Color::White());
        const bool focusBack = IsFocused() && !IsControlDisabled() && !IsPressed() && HasExplicitFocusBackColor();
        context.FillRoundedRectangle(box, 4.0f, focusBack ? m_focusBackColor : (active ? accent : surface));
        context.DrawRoundedRectangle(box, 4.0f, active ? accent : border, 1.0f);
        if (m_indeterminate)
        {
            Icon::DrawNamed(context, L"Minus", {box.x + 3.0f, box.y + 3.0f, 14.0f, 14.0f}, mark, 0.0f, 2.2f);
        }
        else if (IsChecked())
        {
            Icon::DrawNamed(context, L"Check", {box.x + 2.0f, box.y + 2.0f, 16.0f, 16.0f}, mark, 0.0f, 2.0f);
        }
        Rect textRect{box.x + 28.0f, bounds.y, LKT::Max(0.0f, bounds.width - 28.0f), bounds.height};
        context.DrawText(Text(),
                         textRect,
                         FontSize(),
                         EffectiveForeground(),
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
}
