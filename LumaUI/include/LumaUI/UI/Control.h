#pragma once

#include <LumaUI/UI/FrameworkElement.h>
#include <LumaUI/Graphics/Brush.h>

namespace LUI
{
    enum class ControlVisualState
    {
        Normal,
        Hover,
        Pressed,
        Focused,
        Disabled
    };

    enum class ControlBorderPresentation
    {
        Outline,
        Underline,
        None
    };

    // Resolved appearance for one frame. UIElement exposes the public appearance API;
    // Control resolves interaction state and renders the default visual implementation.
    // Derived controls override ResolveAppearanceState/Render* only for real differences.
    struct ControlAppearanceState
    {
        ControlVisualState visualState = ControlVisualState::Normal;

        bool backVisible = false;
        bool useBackBrush = false;
        const Brush* backBrush = nullptr;
        Color backColor = Color::Transparent();

        bool borderVisible = false;
        ControlBorderPresentation borderPresentation = ControlBorderPresentation::Outline;
        Color borderColor = Color::FromRgb(71, 85, 105);
        float borderThickness = 1.0f;
        StrokeStyle borderStyle = StrokeStyle::Solid;

        Rect bounds{};
        float cornerRadius = 0.0f;
    };

    // Source compatibility for code written against v1.17.2. New code should use the
    // appearance names above rather than Chrome terminology.
    using ControlChromeVisualState = ControlVisualState;
    using ControlChromeBorderPresentation = ControlBorderPresentation;
    using ControlChromeState = ControlAppearanceState;

    class Control : public FrameworkElement
    {
    public:
        Control() = default;

        bool IsInputEnabled() const noexcept override
        {
            return !IsControlDisabled();
        }

        ~Control() override;

        // UIElement appearance implementation.
        void SetBackColor(const Color& color) override;
        void SetHoverBackColor(const Color& color) override;
        void SetPressedBackColor(const Color& color) override;
        void SetFocusBackColor(const Color& color) override;
        void SetDisabledBackColor(const Color& color) override;
        void SetBackBrush(Brush* brush) override; // takes ownership

        const Brush* BackBrush() const noexcept override
        {
            return m_backBrush;
        }

        Color BackColor() const noexcept override
        {
            return m_backColor;
        }

        Color HoverBackColor() const noexcept override
        {
            return m_hoverBackColor;
        }

        Color PressedBackColor() const noexcept override
        {
            return m_pressedBackColor;
        }

        Color FocusBackColor() const noexcept override
        {
            return m_focusBackColor;
        }

        Color DisabledBackColor() const noexcept override
        {
            return m_disabledBackColor;
        }

        void SetBorderEnabled(bool value) noexcept override
        {
            if (CheckAccess())
            {
                m_borderEnabled = value;
                InvalidateVisual();
            }
        }

        bool BorderEnabled() const noexcept override
        {
            return m_borderEnabled;
        }

        void SetBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_borderColor = value;
                m_borderColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetHoverBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_hoverBorderColor = value;
                m_hoverBorderExplicit = true;
                InvalidateVisual();
            }
        }

        void SetPressedBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_pressedBorderColor = value;
                m_pressedBorderExplicit = true;
                InvalidateVisual();
            }
        }

        void SetDisabledBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_disabledBorderColor = value;
                m_disabledBorderExplicit = true;
                InvalidateVisual();
            }
        }

        void SetBorderThickness(float value) noexcept override
        {
            if (CheckAccess())
            {
                m_borderThickness = value < 0.0f ? 0.0f : value;
                InvalidateVisual();
            }
        }

        void SetBorderStyle(StrokeStyle value) noexcept override
        {
            if (CheckAccess())
            {
                m_borderStyle = value;
                InvalidateVisual();
            }
        }

        float BorderThickness() const noexcept override
        {
            return m_borderThickness;
        }

        StrokeStyle BorderStyle() const noexcept override
        {
            return m_borderStyle;
        }

        void SetCornerRadius(float value) noexcept override
        {
            if (!CheckAccess())
                return;
            m_cornerRadius = value < 0.0f ? 0.0f : value;
            InvalidateClipGeometry();
            InvalidateVisual();
            NotifyPropertyChanged(L"CornerRadius");
        }

        float CornerRadius() const noexcept override
        {
            return m_cornerRadius;
        }

        void SetForeground(const Color& color) noexcept
        {
            if (!CheckAccess())
                return;
            m_foreground = color;
            m_foregroundExplicit = true;
            InvalidateVisual();
            NotifyPropertyChanged(L"Foreground");
        }

        const Color& Foreground() const noexcept
        {
            return m_foreground;
        }

        Color EffectiveForeground() const noexcept
        {
            return m_foregroundExplicit ? m_foreground : ResolveThemeColor(ThemeColorRole::Text, m_foreground);
        }

        void SetPadding(const Thickness& value) noexcept
        {
            if (!CheckAccess())
                return;
            m_padding = value;
            InvalidateVisual();
            NotifyPropertyChanged(L"Padding");
            InvalidateLayout();
        }

        const Thickness& Padding() const noexcept
        {
            return m_padding;
        }

        // v1.17.2 source compatibility. Public XAML/API now prefers Back* and BorderEnabled.
        void SetBackground(const Color& color)
        {
            SetBackColor(color);
        }

        void SetBackgroundBrush(Brush* brush)
        {
            SetBackBrush(brush);
        }

        const Brush* BackgroundBrush() const noexcept
        {
            return BackBrush();
        }

        void SetChromeBorderEnabled(bool value) noexcept
        {
            SetBorderEnabled(value);
        }

        bool ChromeBorderEnabled() const noexcept
        {
            return BorderEnabled();
        }

        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override
        {
            (void)rect;
            (void)cornerRadius;
            return false;
        }

        // A bordered Control expresses focus through the same border geometry instead of
        // asking UIElement to draw an independent focus ring.
        bool UsesCustomFocusVisual() const noexcept override
        {
            return m_borderEnabled;
        }

        bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept override;

    protected:
        void OnRenderBack(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;
        virtual void ResolveAppearanceState(ControlAppearanceState& state) const noexcept;
        virtual void RenderBack(RenderContext& context, const ControlAppearanceState& state);
        virtual void RenderBorder(RenderContext& context, const ControlAppearanceState& state);

        // Sample the same resolved Back that RenderBack paints. Transparent
        // colors are composited over the ancestor backgrounds, not over black.
        void ResolveBackdropColors(Color& first, Color& last) const noexcept;
        static void CompositeBackColors(const ControlAppearanceState& state, Color& first, Color& last) noexcept;
        bool HasExplicitResolvedBack(const ControlAppearanceState& state) const noexcept;

        // Controls may retain keyboard focus without replacing their normal border.
        virtual bool UsesFocusBorder() const noexcept
        {
            return true;
        }

        virtual bool IsControlDisabled() const noexcept
        {
            return false;
        }

        // Compatibility hooks for older derived controls can be mapped trivially, but new
        // controls should override the appearance names above.
        bool HasExplicitBackColor() const noexcept
        {
            return m_backColorExplicit;
        }

        bool HasExplicitHoverBackColor() const noexcept
        {
            return m_hoverBackExplicit;
        }

        bool HasExplicitPressedBackColor() const noexcept
        {
            return m_pressedBackExplicit;
        }

        bool HasExplicitFocusBackColor() const noexcept
        {
            return m_focusBackExplicit;
        }

        bool HasExplicitDisabledBackColor() const noexcept
        {
            return m_disabledBackExplicit;
        }

        float VisualCornerRadius() const noexcept override
        {
            return m_cornerRadius;
        }

        Brush* m_backBrush = nullptr;
        Color m_backColor = Color::Transparent();
        Color m_hoverBackColor = Color::Transparent();
        Color m_pressedBackColor = Color::Transparent();
        Color m_focusBackColor = Color::Transparent();
        Color m_disabledBackColor = Color::Transparent();
        bool m_backColorExplicit = false;
        bool m_hoverBackExplicit = false;
        bool m_pressedBackExplicit = false;
        bool m_focusBackExplicit = false;
        bool m_disabledBackExplicit = false;

        Color m_foreground = Color::White();
        bool m_foregroundExplicit = false;
        float m_cornerRadius = 0.0f;
        Thickness m_padding{};

        bool m_borderEnabled = false;
        Color m_borderColor = Color::FromRgb(71, 85, 105);
        Color m_hoverBorderColor = Color::FromRgb(100, 116, 139);
        Color m_pressedBorderColor = Color::FromRgb(124, 58, 237);
        Color m_disabledBorderColor = Color::FromRgb(71, 85, 105);
        bool m_borderColorExplicit = false;
        bool m_hoverBorderExplicit = false;
        bool m_pressedBorderExplicit = false;
        bool m_disabledBorderExplicit = false;
        float m_borderThickness = 1.0f;
        StrokeStyle m_borderStyle = StrokeStyle::Solid;

    private:
        static void CompositeElementBackColors(const UIElement* element, Color& first, Color& last) noexcept;
    };
}
