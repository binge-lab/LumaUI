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
    namespace
    {
        Color CompositeButtonColor(const Color& color, const Color& background) noexcept
        {
            const float alpha = LKT::Clamp(color.a, 0.0f, 1.0f);
            return {color.r * alpha + background.r * (1.0f - alpha),
                    color.g * alpha + background.g * (1.0f - alpha),
                    color.b * alpha + background.b * (1.0f - alpha), 1.0f};
        }

        Color MixButtonColor(const Color& a, const Color& b, float amount) noexcept
        {
            return {a.r + (b.r - a.r) * amount, a.g + (b.g - a.g) * amount,
                    a.b + (b.b - a.b) * amount, 1.0f};
        }

        float LinearButtonChannel(float value) noexcept
        {
            value = LKT::Clamp(value, 0.0f, 1.0f);
            return value <= 0.04045f ? value / 12.92f : powf((value + 0.055f) / 1.055f, 2.4f);
        }

        float ButtonLuminance(const Color& color) noexcept
        {
            return 0.2126f * LinearButtonChannel(color.r) + 0.7152f * LinearButtonChannel(color.g) +
                   0.0722f * LinearButtonChannel(color.b);
        }

        float MinimumButtonContrast(const Color& color, float low, float high) noexcept
        {
            const float luminance = ButtonLuminance(color);
            if (luminance >= low && luminance <= high)
                return 1.0f;
            return luminance < low ? (low + 0.05f) / (luminance + 0.05f)
                                   : (luminance + 0.05f) / (high + 0.05f);
        }
    }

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
        (void)rect;
        (void)cornerRadius;
        return false;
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

    Color Button::ReadableForeground(const Color& preferred, const Color& first, const Color& last) const noexcept
    {
        if (m_foregroundExplicit)
            return m_foreground;

        const float firstLuminance = ButtonLuminance(first);
        const float lastLuminance = ButtonLuminance(last);
        float low = LKT::Min(firstLuminance, lastLuminance);
        const float high = LKT::Max(firstLuminance, lastLuminance);
        if (fabsf(first.r - last.r) + fabsf(first.g - last.g) + fabsf(first.b - last.b) > 0.001f)
        {
            // Linear-gradient luminance is convex; include its darkest interior
            // point as well as its endpoints when choosing one label color.
            float left = 0.0f;
            float right = 1.0f;
            for (int i = 0; i < 16; ++i)
            {
                const float a = left + (right - left) / 3.0f;
                const float b = right - (right - left) / 3.0f;
                if (ButtonLuminance(MixButtonColor(first, last, a)) <
                    ButtonLuminance(MixButtonColor(first, last, b)))
                    right = b;
                else
                    left = a;
            }
            low = LKT::Min(low, ButtonLuminance(MixButtonColor(first, last, (left + right) * 0.5f)));
        }

        Color text = preferred;
        text.a = 1.0f;
        const float required = 4.5f;
        if (MinimumButtonContrast(text, low, high) >= required)
            return text;
        const Color black = Color::Black();
        const Color white = Color::White();
        const Color target = MinimumButtonContrast(black, low, high) >= MinimumButtonContrast(white, low, high)
                                 ? black : white;
        // A gradient spanning both black and white cannot support one fully
        // contrasting label. Keep its explicit brush and choose the better end.
        if (MinimumButtonContrast(target, low, high) < required)
            return target;
        float left = 0.0f;
        float right = 1.0f;
        for (int i = 0; i < 16; ++i)
        {
            const float middle = (left + right) * 0.5f;
            if (MinimumButtonContrast(MixButtonColor(text, target, middle), low, high) >= required)
                right = middle;
            else
                left = middle;
        }
        return MixButtonColor(text, target, right);
    }

    Color Button::EffectiveTextColor(ButtonVariant variant, ButtonColor colorMode,
                                    const Color& first, const Color& last, bool disabled) const noexcept
    {
        Color preferred = ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240));
        if (!m_enabled || disabled)
            preferred = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        else if (variant == ButtonVariant::Solid && !m_ghost)
            preferred = Color::White();
        else if (m_ghost || variant == ButtonVariant::Link || colorMode != ButtonColor::Default)
            preferred = SemanticColor(colorMode);
        return ReadableForeground(preferred, first, last);
    }

    void Button::ResolveButtonBackState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);
        if (!m_split)
            return;
        // Split hover/pressed Back is confined to the hit part. Focus/disabled
        // Back remains a full-button base, including when no normal Back exists.
        state.visualState = IsControlDisabled() ? ControlVisualState::Disabled
                                               : (IsFocused() ? ControlVisualState::Focused : ControlVisualState::Normal);
        state.backVisible = m_backBrush || m_backColorExplicit || m_borderEnabled;
        state.useBackBrush = m_backBrush != nullptr;
        state.backBrush = m_backBrush;
        state.backColor = m_backColorExplicit ? m_backColor
            : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        if ((IsControlDisabled() && m_disabledBackExplicit) ||
            (!IsControlDisabled() && IsFocused() && m_focusBackExplicit))
        {
            state.backVisible = true;
            state.useBackBrush = false;
            state.backBrush = nullptr;
            state.backColor = IsControlDisabled() ? m_disabledBackColor : m_focusBackColor;
        }
    }

    Color Button::StateBackOverlay(int part, bool& visible) const noexcept
    {
        visible = false;
        if (IsControlDisabled() || (part == 2 && !m_splitEnabled))
            return Color::Transparent();
        const bool pressed = m_pressed && (!m_split || m_pressedPart == part);
        const bool hovered = m_hovered && (!m_split || m_hoverPart == part);
        if (!pressed && !hovered)
            return Color::Transparent();
        if ((pressed && m_pressedBackExplicit) || (!pressed && m_hoverBackExplicit))
        {
            // Control already paints a non-split explicit state Back exactly.
            visible = m_split;
            return pressed ? m_pressedBackColor : m_hoverBackColor;
        }
        Color overlay = ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240));
        overlay.a = pressed ? 0.16f : 0.075f;
        visible = true;
        return overlay;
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
        const Color borderDefault = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        ControlAppearanceState backState{};
        ResolveButtonBackState(backState);
        Color first{};
        Color last{};
        ResolveBackdropColors(first, last);
        CompositeBackColors(backState, first, last);

        bool drawBorder = false;
        StrokeStyle borderStyle = StrokeStyle::Solid;
        Color border = colorMode == ButtonColor::Default ? borderDefault : semantic;

        if (!HasExplicitResolvedBack(backState) && !m_ghost)
        {
            Color fill = Color::Transparent();
            if (variant == ButtonVariant::Solid)
                fill = semantic;
            else if (variant == ButtonVariant::Filled)
            {
                fill = semantic;
                fill.a = 0.18f;
            }
            else if (variant == ButtonVariant::Outlined || variant == ButtonVariant::Dashed)
                fill = surface;
            if (!m_enabled && fill.a > 0.0f)
                fill = ResolveThemeColor(ThemeColorRole::SurfaceHover, surface);
            if (fill.a > 0.0f)
            {
                context.FillRoundedRectangle(bounds, radius, fill);
                first = CompositeButtonColor(fill, first);
                last = CompositeButtonColor(fill, last);
            }
        }

        if (!m_borderEnabled && (variant == ButtonVariant::Outlined || variant == ButtonVariant::Dashed || m_ghost))
        {
            drawBorder = true;
            borderStyle = variant == ButtonVariant::Dashed ? StrokeStyle::Dash : m_borderStyle;
            if (m_borderColorExplicit || (IsControlDisabled() && m_disabledBorderExplicit) ||
                (!IsControlDisabled() && IsPressed() && m_pressedBorderExplicit) ||
                (!IsControlDisabled() && !IsPressed() && IsPointerWithin() && m_hoverBorderExplicit))
                border = backState.borderColor;
            else if (IsControlDisabled())
            {
                border = borderDefault;
                border.a *= 0.72f;
            }
        }
        if (drawBorder)
            context.DrawRoundedRectangle(bounds, radius, border, m_borderThickness, borderStyle);

        if (!m_split)
        {
            bool visible = false;
            const Color overlay = StateBackOverlay(1, visible);
            if (visible)
            {
                context.FillRoundedRectangle(bounds, radius, overlay);
                first = CompositeButtonColor(overlay, first);
                last = CompositeButtonColor(overlay, last);
            }
        }

        if (m_split)
            DrawSplitContent(context, bounds, first, last);
        else
        {
            context.PushRoundedClip(bounds, radius);
            DrawContent(context, bounds, EffectiveTextColor(variant, colorMode, first, last));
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
        ControlAppearanceState state{};
        ResolveButtonBackState(state);
        state.cornerRadius = EffectiveCornerRadius();
        RenderBack(context, state);
    }

    void Button::OnRenderBorder(RenderContext& context)
    {
        Control::OnRenderBorder(context);
    }

    void Button::DrawSplitContent(RenderContext& context, const Rect& bounds, const Color& first, const Color& last)
    {
        const Rect secondary = SplitBounds();
        Rect primary = bounds;
        primary.width -= secondary.width;
        Color foregrounds[2]{};
        context.PushRoundedClip(bounds, EffectiveCornerRadius());
        for (int part = 1; part <= 2; ++part)
        {
            const Rect rect = part == 1 ? primary : secondary;
            Color start = first;
            Color end = last;
            bool visible = false;
            const Color overlay = StateBackOverlay(part, visible);
            if (visible)
            {
                context.FillRectangle(rect, overlay);
                start = CompositeButtonColor(overlay, start);
                end = CompositeButtonColor(overlay, end);
            }
            foregrounds[part - 1] = EffectiveTextColor(EffectiveVariant(), EffectiveButtonColor(), start, end,
                                                      part == 2 && !m_splitEnabled);
        }
        Color separator = foregrounds[0];
        separator.a *= 0.35f;
        context.DrawLine({secondary.x, bounds.y + 6.0f},
                         {secondary.x, bounds.y + bounds.height - 6.0f}, separator, 1.0f);
        context.PushClip(primary);
        DrawContent(context, primary, foregrounds[0]);
        context.PopClip();
        const float size = LKT::Min(16.0f, secondary.width);
        Icon::DrawNamed(context, m_splitIcon,
                        {secondary.x + (secondary.width - size) * 0.5f,
                         secondary.y + (secondary.height - size) * 0.5f, size, size}, foregrounds[1]);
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
