#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Core/Application.h>
#include <math.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>

namespace LUI
{
    Button::Button()
    {
        SetFocusable(true);
        m_foreground = Color::White();
        m_cornerRadius = 8.0f;
        m_padding = Thickness(14.0f, 7.0f, 14.0f, 7.0f);
    }

    Button::~Button()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Button::SetLoading(bool value) noexcept
    {
        if (!CheckAccess() || m_loading == value)
            return;
        m_loading = value;
        m_loadingEpoch = 0;
        m_pressedPart = 0;
        m_pressed = false;
        if (OwningWindow())
        {
            if (m_loading)
                OwningWindow()->RegisterAnimationClient(this);
            else
                OwningWindow()->UnregisterAnimationClient(this);
        }
        InvalidateVisual();
    }

    void Button::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        m_labelMetricsValid = false;
        Control::AttachToWindow(window);
        if (window && m_loading)
            window->RegisterAnimationClient(this);
    }

    void Button::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_loading)
            return;
        if (m_loadingEpoch == 0)
            m_loadingEpoch = now;
        InvalidateAnimationVisual();
    }

    void Button::SetSplit(bool value) noexcept
    {
        if (!CheckAccess() || m_split == value)
            return;
        m_split = value;
        m_pressedPart = 0;
        m_keyboardPart = 1;
        m_pressed = false;
        InvalidateLayout();
        InvalidateVisual();
        InvalidateCursor();
    }

    void Button::SetSplitIcon(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_splitIcon = value;
        InvalidateVisual();
    }

    void Button::SetSplitWidth(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_splitWidth = LKT::Clamp(value, 20.0f, 160.0f);
        InvalidateLayout();
        InvalidateVisual();
    }

    void Button::SetSplitEnabled(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_splitEnabled = value;
        if (!value && m_pressedPart == 2)
        {
            m_pressed = false;
            m_pressedPart = 0;
        }
        InvalidateVisual();
        InvalidateCursor();
    }

    void Button::SetSplitClickHandler(ClickHandler handler, void* context) noexcept
    {
        if (!CheckAccess())
            return;
        m_splitClick = handler;
        m_splitContext = context;
    }

    void Button::PerformSplitClick()
    {
        if (!CheckAccess() || !m_split || !m_enabled || m_loading || !m_splitEnabled)
            return;
        RoutedEventArgs event{};
        event.source = this;
        if (m_splitClick)
            m_splitClick(*this, event, m_splitContext);
    }

    Rect Button::SplitBounds() const noexcept
    {
        if (!m_split)
            return {};
        Rect result = Bounds();
        result.width = LKT::Min(result.width * 0.5f, m_splitWidth);
        result.x = Bounds().x + Bounds().width - result.width;
        return result;
    }

    int Button::PartAt(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || !IsPointInsideVisualClip(point))
            return 0;
        return m_split && SplitBounds().Contains(point) ? 2 : 1;
    }

    bool Button::AcceptsPointerAction(Point point) const noexcept
    {
        const int part = PartAt(point);
        return m_enabled && !m_loading && part != 0 && (part != 2 || m_splitEnabled);
    }

    void Button::OnMouseEnter(MouseEventArgs& args)
    {
        OnMouseMove(args);
    }

    void Button::OnMouseMove(MouseEventArgs& args)
    {
        const int part = m_enabled && !m_loading ? PartAt(args.position) : 0;
        const bool hovered = part != 0 && (part != 2 || m_splitEnabled);
        const bool pressed = args.leftButtonDown && m_pressedPart != 0 &&
                             part == m_pressedPart && hovered;
        if (m_hoverPart != part || m_hovered != hovered || m_pressed != pressed)
        {
            m_hoverPart = part;
            m_hovered = hovered;
            m_pressed = pressed;
            InvalidateVisual();
        }
    }

    void Button::OnMouseLeave(MouseEventArgs&)
    {
        m_hoverPart = 0;
        m_hovered = false;
        m_pressed = false;
        InvalidateVisual();
    }

    void Button::OnMouseDown(MouseEventArgs& args)
    {
        if (!args.leftButtonDown || !AcceptsPointerAction(args.position))
            return;
        m_pressedPart = PartAt(args.position);
        m_hoverPart = m_pressedPart;
        m_keyboardPart = m_pressedPart;
        m_hovered = true;
        m_pressed = true;
        args.handled = true;
        InvalidateVisual();
    }

    void Button::OnMouseUp(MouseEventArgs& args)
    {
        const int pressedPart = m_pressedPart;
        m_pressedPart = 0;
        m_pressed = false;
        InvalidateVisual();
        if (pressedPart == 0 || pressedPart != PartAt(args.position) ||
            !AcceptsPointerAction(args.position))
            return;
        args.handled = true;
        // Do not read members after a client callback.
        if (pressedPart == 2)
            PerformSplitClick();
        else
            RaiseClick();
    }

    void Button::OnKeyDown(KeyEventArgs& args)
    {
        if (!m_enabled || m_loading)
            return;
        if (m_split && args.alt && args.virtualKey == VK_DOWN)
        {
            args.handled = true;
            PerformSplitClick();
            return;
        }
        if (m_split && (args.virtualKey == VK_LEFT || args.virtualKey == VK_RIGHT))
        {
            m_keyboardPart = args.virtualKey == VK_RIGHT && m_splitEnabled ? 2 : 1;
            args.handled = true;
            InvalidateVisual();
            return;
        }
        if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE)
        {
            args.handled = true;
            if (m_split && m_keyboardPart == 2)
                PerformSplitClick();
            else
                RaiseClick();
        }
    }

    void Button::OnGotFocus(FocusEventArgs& args)
    {
        (void)args;
        InvalidateVisual();
    }

    void Button::OnLostFocus(FocusEventArgs& args)
    {
        (void)args;
        m_pressed = false;
        m_pressedPart = 0;
        InvalidateVisual();
    }

    bool Button::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        if (!Focusable() || !m_enabled || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return false;
        rect = Bounds();
        cornerRadius = EffectiveCornerRadius();
        return true;
    }

    float Button::EffectiveHeight() const noexcept
    {
        if (m_size == ButtonSize::Small)
            return 28.0f;
        if (m_size == ButtonSize::Large)
            return 44.0f;
        return 36.0f;
    }

    float Button::EffectiveIconSize() const noexcept
    {
        if (m_size == ButtonSize::Small)
            return 14.0f;
        if (m_size == ButtonSize::Large)
            return 20.0f;
        return 17.0f;
    }

    float Button::EffectiveCornerRadius() const noexcept
    {
        if (m_shape == ButtonShape::Circle || m_shape == ButtonShape::Round)
            return Bounds().height * 0.5f;
        return m_cornerRadius;
    }

    ButtonVariant Button::EffectiveVariant() const noexcept
    {
        if (m_variant != ButtonVariant::Auto)
            return m_variant;
        switch (m_type)
        {
            case ButtonType::Primary:
                return ButtonVariant::Solid;
            case ButtonType::Dashed:
                return ButtonVariant::Dashed;
            case ButtonType::Text:
                return ButtonVariant::Text;
            case ButtonType::Link:
                return ButtonVariant::Link;
            default:
                return ButtonVariant::Outlined;
        }
    }

    ButtonColor Button::EffectiveButtonColor() const noexcept
    {
        if (m_buttonColorExplicit)
            return m_buttonColor;
        if (m_danger)
            return ButtonColor::Danger;
        if (m_type == ButtonType::Primary)
            return ButtonColor::Primary;
        return ButtonColor::Default;
    }

    Color Button::SemanticColor(ButtonColor value) const noexcept
    {
        if (value == ButtonColor::Primary)
            return ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        if (value == ButtonColor::Danger)
            return ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(239, 68, 68));
        return ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240));
    }

    Color Button::EffectiveTextColor(ButtonVariant variant, ButtonColor colorMode) const noexcept
    {
        if (m_foregroundExplicit)
            return m_foreground;
        if (!m_enabled)
            return ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        if (m_ghost)
            return SemanticColor(colorMode);
        if (variant == ButtonVariant::Solid)
            return Color::White();
        if (variant == ButtonVariant::Link || colorMode != ButtonColor::Default)
            return SemanticColor(colorMode);
        return ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240));
    }

    Size Button::MeasureLabel() const
    {
        if (m_labelMetricsValid)
            return m_labelMetrics;
        m_labelMetrics = {};
        if (!m_text.IsEmpty())
        {
            Application* application = Application::Current();
            if (application && application->DWriteFactory())
            {
                RenderContext metrics(nullptr, application->DWriteFactory());
                m_labelMetrics = metrics.MeasureText(m_text, m_fontSize, 100000.0f, 100000.0f, false);
            }
            if (m_labelMetrics.width <= 0.0f)
            {
                // Detached/test-only fallback. Wide CJK characters are not Latin
                // half-width glyphs. Never use Length * 0.58 for a mixed label.
                float line = 0.0f;
                unsigned int lines = 1;
                for (LKT::usize i = 0; i < m_text.Length(); ++i)
                {
                    const unsigned int ch = static_cast<unsigned int>(m_text[i]);
                    if (ch == L'\r')
                        continue;
                    if (ch == L'\n')
                    {
                        m_labelMetrics.width = LKT::Max(m_labelMetrics.width, line);
                        line = 0.0f;
                        ++lines;
                        continue;
                    }
                    if (ch >= 0xdc00 && ch <= 0xdfff)
                        continue;
                    if (ch >= 0x300 && ch <= 0x36f)
                        continue;
                    line += m_fontSize * (ch >= 0x2e80 ? 1.0f : 0.65f);
                }
                m_labelMetrics.width = LKT::Max(m_labelMetrics.width, line);
                m_labelMetrics.height = m_fontSize * 1.45f * lines;
            }
            m_labelMetrics.width = ceilf(m_labelMetrics.width);
            m_labelMetrics.height = ceilf(m_labelMetrics.height);
        }
        m_labelMetricsValid = true;
        return m_labelMetrics;
    }

    Size Button::MeasureOverride(const Size& availableSize)
    {
        const float iconWidth = (!m_icon.IsEmpty() || m_loading) ? EffectiveIconSize() : 0.0f;
        const Size label = MeasureLabel();
        const float textWidth = label.width;
        const float gap = iconWidth > 0.0f && !m_text.IsEmpty() ? m_iconGap : 0.0f;
        float desiredHeight = LKT::Max(EffectiveHeight(), label.height + m_padding.top + m_padding.bottom);
        float desiredWidth = textWidth + iconWidth + gap + m_padding.left + m_padding.right;
        if (m_shape == ButtonShape::Circle)
            desiredWidth = desiredHeight;
        else
            desiredWidth = LKT::Max(desiredWidth, desiredHeight);
        if (m_split)
            desiredWidth += m_splitWidth;
        if (m_block)
            desiredWidth = availableSize.width;
        return {LKT::Min(availableSize.width, desiredWidth), LKT::Min(availableSize.height, desiredHeight)};
    }

    void Button::DrawContent(RenderContext& context, const Rect& bounds, const Color& foreground)
    {
        LKT::String iconName = m_loading ? LKT::String(L"Loading") : m_icon;
        const bool hasIcon = !iconName.IsEmpty();
        const bool hasText = !m_text.IsEmpty() && m_shape != ButtonShape::Circle;
        const float iconSize = EffectiveIconSize();
        const float gap = hasIcon && hasText ? m_iconGap : 0.0f;
        const float availableText = LKT::Max(0.0f, bounds.width - m_padding.left - m_padding.right -
                                                        (hasIcon ? iconSize : 0.0f) - gap);
        const float estimatedTextWidth = hasText ? LKT::Min(MeasureLabel().width, availableText) : 0.0f;
        const float totalWidth = (hasIcon ? iconSize : 0.0f) + gap + estimatedTextWidth;
        float left = bounds.x + (bounds.width - totalWidth) * 0.5f;
        if (!hasText && hasIcon)
            left = bounds.x + (bounds.width - iconSize) * 0.5f;

        float rotation = 0.0f;
        if (m_loading)
        {
            const unsigned long long now = ::GetTickCount64();
            if (m_loadingEpoch == 0)
                m_loadingEpoch = now;
            rotation = static_cast<float>((now - m_loadingEpoch) % 1000ull) * 0.36f;
        }

        Rect iconRect{};
        Rect textRect = bounds;
        if (hasIcon)
        {
            iconRect = {left, bounds.y + (bounds.height - iconSize) * 0.5f, iconSize, iconSize};
            if (m_iconPlacement == IconPlacement::End && hasText)
                iconRect.x = left + estimatedTextWidth + gap;
            Icon::DrawNamed(context, iconName, iconRect, foreground, rotation);
        }
        if (hasText)
        {
            float textX = left;
            if (hasIcon && m_iconPlacement == IconPlacement::Start)
                textX += iconSize + gap;
            textRect = {textX, bounds.y, estimatedTextWidth + 2.0f, bounds.height};
            context.DrawText(m_text,
                             textRect,
                             m_fontSize,
                             foreground,
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    void Button::OnRender(RenderContext& context)
    {
        const Rect bounds = Bounds();
        const float radius = EffectiveCornerRadius();
        const ButtonVariant variant = EffectiveVariant();
        const ButtonColor colorMode = EffectiveButtonColor();
        const Color semantic = SemanticColor(colorMode);
        const Color foreground = EffectiveTextColor(variant, colorMode);
        const Color borderDefault = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));

        bool drawBorder = false;
        StrokeStyle borderStyle = StrokeStyle::Solid;
        Color border = colorMode == ButtonColor::Default ? borderDefault : semantic;

        const bool customBack = m_backBrush || m_backColorExplicit || (IsPressed() && m_pressedBackExplicit) ||
                                (IsFocused() && m_focusBackExplicit) || (IsPointerWithin() && m_hoverBackExplicit) ||
                                (!m_enabled && m_disabledBackExplicit);
        if (!customBack && !m_ghost)
        {
            if (variant == ButtonVariant::Solid)
                context.FillRoundedRectangle(bounds, radius, semantic);
            else if (variant == ButtonVariant::Filled)
            {
                Color fill = semantic;
                fill.a = 0.18f;
                context.FillRoundedRectangle(bounds, radius, fill);
            }
            else if (variant == ButtonVariant::Outlined || variant == ButtonVariant::Dashed)
                context.FillRoundedRectangle(bounds, radius, surface);
        }

        if (variant == ButtonVariant::Outlined || variant == ButtonVariant::Dashed || m_ghost)
        {
            drawBorder = true;
            if (variant == ButtonVariant::Dashed)
                borderStyle = StrokeStyle::Dash;
        }
        if (drawBorder)
            context.DrawRoundedRectangle(bounds, radius, border, 1.0f, borderStyle);

        if (!m_enabled)
        {
            context.FillRoundedRectangle(bounds, radius, Color{0.15f, 0.18f, 0.23f, 0.58f});
        }
        else
        {
            if (!m_split && m_hovered)
                context.FillRoundedRectangle(bounds, radius, Color{1.0f, 1.0f, 1.0f, 0.075f});
            if (!m_split && m_pressed)
                context.FillRoundedRectangle(bounds, radius, Color{0.0f, 0.0f, 0.0f, 0.18f});
        }

        if (m_split)
            DrawSplitContent(context, bounds, foreground);
        else
        {
            context.PushRoundedClip(bounds, radius);
            DrawContent(context, bounds, foreground);
            context.PopRoundedClip();
        }
    }

    void Button::OnRenderBack(RenderContext& context)
    {
        if (!m_split)
        {
            Control::OnRenderBack(context);
            return;
        }
        // A split button has one base Back; state fills below affect only the hit part.
        if (m_backBrush)
            context.FillRoundedRectangle(Bounds(), EffectiveCornerRadius(), *m_backBrush);
        else if (m_backColorExplicit)
            context.FillRoundedRectangle(Bounds(), EffectiveCornerRadius(), m_backColor);
    }

    void Button::OnRenderBorder(RenderContext& context)
    {
        Control::OnRenderBorder(context);
        if (m_borderEnabled || !IsFocused() || !m_enabled || m_loading)
            return;
        Color color{};
        float thickness = 0.0f;
        StrokeStyle style = StrokeStyle::Solid;
        GetFocusVisualStyle(color, thickness, style);
        thickness = LKT::Min(thickness, LKT::Min(Bounds().width, Bounds().height));
        if (thickness <= 0.0f)
            return;
        Rect focus = Bounds();
        const float inset = thickness * 0.5f;
        focus.x += inset;
        focus.y += inset;
        focus.width = LKT::Max(0.0f, focus.width - thickness);
        focus.height = LKT::Max(0.0f, focus.height - thickness);
        context.DrawRoundedRectangle(focus, LKT::Max(0.0f, EffectiveCornerRadius() - inset),
                                     color, thickness, style);
    }

    void Button::DrawSplitContent(RenderContext& context, const Rect& bounds, const Color& foreground)
    {
        const Rect secondary = SplitBounds();
        Rect primary = bounds;
        primary.width -= secondary.width;
        context.PushRoundedClip(bounds, EffectiveCornerRadius());
        for (int part = 1; part <= 2; ++part)
        {
            const Rect rect = part == 1 ? primary : secondary;
            if (m_enabled && !m_loading && (part == 1 || m_splitEnabled))
            {
                if (m_hovered && m_hoverPart == part)
                    context.FillRectangle(rect, m_hoverBackExplicit ? m_hoverBackColor :
                                           Color{1.0f, 1.0f, 1.0f, 0.075f});
                if (m_pressed && m_pressedPart == part)
                    context.FillRectangle(rect, m_pressedBackExplicit ? m_pressedBackColor :
                                           Color{0.0f, 0.0f, 0.0f, 0.18f});
            }
        }
        Color separator = foreground;
        separator.a *= 0.35f;
        context.DrawLine({secondary.x, bounds.y + 6.0f},
                         {secondary.x, bounds.y + bounds.height - 6.0f}, separator, 1.0f);
        context.PushClip(primary);
        DrawContent(context, primary, foreground);
        context.PopClip();
        Color iconColor = foreground;
        if (!m_splitEnabled || !m_enabled || m_loading)
            iconColor.a *= 0.40f;
        const float size = LKT::Min(16.0f, secondary.width);
        Icon::DrawNamed(context, m_splitIcon,
                        {secondary.x + (secondary.width - size) * 0.5f,
                         secondary.y + (secondary.height - size) * 0.5f, size, size}, iconColor);
        if (IsFocused() && m_splitEnabled && m_keyboardPart == 2)
        {
            Rect focus = secondary;
            focus.x += 3.0f;
            focus.y += 3.0f;
            focus.width = LKT::Max(0.0f, focus.width - 6.0f);
            focus.height = LKT::Max(0.0f, focus.height - 6.0f);
            context.DrawRoundedRectangle(focus, 3.0f, foreground, 1.0f, StrokeStyle::Dot);
        }
        context.PopRoundedClip();
    }

    void Button::RaiseClick()
    {
        if (!m_enabled || m_loading)
            return;
        RoutedEventArgs clickArgs{};
        clickArgs.source = this;
        OnClick();
        if (m_click)
            m_click(*this, clickArgs, m_clickContext);
    }
}

namespace LUI
{
    CursorKind Button::QueryCursor(Point point) const noexcept
    {
        return IsControlDisabled() || (m_split && !m_splitEnabled && SplitBounds().Contains(point)) ?
            CursorKind::Arrow : CursorKind::Hand;
    }

    void Button::OnMouseCaptureLost()
    {
        m_pressedPart = 0;
        m_pressed = false;
        InvalidateVisual();
    }

}
