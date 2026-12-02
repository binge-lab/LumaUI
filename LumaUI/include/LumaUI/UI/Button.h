#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    enum class ButtonType
    {
        Default,
        Primary,
        Dashed,
        Text,
        Link
    };
    enum class ButtonVariant
    {
        Auto,
        Outlined,
        Dashed,
        Solid,
        Filled,
        Text,
        Link
    };
    enum class ButtonColor
    {
        Default,
        Primary,
        Danger
    };
    enum class ButtonShape
    {
        Default,
        Round,
        Circle
    };
    enum class ButtonSize
    {
        Small,
        Middle,
        Large
    };
    enum class IconPlacement
    {
        Start,
        End
    };

    class Button : public Control
    {
    public:
        void OnMouseCaptureLost() override;
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ClickHandler)(Button& button, RoutedEventArgs& args, void* context);

        // Buttons keep keyboard focus without an independent focus frame.
        // Indicator controls derived from Button render their own focus geometry.
        bool UsesCustomFocusVisual() const noexcept override
        {
            return true;
        }

        Button();
        ~Button() override;

        void SetText(const LKT::String& text)
        {
            if (!CheckAccess())
                return;
            m_text = text;
            m_labelMetricsValid = false;
            InvalidateLayout();
            InvalidateVisual();
            NotifyPropertyChanged(L"Text");
        }

        void SetText(const wchar_t* text)
        {
            SetText(LKT::String(text));
        }
        void SetFontSize(float value) noexcept
        {
            if (!CheckAccess())
                return;
            m_fontSize = value > 0.0f ? value : 1.0f;
            m_labelMetricsValid = false;
            InvalidateLayout();
            InvalidateVisual();
            NotifyPropertyChanged(L"FontSize");
        }

        void SetClickHandler(ClickHandler handler, void* context = nullptr) noexcept
        {
            if (!CheckAccess())
                return;
            m_click = handler;
            m_clickContext = context;
        }

        void SetType(ButtonType value) noexcept
        {
            if (CheckAccess())
            {
                m_type = value;
                InvalidateVisual();
            }
        }

        void SetVariant(ButtonVariant value) noexcept
        {
            if (CheckAccess())
            {
                m_variant = value;
                InvalidateVisual();
            }
        }

        void SetButtonColor(ButtonColor value) noexcept
        {
            if (CheckAccess())
            {
                m_buttonColor = value;
                m_buttonColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetDanger(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_danger = value;
                InvalidateVisual();
            }
        }

        void SetGhost(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_ghost = value;
                InvalidateVisual();
            }
        }

        void SetEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_enabled = value;
                SetFocusable(value);
                if (!value)
                {
                    m_pressed = false;
                    m_pressedPart = 0;
                }
                InvalidateVisual();
            }
        }

        // Split button: the trailing region has its own command, independent of Click.
        void SetSplit(bool value) noexcept;
        bool Split() const noexcept
        {
            return m_split;
        }
        void SetSplitIcon(const LKT::String& value);
        const LKT::String& SplitIcon() const noexcept
        {
            return m_splitIcon;
        }
        void SetSplitWidth(float value) noexcept;
        float SplitWidth() const noexcept
        {
            return m_splitWidth;
        }
        void SetSplitEnabled(bool value) noexcept;
        bool SplitEnabled() const noexcept
        {
            return m_splitEnabled;
        }
        void SetSplitClickHandler(ClickHandler handler, void* context = nullptr) noexcept;
        void PerformSplitClick();
        Rect SplitBounds() const noexcept;
        bool AcceptsPointerAction(Point point) const noexcept override;
        void OnMouseMove(MouseEventArgs& args) override;
        void SetLoading(bool value) noexcept;

        void SetBlock(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_block = value;
                InvalidateLayout();
            }
        }

        void SetShape(ButtonShape value) noexcept
        {
            if (CheckAccess())
            {
                m_shape = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetButtonSize(ButtonSize value) noexcept
        {
            if (CheckAccess())
            {
                m_size = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_icon = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetIcon(const wchar_t* value)
        {
            SetIcon(LKT::String(value));
        }
        void SetIconPlacement(IconPlacement value) noexcept
        {
            if (CheckAccess())
            {
                m_iconPlacement = value;
                InvalidateVisual();
            }
        }

        void SetIconGap(float value) noexcept
        {
            if (CheckAccess())
            {
                m_iconGap = value < 0.0f ? 0.0f : value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        const LKT::String& Text() const noexcept
        {
            return m_text;
        }
        float FontSize() const noexcept
        {
            return m_fontSize;
        }
        ButtonType Type() const noexcept
        {
            return m_type;
        }
        ButtonVariant Variant() const noexcept
        {
            return m_variant;
        }
        ButtonColor ColorMode() const noexcept
        {
            return m_buttonColor;
        }
        bool Danger() const noexcept
        {
            return m_danger;
        }
        bool Ghost() const noexcept
        {
            return m_ghost;
        }
        bool IsEnabled() const noexcept
        {
            return m_enabled;
        }
        bool Loading() const noexcept
        {
            return m_loading;
        }
        bool Block() const noexcept
        {
            return m_block;
        }
        ButtonShape Shape() const noexcept
        {
            return m_shape;
        }
        ButtonSize SizeMode() const noexcept
        {
            return m_size;
        }
        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }
        IconPlacement GetIconPlacement() const noexcept
        {
            return m_iconPlacement;
        }
        void PerformClick()
        {
            if (CheckAccess() && m_enabled && !m_loading)
                RaiseClick();
        }

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBack(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;

        bool UsesFocusBorder() const noexcept override
        {
            return false;
        }

        virtual void OnClick()
        {
        }

        void RaiseClick();
        float EffectiveCornerRadius() const noexcept;
        Size MeasureLabel() const;
        mutable Size m_labelMetrics{};
        mutable bool m_labelMetricsValid = false;

        float EffectiveHeight() const noexcept;
        float EffectiveIconSize() const noexcept;

        // Explicit Foreground always wins. Automatic colors retain their theme
        // hue where possible and are made readable on the resolved Back.
        Color ReadableForeground(const Color& preferred, const Color& first, const Color& last) const noexcept;

        bool IsControlDisabled() const noexcept override
        {
            return !m_enabled || m_loading;
        }
    private:
        ButtonVariant EffectiveVariant() const noexcept;
        ButtonColor EffectiveButtonColor() const noexcept;
        Color SemanticColor(ButtonColor value) const noexcept;
        Color EffectiveTextColor(ButtonVariant variant, ButtonColor colorMode,
                                 const Color& first, const Color& last, bool disabled = false) const noexcept;
        void ResolveButtonBackState(ControlAppearanceState& state) const noexcept;
        Color StateBackOverlay(int part, bool& visible) const noexcept;
        void DrawContent(RenderContext& context, const Rect& bounds, const Color& foreground);

        int PartAt(Point point) const noexcept;
        void DrawSplitContent(RenderContext& context, const Rect& bounds, const Color& first, const Color& last);
        bool m_split = false;
        bool m_splitEnabled = true;
        int m_hoverPart = 0;
        int m_pressedPart = 0;
        int m_keyboardPart = 1;
        float m_splitWidth = 34.0f;
        LKT::String m_splitIcon = L"Down";
        ClickHandler m_splitClick = nullptr;
        void* m_splitContext = nullptr;

        LKT::String m_text = L"Button";
        LKT::String m_icon;
        float m_fontSize = 15.0f;
        bool m_hovered = false;
        bool m_pressed = false;
        bool m_enabled = true;
        bool m_loading = false;
        bool m_block = false;
        bool m_danger = false;
        bool m_ghost = false;
        bool m_buttonColorExplicit = false;
        ButtonType m_type = ButtonType::Default;
        ButtonVariant m_variant = ButtonVariant::Auto;
        ButtonColor m_buttonColor = ButtonColor::Default;
        ButtonShape m_shape = ButtonShape::Default;
        ButtonSize m_size = ButtonSize::Middle;
        IconPlacement m_iconPlacement = IconPlacement::Start;
        float m_iconGap = 8.0f;
        unsigned long long m_loadingEpoch = 0;
        ClickHandler m_click = nullptr;
        void* m_clickContext = nullptr;
    };
}
