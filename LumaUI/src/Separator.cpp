#include <LumaUI/UI/Separator.h>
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
    Size Separator::MeasureOverride(const Size& availableSize)
    {
        const float hitExtent = m_resizable ? LKT::Max(6.0f, m_lineThickness) : m_lineThickness;
        return m_orientation == Orientation::Horizontal ? Size{availableSize.width, hitExtent}
                                                        : Size{hitExtent, availableSize.height};
    }

    bool Separator::FindResizeSiblings(UIElement*& before, UIElement*& after) const noexcept
    {
        before = nullptr;
        after = nullptr;
        Panel* panel = dynamic_cast<Panel*>(Parent());
        if (!panel)
            return false;
        for (LKT::usize i = 0; i < panel->ChildCount(); ++i)
        {
            if (panel->ChildAt(i) != this)
                continue;
            if (i == 0 || i + 1 >= panel->ChildCount())
                return false;
            before = panel->ChildAt(i - 1);
            after = panel->ChildAt(i + 1);
            return before != nullptr && after != nullptr;
        }
        return false;
    }

    void Separator::OnMouseEnter(MouseEventArgs& args)
    {
        (void)args;
        if (m_resizable && !m_hovered)
        {
            m_hovered = true;
            InvalidateVisual();
        }
    }

    void Separator::OnMouseLeave(MouseEventArgs& args)
    {
        (void)args;
        if (!m_dragging && m_hovered)
        {
            m_hovered = false;
            InvalidateVisual();
        }
    }

    void Separator::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_resizable || !FindResizeSiblings(m_before, m_after))
            return;
        m_dragging = true;
        m_dragStart = args.position;
        m_beforeStart = m_orientation == Orientation::Vertical ? m_before->Bounds().width : m_before->Bounds().height;
        m_afterStart = m_orientation == Orientation::Vertical ? m_after->Bounds().width : m_after->Bounds().height;
        if (m_orientation == Orientation::Vertical)
        {
            m_before->SetWidth(m_beforeStart);
            m_after->SetWidth(m_afterStart);
        }
        else
        {
            m_before->SetHeight(m_beforeStart);
            m_after->SetHeight(m_afterStart);
        }
        args.handled = true;
        InvalidateVisual();
    }

    void Separator::OnMouseMove(MouseEventArgs& args)
    {
        if (!m_dragging || !m_before || !m_after)
            return;
        const float delta =
            m_orientation == Orientation::Vertical ? args.position.x - m_dragStart.x : args.position.y - m_dragStart.y;
        const float total = m_beforeStart + m_afterStart;
        float beforeExtent = m_beforeStart + delta;
        beforeExtent =
            LKT::Clamp(beforeExtent, m_minimumPaneSize, LKT::Max(m_minimumPaneSize, total - m_minimumPaneSize));
        const float afterExtent = LKT::Max(m_minimumPaneSize, total - beforeExtent);
        if (m_orientation == Orientation::Vertical)
        {
            m_before->SetWidth(beforeExtent);
            m_after->SetWidth(afterExtent);
        }
        else
        {
            m_before->SetHeight(beforeExtent);
            m_after->SetHeight(afterExtent);
        }
        args.handled = true;
    }

    void Separator::OnMouseUp(MouseEventArgs& args)
    {
        if (!m_dragging)
            return;
        m_dragging = false;
        m_before = nullptr;
        m_after = nullptr;
        args.handled = true;
        InvalidateVisual();
    }

    void Separator::OnRender(RenderContext& context)
    {
        Color line = m_colorExplicit ? m_color : ResolveThemeColor(ThemeColorRole::Border, m_color);
        if (m_resizable && (m_hovered || m_dragging))
            line = ResolveThemeColor(ThemeColorRole::Accent, line);
        if (m_orientation == Orientation::Horizontal)
            context.DrawLine({Bounds().x, Bounds().y + Bounds().height * 0.5f},
                             {Bounds().x + Bounds().width, Bounds().y + Bounds().height * 0.5f},
                             line,
                             m_lineThickness);
        else
            context.DrawLine({Bounds().x + Bounds().width * 0.5f, Bounds().y},
                             {Bounds().x + Bounds().width * 0.5f, Bounds().y + Bounds().height},
                             line,
                             m_lineThickness);
    }
}
