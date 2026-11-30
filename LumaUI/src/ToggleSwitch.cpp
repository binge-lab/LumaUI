#include <LumaUI/UI/ToggleSwitch.h>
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
    ToggleSwitch::ToggleSwitch()
    {
        SetText(L"Toggle");
        SetBackColor(Color::Transparent());
        SetPadding(Thickness(0.0f));
        m_visualState = IsChecked() ? 1.0f : 0.0f;
    }

    ToggleSwitch::~ToggleSwitch()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void ToggleSwitch::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        ToggleButton::AttachToWindow(window);
        if (window && m_animating)
            window->RegisterAnimationClient(this);
    }

    void ToggleSwitch::StartToggleAnimation()
    {
        m_animationFrom = m_visualState;
        m_animationTo = IsChecked() ? 1.0f : 0.0f;
        m_animationStart = ::GetTickCount64();
        m_animating = true;
        if (OwningWindow())
            OwningWindow()->RegisterAnimationClient(this);
        InvalidateVisual();
    }

    void ToggleSwitch::OnClick()
    {
        ToggleButton::OnClick();
        StartToggleAnimation();
    }

    void ToggleSwitch::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_animating)
            return;
        if (m_animationStart == 0)
            m_animationStart = now;
        const unsigned long long elapsed = now - m_animationStart;
        float t =
            m_animationDuration == 0 ? 1.0f : static_cast<float>(elapsed) / static_cast<float>(m_animationDuration);
        if (t >= 1.0f)
            t = 1.0f;
        // smoothstep
        const float e = t * t * (3.0f - 2.0f * t);
        m_visualState = m_animationFrom + (m_animationTo - m_animationFrom) * e;
        InvalidateAnimationVisual();
        if (t >= 1.0f)
        {
            m_animating = false;
            m_visualState = m_animationTo;
            if (OwningWindow())
                OwningWindow()->UnregisterAnimationClient(this);
        }
    }

    bool ToggleSwitch::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        const Rect b = Bounds();
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() ||
                              !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        rect = {b.x, b.y + (b.height - 24.0f) * 0.5f, trackWidth, 24.0f};
        cornerRadius = 12.0f;
        return Focusable() && !IsControlDisabled() && b.width > 0.0f && b.height > 0.0f;
    }

    void ToggleSwitch::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);
        if (state.visualState == ControlVisualState::Focused && HasExplicitFocusBackColor())
        {
            // FocusBack colors only the track. Its alpha must not fade the knob,
            // inner content or label, or claim opaque coverage for the label area.
            state.backVisible = m_backBrush != nullptr || m_backColorExplicit || m_borderEnabled;
            state.useBackBrush = m_backBrush != nullptr;
            state.backBrush = m_backBrush;
            state.backColor = m_backColorExplicit ? m_backColor
                : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        }
    }

    void ToggleSwitch::OnRenderBorder(RenderContext& context)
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

    Size ToggleSwitch::MeasureOverride(const Size& availableSize)
    {
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() ||
                              !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        const float labelWidth =
            Text().IsEmpty() ? 0.0f : 10.0f + static_cast<float>(Text().Length()) * FontSize() * 0.58f;
        return {LKT::Min(availableSize.width, trackWidth + labelWidth), LKT::Min(availableSize.height, 30.0f)};
    }

    void ToggleSwitch::OnRender(RenderContext& context)
    {
        if (!m_animating)
            m_visualState = IsChecked() ? 1.0f : 0.0f;
        const Rect b = Bounds();
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() ||
                              !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        Rect track{b.x, b.y + (b.height - 24.0f) * 0.5f, trackWidth, 24.0f};
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        const Color offTrack = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(51, 65, 85));
        const Color handle = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color label = EffectiveForeground();
        const Color innerText = ResolveThemeColor(ThemeColorRole::WindowBack, Color::White());
        Color trackColor{offTrack.r + (accent.r - offTrack.r) * m_visualState,
                         offTrack.g + (accent.g - offTrack.g) * m_visualState,
                         offTrack.b + (accent.b - offTrack.b) * m_visualState,
                         offTrack.a + (accent.a - offTrack.a) * m_visualState};
        if (IsFocused() && !IsControlDisabled() && !IsPressed() && HasExplicitFocusBackColor())
            trackColor = m_focusBackColor;
        context.FillRoundedRectangle(track, 12.0f, trackColor);

        const float handleSize = 20.0f;
        const float leftX = track.x + 2.0f;
        const float rightX = track.x + track.width - handleSize - 2.0f;
        const float handleX = leftX + (rightX - leftX) * m_visualState;
        Rect knob{handleX, track.y + 2.0f, handleSize, handleSize};
        context.FillRoundedRectangle(knob, 10.0f, handle);

        const bool checkedSide = m_visualState >= 0.5f;
        const LKT::String& inner = checkedSide ? m_checkedText : m_uncheckedText;
        const LKT::String& icon = checkedSide ? m_checkedIcon : m_uncheckedIcon;
        Rect content = track;
        if (checkedSide)
        {
            content.x += 5.0f;
            content.width = LKT::Max(0.0f, knob.x - content.x - 3.0f);
        }
        else
        {
            content.x = knob.x + knob.width + 3.0f;
            content.width = LKT::Max(0.0f, track.x + track.width - content.x - 5.0f);
        }
        if (!icon.IsEmpty())
        {
            const float iconSize = 12.0f;
            const float rotation = m_rotateIcon ? m_visualState * 180.0f : 0.0f;
            Icon::DrawNamed(context,
                            icon,
                            {content.x + (content.width - iconSize) * 0.5f,
                             content.y + (content.height - iconSize) * 0.5f,
                             iconSize,
                             iconSize},
                            innerText,
                            rotation);
        }
        else if (!inner.IsEmpty())
        {
            context.DrawText(inner,
                             content,
                             LKT::Max(10.0f, FontSize() * 0.72f),
                             innerText,
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        if (!Text().IsEmpty())
            context.DrawText(
                Text(),
                {track.x + track.width + 10.0f, b.y, LKT::Max(0.0f, b.width - track.width - 10.0f), b.height},
                FontSize(),
                label,
                DWRITE_TEXT_ALIGNMENT_LEADING,
                DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
}
