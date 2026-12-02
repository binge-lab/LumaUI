#include <LumaUI/UI/Control.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    namespace
    {
        Color CompositeBackSample(const Color& color, const Color& background) noexcept
        {
            const float alpha = LKT::Clamp(color.a, 0.0f, 1.0f);
            return {color.r * alpha + background.r * (1.0f - alpha),
                    color.g * alpha + background.g * (1.0f - alpha),
                    color.b * alpha + background.b * (1.0f - alpha), 1.0f};
        }
    }

    Control::~Control()
    {
        delete m_backBrush;
        m_backBrush = nullptr;
    }

    void Control::SetBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        delete m_backBrush;
        m_backBrush = new SolidColorBrush(color);
        m_backColor = color;
        m_backColorExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"BackColor");
    }

    void Control::SetBackBrush(Brush* brush)
    {
        if (!CheckAccess())
        {
            delete brush;
            return;
        }
        if (m_backBrush != brush)
        {
            delete m_backBrush;
            m_backBrush = brush;
        }
        m_backColorExplicit = brush != nullptr;
        InvalidateVisual();
        NotifyPropertyChanged(L"Back");
    }

    void Control::SetHoverBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        m_hoverBackColor = color;
        m_hoverBackExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"HoverBackColor");
    }

    void Control::SetPressedBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        m_pressedBackColor = color;
        m_pressedBackExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"PressedBackColor");
    }

    void Control::SetFocusBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        m_focusBackColor = color;
        m_focusBackExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"FocusBackColor");
    }

    void Control::SetDisabledBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        m_disabledBackColor = color;
        m_disabledBackExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"DisabledBackColor");
    }

    void Control::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        state.visualState = ControlVisualState::Normal;
        state.bounds = Bounds();
        state.cornerRadius = CornerRadius();

        state.backVisible = m_backBrush != nullptr || m_backColorExplicit || m_borderEnabled;
        state.useBackBrush = m_backBrush != nullptr;
        state.backBrush = m_backBrush;
        state.backColor =
            m_backColorExplicit ? m_backColor : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));

        state.borderVisible = m_borderEnabled;
        state.borderPresentation = ControlBorderPresentation::Outline;
        state.borderColor =
            m_borderColorExplicit ? m_borderColor : ResolveThemeColor(ThemeColorRole::Border, m_borderColor);
        state.borderThickness = m_borderThickness;
        state.borderStyle = m_borderStyle;

        if (IsControlDisabled())
        {
            state.visualState = ControlVisualState::Disabled;
            if (m_disabledBackExplicit)
            {
                state.backVisible = true;
                state.useBackBrush = false;
                state.backBrush = nullptr;
                state.backColor = m_disabledBackColor;
            }
            state.borderColor = m_disabledBorderExplicit
                                    ? m_disabledBorderColor
                                    : ResolveThemeColor(ThemeColorRole::Border, m_disabledBorderColor);
            if (!m_disabledBorderExplicit)
                state.borderColor.a *= 0.72f;
            return;
        }

        if (IsPressed())
        {
            state.visualState = ControlVisualState::Pressed;
            if (m_pressedBackExplicit)
            {
                state.backVisible = true;
                state.useBackBrush = false;
                state.backBrush = nullptr;
                state.backColor = m_pressedBackColor;
            }
            state.borderColor = m_pressedBorderExplicit
                                    ? m_pressedBorderColor
                                    : ResolveThemeColor(ThemeColorRole::Accent, m_pressedBorderColor);
            return;
        }

        if (IsFocused())
        {
            state.visualState = ControlVisualState::Focused;
            if (m_focusBackExplicit)
            {
                state.backVisible = true;
                state.useBackBrush = false;
                state.backBrush = nullptr;
                state.backColor = m_focusBackColor;
            }
            if (UsesFocusBorder())
            {
                GetFocusVisualStyle(state.borderColor, state.borderThickness, state.borderStyle);
                return;
            }
            // Borderless focus must not prevent the hover border or explicit hover
            // background from taking effect. FocusBack remains the focused base fill.
        }

        if (IsPointerWithin())
        {
            state.visualState = ControlVisualState::Hover;
            if (m_hoverBackExplicit)
            {
                state.backVisible = true;
                state.useBackBrush = false;
                state.backBrush = nullptr;
                state.backColor = m_hoverBackColor;
            }
            state.borderColor = m_hoverBorderExplicit ? m_hoverBorderColor
                                                      : ResolveThemeColor(ThemeColorRole::Focus, m_hoverBorderColor);
        }
    }

    bool Control::HasExplicitResolvedBack(const ControlAppearanceState& state) const noexcept
    {
        if (m_backBrush || m_backColorExplicit)
            return true;
        switch (state.visualState)
        {
            case ControlVisualState::Disabled:
                return m_disabledBackExplicit;
            case ControlVisualState::Pressed:
                return m_pressedBackExplicit;
            case ControlVisualState::Focused:
                return m_focusBackExplicit;
            case ControlVisualState::Hover:
                return m_hoverBackExplicit || (IsFocused() && m_focusBackExplicit);
            default:
                return false;
        }
    }

    void Control::CompositeBackColors(const ControlAppearanceState& state, Color& first, Color& last) noexcept
    {
        if (!state.backVisible)
            return;
        Color start = state.backColor;
        Color end = state.backColor;
        if (state.useBackBrush && state.backBrush)
        {
            if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(state.backBrush))
                start = end = solid->GetColor();
            else if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(state.backBrush))
            {
                start = gradient->StartColor();
                end = gradient->EndColor();
            }
        }
        first = CompositeBackSample(start, first);
        last = CompositeBackSample(end, last);
    }

    void Control::CompositeElementBackColors(const UIElement* element, Color& first, Color& last) noexcept
    {
        if (!element)
            return;
        CompositeElementBackColors(element->Parent(), first, last);
        ControlAppearanceState state{};
        if (const Control* control = dynamic_cast<const Control*>(element))
            control->ResolveAppearanceState(state);
        else
        {
            state.backVisible = true;
            state.backColor = element->BackColor();
            state.backBrush = element->BackBrush();
            state.useBackBrush = state.backBrush != nullptr;
        }
        CompositeBackColors(state, first, last);
    }

    void Control::ResolveBackdropColors(Color& first, Color& last) const noexcept
    {
        first = OwningWindow() ? OwningWindow()->BackColor()
                              : ResolveThemeColor(ThemeColorRole::WindowBack, Color::FromRgb(8, 13, 25));
        // Window clears its client target with opaque Back RGB before painting.
        first.a = 1.0f;
        last = first;
        CompositeElementBackColors(Parent(), first, last);
    }

    bool Control::ProvidesOpaqueCoverage(Rect& coverage) const noexcept
    {
        if (Opacity() < 0.999f || !ClipPath().IsEmpty())
            return false;
        ControlAppearanceState state{};
        ResolveAppearanceState(state);
        if (!state.backVisible || state.cornerRadius > 0.01f || state.bounds.width <= 0.0f ||
            state.bounds.height <= 0.0f)
            return false;

        bool opaque = false;
        if (state.useBackBrush && state.backBrush)
        {
            if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(state.backBrush))
                opaque = solid->GetColor().a >= 0.999f;
            else if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(state.backBrush))
                opaque = gradient->StartColor().a >= 0.999f && gradient->EndColor().a >= 0.999f;
        }
        else
            opaque = state.backColor.a >= 0.999f;

        if (!opaque)
            return false;
        coverage = state.bounds;
        return true;
    }

    void Control::RenderBack(RenderContext& context, const ControlAppearanceState& state)
    {
        if (!state.backVisible || state.bounds.width <= 0.0f || state.bounds.height <= 0.0f)
            return;

        ID2D1Geometry* visualGeometry = HasCustomClipGeometry() ? EnsureClipGeometry(context) : nullptr;
        if (visualGeometry)
        {
            if (state.useBackBrush && state.backBrush)
                context.FillGeometry(visualGeometry, state.bounds, *state.backBrush);
            else
                context.FillGeometry(visualGeometry, state.bounds, state.backColor);
            return;
        }

        if (state.cornerRadius > 0.01f)
        {
            if (state.useBackBrush && state.backBrush)
                context.FillRoundedRectangle(state.bounds, state.cornerRadius, *state.backBrush);
            else
                context.FillRoundedRectangle(state.bounds, state.cornerRadius, state.backColor);
        }
        else
        {
            if (state.useBackBrush && state.backBrush)
                context.FillRectangle(state.bounds, *state.backBrush);
            else
                context.FillRectangle(state.bounds, state.backColor);
        }
    }

    void Control::RenderBorder(RenderContext& context, const ControlAppearanceState& state)
    {
        if (!state.borderVisible || state.borderThickness <= 0.0f ||
            state.borderPresentation == ControlBorderPresentation::None)
            return;

        if (state.borderPresentation == ControlBorderPresentation::Underline)
        {
            const float y = state.bounds.y + state.bounds.height - state.borderThickness * 0.5f;
            context.DrawLine({state.bounds.x, y},
                             {state.bounds.x + state.bounds.width, y},
                             state.borderColor,
                             state.borderThickness,
                             state.borderStyle);
            return;
        }

        ID2D1Geometry* visualGeometry = HasCustomClipGeometry() ? EnsureClipGeometry(context) : nullptr;
        if (visualGeometry)
        {
            context.DrawGeometry(visualGeometry, state.borderColor, state.borderThickness, state.borderStyle);
            return;
        }

        Rect r = state.bounds;
        const float inset = state.borderThickness * 0.5f;
        r.x += inset;
        r.y += inset;
        r.width = LKT::Max(0.0f, r.width - state.borderThickness);
        r.height = LKT::Max(0.0f, r.height - state.borderThickness);
        const float radius = LKT::Max(0.0f, state.cornerRadius - inset);
        context.DrawRoundedRectangle(r, radius, state.borderColor, state.borderThickness, state.borderStyle);
    }

    void Control::OnRenderBack(RenderContext& context)
    {
        ControlAppearanceState state{};
        ResolveAppearanceState(state);
        RenderBack(context, state);
    }

    void Control::OnRenderBorder(RenderContext& context)
    {
        ControlAppearanceState state{};
        ResolveAppearanceState(state);
        RenderBorder(context, state);
    }
}
