#include <LumaUI/UI/ProgressBar.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace
{
    constexpr float Pi = 3.14159265358979323846f;

    int ArcCoordinate(float radius, float degrees, bool vertical)
    {
        const float radians = degrees * Pi / 180.0f;
        return static_cast<int>(5000.0f + radius * (vertical ? sinf(radians) : cosf(radians)) + 0.5f);
    }
}

namespace LUI
{
    ProgressBar::ProgressBar()
    {
        SetCornerRadius(6.0f);
    }

    ProgressBar::~ProgressBar()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    double ProgressBar::ClampValue(double value) const noexcept
    {
        return value < m_minimum ? m_minimum : (value > m_maximum ? m_maximum : value);
    }

    void ProgressBar::StopAnimation() noexcept
    {
        m_animating = false;
        m_displayValue = m_value;
        m_animationFrom = m_value;
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void ProgressBar::RangeChanged() noexcept
    {
        const double previous = m_value;
        m_value = ClampValue(m_value);
        StopAnimation();
        if (previous != m_value)
            NotifyPropertyChanged(L"Value");
        InvalidateVisual();
    }

    void ProgressBar::SetMinimum(double value) noexcept
    {
        if (!CheckAccess() || !isfinite(value) || m_minimum == value)
            return;
        m_minimum = value;
        if (m_maximum < value)
            m_maximum = value;
        RangeChanged();
    }

    void ProgressBar::SetMaximum(double value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        const double next = value < m_minimum ? m_minimum : value;
        if (m_maximum == next)
            return;
        m_maximum = next;
        RangeChanged();
    }

    double ProgressBar::EvaluateDisplay(unsigned long long now) const noexcept
    {
        if (!m_animating || !m_animationDuration)
            return m_displayValue;
        const unsigned long long elapsed = now >= m_animationStart ? now - m_animationStart : 0;
        if (elapsed >= m_animationDuration)
            return m_value;
        const double t = static_cast<double>(elapsed) / m_animationDuration;
        const double ease = t * t * (3.0 - 2.0 * t);
        // Convex interpolation also remains finite for very large finite ranges.
        return ClampValue(m_animationFrom * (1.0 - ease) + m_value * ease);
    }

    double ProgressBar::DisplayedValue() const noexcept
    {
        return EvaluateDisplay(::GetTickCount64());
    }

    void ProgressBar::SetValue(double value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        const double next = ClampValue(value);
        if (next == m_value)
            return;
        const unsigned long long now = ::GetTickCount64();
        const double displayed = EvaluateDisplay(now);
        m_value = next;
        if (m_animationEnabled && m_animationDuration && OwningWindow() &&
            Bounds().width > 0.0f && Bounds().height > 0.0f && displayed != next)
        {
            m_displayValue = displayed;
            m_animationFrom = displayed;
            m_animationStart = now;
            m_animating = true;
            OwningWindow()->RegisterAnimationClient(this);
        }
        else
            StopAnimation();
        // Data-binding reads the target value immediately, never a transient frame.
        NotifyPropertyChanged(L"Value");
        InvalidateVisual();
    }

    void ProgressBar::SetAnimationEnabled(bool value) noexcept
    {
        if (!CheckAccess() || value == m_animationEnabled)
            return;
        m_animationEnabled = value;
        if (!value)
            StopAnimation();
        InvalidateVisual();
    }

    void ProgressBar::SetAnimationDuration(unsigned int milliseconds) noexcept
    {
        if (!CheckAccess())
            return;
        const unsigned long long now = ::GetTickCount64();
        m_displayValue = EvaluateDisplay(now);
        m_animationFrom = m_displayValue;
        m_animationStart = now;
        m_animationDuration = (milliseconds > 10000u ? 10000u : milliseconds);
        if (!m_animationDuration)
            StopAnimation();
        InvalidateVisual();
    }

    void ProgressBar::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Control::AttachToWindow(window);
        if (!window)
            StopAnimation();
        else if (m_animating)
            window->RegisterAnimationClient(this);
    }

    void ProgressBar::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_animating)
            return;
        m_displayValue = EvaluateDisplay(now);
        if (now >= m_animationStart && now - m_animationStart >= m_animationDuration)
            StopAnimation();
        // Time advances for occluded controls, but only a visible render pass
        // requests another paint. Reveal uses current progress, never restarts.
        InvalidateAnimationVisual();
    }

    void ProgressBar::SetProgressType(ProgressBarType value) noexcept
    {
        if (!CheckAccess() || m_type == value)
            return;
        m_type = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    void ProgressBar::SetSteps(unsigned int value) noexcept
    {
        if (!CheckAccess())
            return;
        m_steps = (value > 1000u ? 1000u : value);
        InvalidateVisual();
    }

    void ProgressBar::SetStepGap(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_stepGap = LKT::Clamp(value, 0.0f, 1000.0f);
        InvalidateVisual();
    }

    void ProgressBar::SetStrokeWidth(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_strokeWidth = LKT::Clamp(value, 0.0f, 1000.0f);
        InvalidateVisual();
    }

    void ProgressBar::SetRoundCaps(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_roundCaps = value;
        InvalidateVisual();
    }

    void ProgressBar::SetGapDegree(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_gapDegree = LKT::Clamp(value, 0.0f, 295.0f);
        InvalidateLayout();
        InvalidateVisual();
    }

    void ProgressBar::SetGapPlacement(ProgressGapPlacement value) noexcept
    {
        if (!CheckAccess())
            return;
        m_gapPlacement = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    void ProgressBar::SetTrackColor(const Color& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_trackColor = value;
        m_trackColorExplicit = true;
        InvalidateVisual();
    }

    void ProgressBar::ClearTrackColor() noexcept
    {
        if (!CheckAccess())
            return;
        m_trackColorExplicit = false;
        InvalidateVisual();
    }

    void ProgressBar::SetStatus(ProgressStatus value) noexcept
    {
        if (!CheckAccess())
            return;
        m_status = value;
        InvalidateVisual();
    }

    void ProgressBar::SetShowValue(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_showValue = value;
        InvalidateVisual();
    }

    Color ProgressBar::TrackColor() const noexcept
    {
        if (m_trackColorExplicit)
            return m_trackColor;
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(m_backBrush))
            return solid->GetColor();
        if (m_backColorExplicit && !m_backBrush)
            return m_backColor;
        return ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
    }

    Color ProgressBar::ActiveColor() const noexcept
    {
        if (m_foregroundExplicit)
            return m_foreground;
        if (m_status == ProgressStatus::Success)
            return Color::FromRgb(82, 196, 26);
        if (m_status == ProgressStatus::Exception)
            return ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(255, 77, 79));
        return ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
    }

    Size ProgressBar::MeasureOverride(const Size& availableSize)
    {
        if (m_type == ProgressBarType::Line)
            return {LKT::Min(availableSize.width, 260.0f), LKT::Min(availableSize.height, 24.0f)};
        const bool half = m_type == ProgressBarType::Dashboard && m_gapDegree == 180.0f &&
                          m_gapPlacement == ProgressGapPlacement::Bottom;
        return {LKT::Min(availableSize.width, 144.0f), LKT::Min(availableSize.height, half ? 104.0f : 144.0f)};
    }

    void ProgressBar::PaintValue(RenderContext& context, const Rect& rect, float ratio, float fontSize)
    {
        if (!m_showValue || rect.width < 16.0f || rect.height < 10.0f)
            return;
        if (m_status != ProgressStatus::Normal)
        {
            const float size = LKT::Min(22.0f, LKT::Min(rect.width, rect.height));
            Icon::DrawNamed(context, m_status == ProgressStatus::Success ? L"Check" : L"Close",
                            {rect.x + (rect.width - size) * 0.5f, rect.y + (rect.height - size) * 0.5f, size, size},
                            ActiveColor());
            return;
        }
        wchar_t text[32]{};
        swprintf_s(text, 32, L"%.0f%%", ratio * 100.0f);
        context.DrawText(LKT::String(text), rect, fontSize,
                         ResolveThemeColor(ThemeColorRole::Text, Color::White()),
                         DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void ProgressBar::PaintLine(RenderContext& context, const Rect& bounds, float ratio)
    {
        Rect track = bounds;
        if (m_strokeWidth > 0.0f)
        {
            track.height = LKT::Min(track.height, m_strokeWidth);
            track.y += (bounds.height - track.height) * 0.5f;
        }
        const Color rail = TrackColor();
        const Color active = ActiveColor();
        if (m_steps == 0)
        {
            const float radius = m_roundCaps ? LKT::Min(m_cornerRadius, track.height * 0.5f) : 0.0f;
            if (m_backBrush && !m_trackColorExplicit)
                context.FillRoundedRectangle(track, radius, *m_backBrush);
            else
                context.FillRoundedRectangle(track, radius, rail);
            Rect fill = track;
            fill.width *= ratio;
            if (fill.width > 0.0f)
                context.FillRoundedRectangle(fill, LKT::Min(radius, fill.width * 0.5f), active);
        }
        else
        {
            const float slot = track.width / m_steps;
            const float gap = m_steps == 1 ? 0.0f : LKT::Min(m_stepGap, slot * 0.8f);
            const float cellWidth = (track.width - gap * (m_steps - 1)) / m_steps;
            const float progress = ratio * m_steps;
            for (unsigned int i = 0; i < m_steps; ++i)
            {
                Rect cell{track.x + i * (cellWidth + gap), track.y, cellWidth, track.height};
                context.FillRectangle(cell, rail);
                const float portion = LKT::Clamp(progress - i, 0.0f, 1.0f);
                if (portion > 0.0f)
                {
                    cell.width *= portion;
                    context.FillRectangle(cell, active);
                }
            }
        }
        PaintValue(context, bounds, ratio, 12.0f);
    }

    void ProgressBar::PaintArc(RenderContext& context, const Rect& circle, float start, float sweep,
                               float stroke, const Color& color, bool round)
    {
        if (circle.width <= 0.0f || sweep <= 0.001f || color.a <= 0.0f)
            return;
        // Fixed integer viewBox avoids locale-dependent decimal separators in SVG.
        const float half = stroke * 5000.0f / circle.width;
        const float radius = LKT::Max(1.0f, 5000.0f - half - 10000.0f / circle.width);
        const float outer = radius + half;
        const float inner = LKT::Max(1.0f, radius - half);
        const int ro = static_cast<int>(outer + 0.5f);
        const int ri = static_cast<int>(inner + 0.5f);
        wchar_t path[768]{};
        if (sweep >= 359.999f)
        {
            swprintf_s(path, 768,
                       L"M%d 5000 A%d %d 0 1 1 %d 5000 A%d %d 0 1 1 %d 5000 "
                       L"L%d 5000 A%d %d 0 1 0 %d 5000 A%d %d 0 1 0 %d 5000 Z",
                       5000 + ro, ro, ro, 5000 - ro, ro, ro, 5000 + ro,
                       5000 + ri, ri, ri, 5000 - ri, ri, ri, 5000 + ri);
        }
        else
        {
            const float end = start + sweep;
            const int ox0 = ArcCoordinate(outer, start, false), oy0 = ArcCoordinate(outer, start, true);
            const int ox1 = ArcCoordinate(outer, end, false), oy1 = ArcCoordinate(outer, end, true);
            const int ix0 = ArcCoordinate(inner, start, false), iy0 = ArcCoordinate(inner, start, true);
            const int ix1 = ArcCoordinate(inner, end, false), iy1 = ArcCoordinate(inner, end, true);
            const int large = sweep > 180.0f ? 1 : 0;
            const int cap = LKT::Max(1, static_cast<int>(half + 0.5f));
            if (round)
            {
                swprintf_s(path, 768,
                           L"M%d %d A%d %d 0 %d 1 %d %d A%d %d 0 0 1 %d %d "
                           L"A%d %d 0 %d 0 %d %d A%d %d 0 0 1 %d %d Z",
                           ox0, oy0, ro, ro, large, ox1, oy1, cap, cap, ix1, iy1,
                           ri, ri, large, ix0, iy0, cap, cap, ox0, oy0);
            }
            else
            {
                swprintf_s(path, 768, L"M%d %d A%d %d 0 %d 1 %d %d L%d %d A%d %d 0 %d 0 %d %d Z",
                           ox0, oy0, ro, ro, large, ox1, oy1, ix1, iy1, ri, ri, large, ix0, iy0);
            }
        }
        context.DrawSvgPath(path, circle, 10000.0f, 10000.0f, color, 0.0f, true);
    }

    void ProgressBar::PaintRing(RenderContext& context, const Rect& bounds, float ratio)
    {
        const bool half = m_type == ProgressBarType::Dashboard && m_gapDegree == 180.0f &&
                          m_gapPlacement == ProgressGapPlacement::Bottom;
        const float textSpace = half && m_showValue ? 28.0f : 4.0f;
        const float diameter = LKT::Min(bounds.width, half ? LKT::Max(0.0f, bounds.height - textSpace) * 2.0f : bounds.height);
        if (diameter < 4.0f)
            return;
        const float occupiedHeight = half ? diameter * 0.5f + textSpace : diameter;
        const Rect circle{bounds.x + (bounds.width - diameter) * 0.5f,
                          bounds.y + (bounds.height - occupiedHeight) * 0.5f, diameter, diameter};
        const float stroke = LKT::Clamp(m_strokeWidth > 0.0f ? m_strokeWidth : diameter * 0.06f,
                                        0.5f, diameter * 0.45f);
        float start = -90.0f;
        float sweep = 360.0f;
        if (m_type == ProgressBarType::Dashboard)
        {
            float center = 90.0f;
            if (m_gapPlacement == ProgressGapPlacement::Top)
                center = 270.0f;
            else if (m_gapPlacement == ProgressGapPlacement::Left)
                center = 180.0f;
            else if (m_gapPlacement == ProgressGapPlacement::Right)
                center = 0.0f;
            start = center + m_gapDegree * 0.5f;
            sweep -= m_gapDegree;
        }
        const Color rail = TrackColor();
        const Color active = ActiveColor();
        if (m_steps == 0)
        {
            PaintArc(context, circle, start, sweep, stroke, rail, m_roundCaps);
            PaintArc(context, circle, start, sweep * ratio, stroke, active, m_roundCaps);
        }
        else
        {
            const float radius = LKT::Max(0.5f, (diameter - stroke) * 0.5f - 1.0f);
            const float slot = sweep / m_steps;
            const float gap = LKT::Min(m_stepGap * 180.0f / (Pi * radius), slot * 0.8f);
            const float segment = slot - gap;
            const float progress = ratio * m_steps;
            for (unsigned int i = 0; i < m_steps; ++i)
            {
                const float angle = start + i * slot + gap * 0.5f;
                PaintArc(context, circle, angle, segment, stroke, rail, false);
                PaintArc(context, circle, angle, segment * LKT::Clamp(progress - i, 0.0f, 1.0f),
                         stroke, active, false);
            }
        }
        const Rect label = half ? Rect{circle.x, circle.y + diameter * 0.5f - 4.0f, diameter, 28.0f} :
                                  Rect{circle.x + stroke, circle.y + diameter * 0.5f - 14.0f,
                                       LKT::Max(0.0f, diameter - stroke * 2.0f), 28.0f};
        PaintValue(context, label, ratio, LKT::Clamp(diameter * 0.14f, 10.0f, 22.0f));
    }

    void ProgressBar::OnRender(RenderContext& context)
    {
        Rect bounds = Bounds();
        bounds.x += m_padding.left;
        bounds.y += m_padding.top;
        bounds.width = LKT::Max(0.0f, bounds.width - m_padding.left - m_padding.right);
        bounds.height = LKT::Max(0.0f, bounds.height - m_padding.top - m_padding.bottom);
        if (bounds.width <= 0.0f || bounds.height <= 0.0f)
            return;
        const double displayed = DisplayedValue();
        const double span = m_maximum * 0.5 - m_minimum * 0.5;
        const float ratio = span <= 0.0 ? 0.0f :
            LKT::Clamp(static_cast<float>((displayed * 0.5 - m_minimum * 0.5) / span), 0.0f, 1.0f);
        context.PushClip(bounds);
        if (m_type == ProgressBarType::Line)
            PaintLine(context, bounds, ratio);
        else
            PaintRing(context, bounds, ratio);
        context.PopClip();
    }
}
