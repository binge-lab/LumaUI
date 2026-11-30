#include <LumaUI/UI/Docking.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    DockPane::DockPane()
    {
        SetFocusable(true);
        SetBackColor(Color::Transparent());
        SetClipToBounds(true);
        SetClipCornerRadius(6.0f);
    }

    Rect DockPane::TitleRect() const noexcept
    {
        return {Bounds().x, Bounds().y, Bounds().width, 30.0f};
    }

    Rect DockPane::CloseRect() const noexcept
    {
        return {Bounds().x + Bounds().width - 28.0f, Bounds().y + 4.0f, 22.0f, 22.0f};
    }

    Rect DockPane::PinRect() const noexcept
    {
        return {Bounds().x + Bounds().width - (m_closable ? 52.0f : 28.0f), Bounds().y + 4.0f, 22.0f, 22.0f};
    }

    bool DockPane::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        rect = Bounds();
        cornerRadius = 6.0f;
        return true;
    }

    Size DockPane::MeasureOverride(const Size& a)
    {
        Size d{120.0f, 80.0f};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* c = ChildAt(i);
            if (c)
            {
                c->Measure({a.width, LKT::Max(0.0f, a.height - 30.0f)});
                d.width = LKT::Max(d.width, c->DesiredSize().width);
                d.height = LKT::Max(d.height, c->DesiredSize().height + 30.0f);
            }
        }
        return {LKT::Min(a.width, d.width), LKT::Min(a.height, d.height)};
    }

    void DockPane::ArrangeOverride(const Size&)
    {
        Rect r = Bounds();
        r.y += 30.0f;
        r.height = LKT::Max(0.0f, r.height - 30.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* c = ChildAt(i);
            if (c)
                c->Arrange(r);
        }
    }

    void DockPane::OnRender(RenderContext& c)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        c.FillRoundedRectangle(Bounds(), 6.0f, surface);
        c.FillRectangle(TitleRect(), hover);
        c.DrawRoundedRectangle(Bounds(), 6.0f, border, 1.0f);
        Rect tr = TitleRect();
        tr.x += 10.0f;
        tr.width = LKT::Max(0.0f, tr.width - 70.0f);
        c.DrawText(m_title, tr, 13.0f, text, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (m_pinnable)
            Icon::DrawNamed(c, L"Pin", PinRect(), text);
        if (m_closable)
            Icon::DrawNamed(c, L"Close", CloseRect(), text);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(c);
        }
    }

    void DockPane::OnMouseDown(MouseEventArgs& a)
    {
        Focus();
        if (m_closable && CloseRect().Contains(a.position))
        {
            DockManager* m = dynamic_cast<DockManager*>(Parent());
            if (m)
                m->ClosePane(this);
            a.handled = true;
            return;
        }
        if (TitleRect().Contains(a.position))
        {
            m_dragging = true;
            m_dragStart = a.position;
            DockManager* m = dynamic_cast<DockManager*>(Parent());
            if (m)
                m->BeginDockDrag(this, a.position);
            a.handled = true;
        }
    }

    void DockPane::OnMouseMove(MouseEventArgs& a)
    {
        if (m_dragging)
        {
            DockManager* m = dynamic_cast<DockManager*>(Parent());
            if (m)
                m->UpdateDockDrag(a.position);
            a.handled = true;
        }
    }

    void DockPane::OnMouseUp(MouseEventArgs& a)
    {
        if (m_dragging)
        {
            m_dragging = false;
            DockManager* m = dynamic_cast<DockManager*>(Parent());
            if (m)
                m->EndDockDrag(a.position);
            a.handled = true;
        }
    }

    DockManager::DockManager()
    {
        SetBackColor(Color::Transparent());
        SetClipToBounds(true);
    }

    DockManager::~DockManager()
    {
        for (LKT::usize i = 0; i < m_retiredPanes.Count(); ++i)
            delete static_cast<DockPane*>(m_retiredPanes.At(i));
        m_retiredPanes.Clear();
    }

    Size DockManager::MeasureOverride(const Size& a)
    {
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* c = ChildAt(i);
            if (c)
                c->Measure(a);
        }
        return a;
    }

    void DockManager::ArrangeOverride(const Size&)
    {
        Rect remaining = Bounds();
        // First consume edge panes. Floating panes do not consume layout.
        for (int pass = 0; pass < 4; ++pass)
        {
            DockSide side = pass == 0   ? DockSide::Left
                            : pass == 1 ? DockSide::Right
                            : pass == 2 ? DockSide::Top
                                        : DockSide::Bottom;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                DockPane* p = dynamic_cast<DockPane*>(ChildAt(i));
                if (!p || p->Side() != side)
                    continue;
                Rect r = remaining;
                if (side == DockSide::Left)
                {
                    r.width = LKT::Min(p->PreferredSize(), remaining.width * 0.65f);
                    remaining.x += r.width;
                    remaining.width -= r.width;
                }
                else if (side == DockSide::Right)
                {
                    r.width = LKT::Min(p->PreferredSize(), remaining.width * 0.65f);
                    r.x = remaining.x + remaining.width - r.width;
                    remaining.width -= r.width;
                }
                else if (side == DockSide::Top)
                {
                    r.height = LKT::Min(p->PreferredSize(), remaining.height * 0.65f);
                    remaining.y += r.height;
                    remaining.height -= r.height;
                }
                else
                {
                    r.height = LKT::Min(p->PreferredSize(), remaining.height * 0.65f);
                    r.y = remaining.y + remaining.height - r.height;
                    remaining.height -= r.height;
                }
                p->Arrange(r);
            }
        }
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            DockPane* p = dynamic_cast<DockPane*>(ChildAt(i));
            if (!p)
                continue;
            if (p->Side() == DockSide::Center)
                p->Arrange(remaining);
            else if (p->Side() == DockSide::Float)
            {
                Rect f = p->FloatRect();
                f.x = Bounds().x + LKT::Clamp(f.x, 0.0f, LKT::Max(0.0f, Bounds().width - f.width));
                f.y = Bounds().y + LKT::Clamp(f.y, 0.0f, LKT::Max(0.0f, Bounds().height - f.height));
                p->Arrange(f);
            }
        }
    }

    DockSide DockManager::SideAt(Point p) const noexcept
    {
        if (!Bounds().Contains(p))
            return DockSide::Float;
        const float nx = (p.x - Bounds().x) / LKT::Max(1.0f, Bounds().width),
                    ny = (p.y - Bounds().y) / LKT::Max(1.0f, Bounds().height);
        if (nx < 0.22f)
            return DockSide::Left;
        if (nx > 0.78f)
            return DockSide::Right;
        if (ny < 0.22f)
            return DockSide::Top;
        if (ny > 0.78f)
            return DockSide::Bottom;
        return DockSide::Center;
    }

    Rect DockManager::PreviewRect(DockSide s) const noexcept
    {
        Rect r = Bounds();
        if (s == DockSide::Left)
            r.width *= 0.32f;
        else if (s == DockSide::Right)
        {
            r.width *= 0.32f;
            r.x = Bounds().x + Bounds().width - r.width;
        }
        else if (s == DockSide::Top)
            r.height *= 0.32f;
        else if (s == DockSide::Bottom)
        {
            r.height *= 0.32f;
            r.y = Bounds().y + Bounds().height - r.height;
        }
        else if (s == DockSide::Center)
        {
            r.x += r.width * 0.18f;
            r.y += r.height * 0.18f;
            r.width *= 0.64f;
            r.height *= 0.64f;
        }
        else
            r = {};
        return r;
    }

    void DockManager::BeginDockDrag(DockPane* p, Point pt) noexcept
    {
        m_dragPane = p;
        m_lastDrag = pt;
        m_previewSide = SideAt(pt);
        InvalidateVisual();
    }

    void DockManager::UpdateDockDrag(Point pt) noexcept
    {
        if (!m_dragPane)
            return;
        m_lastDrag = pt;
        m_previewSide = SideAt(pt);
        InvalidateVisual();
    }

    void DockManager::EndDockDrag(Point pt) noexcept
    {
        if (!m_dragPane)
            return;
        DockSide s = SideAt(pt);
        if (s == DockSide::Float)
        {
            Rect f = m_dragPane->FloatRect();
            f.x = pt.x - Bounds().x - 40.0f;
            f.y = pt.y - Bounds().y - 14.0f;
            m_dragPane->SetFloatRect(f);
        }
        m_dragPane->SetDockSide(s);
        m_dragPane = nullptr;
        m_previewSide = DockSide::Float;
        InvalidateLayout();
        InvalidateVisual();
    }

    void DockManager::CancelDockDrag() noexcept
    {
        m_dragPane = nullptr;
        m_previewSide = DockSide::Float;
        InvalidateVisual();
    }

    bool DockManager::ClosePane(DockPane* pane)
    {
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            if (ChildAt(i) != pane)
                continue;
            if (!m_retiredPanes.Add(pane))
                return false;
            const bool removed = RemoveChildAt(i, false);
            if (!removed)
                m_retiredPanes.RemoveAt(m_retiredPanes.Count() - 1);
            InvalidateLayout();
            InvalidateVisual();
            return removed;
        }
        return false;
    }

    void DockManager::OnRender(RenderContext& c)
    {
        if (BackBrush())
            c.FillRectangle(Bounds(), *BackBrush());
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(c);
        }
        if (m_dragPane)
        {
            Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
            Color fill = accent;
            fill.a *= 0.18f;
            Rect p = PreviewRect(m_previewSide);
            if (p.width > 0 && p.height > 0)
            {
                c.FillRectangle(p, fill);
                c.DrawRectangle(p, accent, 1.5f);
            }
            const float cx = Bounds().x + Bounds().width * 0.5f, cy = Bounds().y + Bounds().height * 0.5f;
            const float s = 28.0f;
            Rect center{cx - s * 0.5f, cy - s * 0.5f, s, s};
            c.FillRoundedRectangle(center, 4.0f, fill);
            c.DrawRoundedRectangle(center, 4.0f, accent, 1.0f);
            Rect left{center.x - s - 4.0f, center.y, s, s}, right{center.x + s + 4.0f, center.y, s, s},
                top{center.x, center.y - s - 4.0f, s, s}, bottom{center.x, center.y + s + 4.0f, s, s};
            c.DrawRoundedRectangle(left, 4.0f, accent, 1.0f);
            c.DrawRoundedRectangle(right, 4.0f, accent, 1.0f);
            c.DrawRoundedRectangle(top, 4.0f, accent, 1.0f);
            c.DrawRoundedRectangle(bottom, 4.0f, accent, 1.0f);
        }
    }
}
