#include <LumaUI/UI/AnchorItem.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/UI/Anchor.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    AnchorItem::AnchorItem()
    {
        SetFocusable(true);
        SetCornerRadius(6.0f);
    }

    void AnchorItem::OnMouseEnter(MouseEventArgs&)
    {
        m_hovered = true;
        InvalidateVisual();
    }

    void AnchorItem::OnMouseLeave(MouseEventArgs&)
    {
        m_hovered = false;
        InvalidateVisual();
    }

    void AnchorItem::OnMouseDown(MouseEventArgs& args)
    {
        Anchor* owner = dynamic_cast<Anchor*>(Parent());
        if (owner)
            owner->NavigateTo(this);
        args.handled = true;
    }

    void AnchorItem::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE)
        {
            Anchor* owner = dynamic_cast<Anchor*>(Parent());
            if (owner)
                owner->NavigateTo(this);
            args.handled = true;
        }
    }

    Size AnchorItem::MeasureOverride(const Size& availableSize)
    {
        const float width = 30.0f + static_cast<float>(m_title.Length()) * 7.8f + static_cast<float>(m_level) * 16.0f;
        return {LKT::Min(availableSize.width, LKT::Max(72.0f, width)), LKT::Min(availableSize.height, 34.0f)};
    }

    void AnchorItem::OnRender(RenderContext& context)
    {
        const Rect b = Bounds();
        if (m_hovered || m_active)
            context.FillRoundedRectangle(
                b,
                6.0f,
                m_active ? ResolveThemeColor(ThemeColorRole::Selection, Color::FromArgb(60, 124, 58, 237))
                         : ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59)));
        Rect text{b.x + 12.0f + static_cast<float>(m_level) * 16.0f, b.y, LKT::Max(0.0f, b.width - 16.0f), b.height};
        context.DrawText(m_title,
                         text,
                         14.0f,
                         m_active ? ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237))
                                  : ResolveThemeColor(ThemeColorRole::Text, Color::White()),
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    CursorKind AnchorItem::QueryCursor(Point) const noexcept
    {
        return CursorKind::Hand;
    }

}
