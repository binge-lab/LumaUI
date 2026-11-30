#include <LumaUI/UI/TimelineItem.h>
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
    TimelineItem::TimelineItem()
    {
        SetFocusable(false);
    }

    Color TimelineItem::EffectiveDotColor() const noexcept
    {
        return m_dotColorExplicit ? m_dotColor : ResolveThemeColor(ThemeColorRole::Accent, m_dotColor);
    }

    Size TimelineItem::MeasureOverride(const Size& availableSize)
    {
        float height = m_title.IsEmpty() ? 50.0f : 66.0f;
        return {LKT::Min(availableSize.width, 420.0f), LKT::Min(availableSize.height, height)};
    }

    void TimelineItem::OnRender(RenderContext& context)
    {
        const Rect b = Bounds();
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        if (!m_title.IsEmpty())
            context.DrawText(m_title,
                             {b.x, b.y, b.width, 22.0f},
                             12.0f,
                             muted,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        context.DrawText(m_text,
                         {b.x,
                          b.y + (m_title.IsEmpty() ? 0.0f : 22.0f),
                          b.width,
                          LKT::Max(0.0f, b.height - (m_title.IsEmpty() ? 0.0f : 22.0f))},
                         14.0f,
                         text,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        if (m_loading)
            Icon::DrawNamed(context,
                            L"Loading",
                            {b.x + b.width - 20.0f, b.y + 2.0f, 16, 16},
                            EffectiveDotColor(),
                            static_cast<float>((::GetTickCount64() / 10) % 360));
    }
}
