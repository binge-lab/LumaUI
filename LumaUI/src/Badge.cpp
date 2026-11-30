#include <LumaUI/UI/Badge.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <wchar.h>
#include <math.h>
#include <LumaUI/Core/Application.h>

namespace LUI
{
    Badge::Badge()
    {
        SetFocusable(false);
        SetIsTabStop(false);
        UpdateLabel();
    }

    Badge::~Badge()
    {
        if (m_target)
            m_target->UnregisterBadge(this);
    }

    void Badge::SetMode(BadgeMode value)
    {
        if (!CheckAccess() || m_mode == value)
            return;
        m_mode = value;
        Changed();
    }

    void Badge::SetRibbonInset(float value)
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_ribbonInset = LKT::Clamp(value, 0.0f, 1000.0f);
        Changed();
    }

    void Badge::SetRibbonOverhang(float value)
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_ribbonOverhang = LKT::Clamp(value, 0.0f, 32.0f);
        Changed();
    }

    void Badge::SetRibbonHeight(float value)
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_ribbonHeight = LKT::Clamp(value, 16.0f, 80.0f);
        Changed();
    }

    float Badge::RibbonLabelWidth() const noexcept
    {
        if (m_ribbonLabelWidth >= 0.0f)
            return m_ribbonLabelWidth;
        float width = 0.0f;
        Application* application = Application::Current();
        const float fontSize = m_small ? 12.0f : 14.0f;
        if (application && application->DWriteFactory())
        {
            RenderContext metrics(nullptr, application->DWriteFactory());
            width = metrics.MeasureText(m_label, fontSize).width;
        }
        if (width <= 0.0f)
        {
            for (LKT::usize i = 0; i < m_label.Length(); ++i)
                width += fontSize * (m_label[i] >= 0x2e80 ? 1.0f : 0.65f);
        }
        m_ribbonLabelWidth = ceilf(width);
        return m_ribbonLabelWidth;
    }

    bool Badge::LinkTarget(UIElement* target)
    {
        if (target == this || dynamic_cast<Badge*>(target))
            return false;
        if (target && OwningWindow() && target->OwningWindow() != OwningWindow())
            return false;
        if (target == m_target)
            return true;
        if (target && !target->RegisterBadge(this))
            return false;
        if (m_target)
            m_target->UnregisterBadge(this);
        m_target = target;
        Changed();
        return true;
    }

    bool Badge::SetTarget(UIElement* target)
    {
        if (!CheckAccess() || !LinkTarget(target))
            return false;
        m_targetName.Clear();
        return true;
    }

    void Badge::SetTargetName(const LKT::String& name)
    {
        if (!CheckAccess())
            return;
        LinkTarget(nullptr);
        m_targetName = name;
        if (OwningWindow())
        {
            LinkTarget(OwningWindow()->FindName(name));
            OwningWindow()->RequestLayout();
        }
        Changed();
    }

    void Badge::OnTargetDetached() noexcept
    {
        m_target = nullptr;
    }

    void Badge::Changed()
    {
        InvalidateVisual();
        if (m_target)
            m_target->InvalidateVisual();
    }

    void Badge::UpdateLabel()
    {
        m_ribbonLabelWidth = -1.0f;
        if (!m_text.IsEmpty())
            m_label = m_text;
        else
        {
            wchar_t buffer[48]{};
            if (m_count > m_overflowCount)
                swprintf_s(buffer, 48, L"%d+", m_overflowCount);
            else
                swprintf_s(buffer, 48, L"%d", m_count);
            m_label = buffer;
        }
    }

    void Badge::SetCount(int value)
    {
        if (!CheckAccess())
            return;
        m_count = LKT::Max(0, value);
        UpdateLabel();
        Changed();
        NotifyPropertyChanged(L"Count");
    }

    void Badge::SetOverflowCount(int value)
    {
        if (!CheckAccess())
            return;
        m_overflowCount = LKT::Max(0, value);
        UpdateLabel();
        Changed();
    }

    void Badge::SetShowZero(bool value)
    {
        if (CheckAccess())
        {
            m_showZero = value;
            Changed();
        }
    }

    void Badge::SetDot(bool value)
    {
        if (CheckAccess())
        {
            m_dot = value;
            Changed();
        }
    }

    void Badge::SetText(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_text = value;
        UpdateLabel();
        Changed();
    }

    void Badge::SetBadgeVisible(bool value)
    {
        if (CheckAccess())
        {
            m_visible = value;
            Changed();
        }
    }

    void Badge::SetBadgeColor(const Color& value)
    {
        if (CheckAccess())
        {
            m_badgeColor = value;
            m_colorExplicit = true;
            Changed();
        }
    }

    void Badge::ClearBadgeColor()
    {
        if (CheckAccess())
        {
            m_colorExplicit = false;
            Changed();
        }
    }

    void Badge::SetStatus(BadgeStatus value)
    {
        if (CheckAccess())
        {
            m_status = value;
            Changed();
        }
    }

    void Badge::SetPlacement(BadgePlacement value)
    {
        if (CheckAccess())
        {
            m_placement = value;
            Changed();
        }
    }

    void Badge::SetOffset(Point value)
    {
        if (CheckAccess())
        {
            m_offset = value;
            Changed();
        }
    }

    void Badge::SetSmall(bool value)
    {
        if (CheckAccess())
        {
            m_small = value;
            m_ribbonLabelWidth = -1.0f;
            Changed();
        }
    }

    bool Badge::IsDisplayed() const noexcept
    {
        return m_target && m_visible && Opacity() > 0.001f &&
               (m_dot || m_showZero || m_count > 0 || !m_text.IsEmpty());
    }

    Rect Badge::AdornmentBounds() const noexcept
    {
        if (!IsDisplayed())
            return {};
        if (m_mode == BadgeMode::Ribbon)
        {
            const Rect target = m_target->Bounds();
            const float width = LKT::Max(m_ribbonHeight, LKT::Min(360.0f, RibbonLabelWidth() + 20.0f));
            const bool left = m_placement == BadgePlacement::TopLeft || m_placement == BadgePlacement::BottomLeft;
            const bool bottom = m_placement == BadgePlacement::BottomLeft || m_placement == BadgePlacement::BottomRight;
            const float x = left ? target.x - m_ribbonOverhang : target.x + target.width - width + m_ribbonOverhang;
            const float y = bottom ? target.y + target.height - m_ribbonInset - m_ribbonHeight - m_ribbonOverhang :
                                     target.y + m_ribbonInset;
            // Include the fold in dirty/clip/occlusion bounds, not just the label.
            return {x + m_offset.x, y + m_offset.y, width, m_ribbonHeight + m_ribbonOverhang};
        }
        const float height = m_dot ? (m_small ? 6.0f : 8.0f) : (m_small ? 16.0f : 20.0f);
        const float size = m_small ? 10.0f : 12.0f;
        float width = height;
        if (!m_dot)
            width = LKT::Max(height, LKT::Min(180.0f, static_cast<float>(m_label.Length()) * size * 0.65f + 10.0f));
        const Rect target = m_target->Bounds();
        const bool left = m_placement == BadgePlacement::TopLeft || m_placement == BadgePlacement::BottomLeft;
        const bool bottom = m_placement == BadgePlacement::BottomLeft || m_placement == BadgePlacement::BottomRight;
        const float x = (left ? target.x : target.x + target.width) + m_offset.x;
        const float y = (bottom ? target.y + target.height : target.y) + m_offset.y;
        return {x - width * 0.5f, y - height * 0.5f, width, height};
    }

    Color Badge::Tone() const noexcept
    {
        if (m_colorExplicit)
            return m_badgeColor;
        switch (m_status)
        {
            case BadgeStatus::Success:
                return Color::FromRgb(82, 196, 26);
            case BadgeStatus::Processing:
                return ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
            case BadgeStatus::Warning:
                return ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(250, 173, 20));
            case BadgeStatus::Default:
                return ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(140, 140, 140));
            default:
                return ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(255, 77, 79));
        }
    }

    void Badge::DrawAttached(RenderContext& context)
    {
        const Rect rect = AdornmentBounds();
        if (rect.width <= 0.0f || !context.IsRectVisible(rect))
            return;
        const bool alpha = Opacity() < 0.999f;
        if (alpha)
            context.PushOpacity(rect, Opacity());
        if (m_mode == BadgeMode::Ribbon)
        {
            Rect body = rect;
            body.height = m_ribbonHeight;
            const Color color = Tone();
            const bool left = m_placement == BadgePlacement::TopLeft || m_placement == BadgePlacement::BottomLeft;
            Color fold = color;
            fold.r *= 0.55f;
            fold.g *= 0.55f;
            fold.b *= 0.55f;
            const Rect foldRect{left ? body.x : body.x + body.width - m_ribbonOverhang,
                                body.y + body.height, m_ribbonOverhang, m_ribbonOverhang};
            context.DrawSvgPath(left ? L"M0 0 H8 V8 Z" : L"M0 0 H8 L0 8 Z",
                                foldRect, 8.0f, 8.0f, fold, 0.0f, true);
            context.FillRoundedRectangle(body, 4.0f, color);
            context.PushClip(body);
            context.DrawText(m_label, body, m_small ? 12.0f : 14.0f,
                             m_foregroundExplicit ? m_foreground : Color::White(),
                             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            context.PopClip();
            if (alpha)
                context.PopOpacity();
            return;
        }
        context.FillRoundedRectangle(rect, rect.height * 0.5f, Tone());
        const Color outline = ResolveThemeColor(ThemeColorRole::Surface, Color::White());
        context.DrawRoundedRectangle(rect, rect.height * 0.5f, outline, 1.5f);
        if (!m_dot)
        {
            context.PushClip(rect);
            context.DrawText(m_label, rect, m_small ? 10.0f : 12.0f,
                             m_foregroundExplicit ? m_foreground : Color::White(),
                             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            context.PopClip();
        }
        if (alpha)
            context.PopOpacity();
    }
}
