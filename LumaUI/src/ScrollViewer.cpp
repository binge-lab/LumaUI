#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    void ScrollState::SetMetrics(float viewport, float extent) noexcept
    {
        m_viewport = LKT::Max(0.0f, viewport);
        m_extent = LKT::Max(0.0f, extent);
        SetOffset(m_offset);
    }

    bool ScrollState::SetOffset(float value) noexcept
    {
        const float next = LKT::Clamp(value, 0.0f, MaxOffset());
        if (next == m_offset)
            return false;
        m_offset = next;
        return true;
    }

    float ScrollState::MaxOffset() const noexcept
    {
        return LKT::Max(0.0f, m_extent - m_viewport);
    }

    float ScrollState::ThumbSize(float trackSize) const noexcept
    {
        if (m_extent <= 0.0f || m_extent <= m_viewport)
            return trackSize;
        return LKT::Max(22.0f, trackSize * (m_viewport / m_extent));
    }

    float ScrollState::ThumbOffset(float trackSize) const noexcept
    {
        const float maxOffset = MaxOffset();
        if (maxOffset <= 0.0f)
            return 0.0f;
        const float thumb = ThumbSize(trackSize);
        return (trackSize - thumb) * (m_offset / maxOffset);
    }

    Rect OverlayScrollBars::VerticalThumbRect() const noexcept
    {
        if (!m_vertical || m_vertical->MaxOffset() <= 0.0f)
            return {};
        const float track = LKT::Max(0.0f,
                                     m_bounds.height - m_inset * 2.0f -
                                         (m_horizontal && m_horizontal->MaxOffset() > 0.0f ? m_thickness : 0.0f));
        const float thumb = m_vertical->ThumbSize(track);
        return {m_bounds.x + m_bounds.width - m_inset - m_thickness,
                m_bounds.y + m_inset + m_vertical->ThumbOffset(track),
                m_thickness,
                thumb};
    }

    Rect OverlayScrollBars::HorizontalThumbRect() const noexcept
    {
        if (!m_horizontal || m_horizontal->MaxOffset() <= 0.0f)
            return {};
        const float track = LKT::Max(0.0f,
                                     m_bounds.width - m_inset * 2.0f -
                                         (m_vertical && m_vertical->MaxOffset() > 0.0f ? m_thickness : 0.0f));
        const float thumb = m_horizontal->ThumbSize(track);
        return {m_bounds.x + m_inset + m_horizontal->ThumbOffset(track),
                m_bounds.y + m_bounds.height - m_inset - m_thickness,
                thumb,
                m_thickness};
    }

    bool OverlayScrollBars::IsInteractiveAt(Point point) const noexcept
    {
        if (!Visible())
            return false;
        const Rect vertical = VerticalThumbRect();
        const Rect horizontal = HorizontalThumbRect();
        return (vertical.width > 0.0f && vertical.Contains(point)) ||
               (horizontal.height > 0.0f && horizontal.Contains(point));
    }

    bool OverlayScrollBars::OnMouseDown(Point point) noexcept
    {
        if (!Visible())
            return false;
        Rect vertical = VerticalThumbRect();
        if (vertical.width > 0.0f && vertical.Contains(point))
        {
            m_dragVertical = true;
            m_dragStart = point;
            m_dragStartOffset = m_vertical->Offset();
            return true;
        }
        Rect horizontal = HorizontalThumbRect();
        if (horizontal.height > 0.0f && horizontal.Contains(point))
        {
            m_dragHorizontal = true;
            m_dragStart = point;
            m_dragStartOffset = m_horizontal->Offset();
            return true;
        }
        return false;
    }

    bool OverlayScrollBars::OnMouseMove(Point point) noexcept
    {
        bool changed = false;
        if (m_dragVertical && m_vertical)
        {
            const float track = LKT::Max(0.0f,
                                         m_bounds.height - m_inset * 2.0f -
                                             (m_horizontal && m_horizontal->MaxOffset() > 0.0f ? m_thickness : 0.0f));
            const float movable = LKT::Max(1.0f, track - m_vertical->ThumbSize(track));
            changed = m_vertical->SetOffset(m_dragStartOffset +
                                            (point.y - m_dragStart.y) * m_vertical->MaxOffset() / movable) ||
                      changed;
        }
        if (m_dragHorizontal && m_horizontal)
        {
            const float track = LKT::Max(0.0f,
                                         m_bounds.width - m_inset * 2.0f -
                                             (m_vertical && m_vertical->MaxOffset() > 0.0f ? m_thickness : 0.0f));
            const float movable = LKT::Max(1.0f, track - m_horizontal->ThumbSize(track));
            changed = m_horizontal->SetOffset(m_dragStartOffset +
                                              (point.x - m_dragStart.x) * m_horizontal->MaxOffset() / movable) ||
                      changed;
        }
        return changed;
    }

    bool OverlayScrollBars::OnMouseUp() noexcept
    {
        const bool wasDragging = IsDragging();
        m_dragHorizontal = false;
        m_dragVertical = false;
        return wasDragging;
    }

    void OverlayScrollBars::Draw(RenderContext& context) const
    {
        const Color thumbColor{0.76f, 0.82f, 0.92f, 0.82f};
        const Color trackColor{0.05f, 0.08f, 0.14f, 0.38f};
        Draw(context, trackColor, thumbColor);
    }

    void OverlayScrollBars::Draw(RenderContext& context, const Color& trackColor, const Color& thumbColor) const
    {
        if (!Visible())
            return;
        const Rect vertical = VerticalThumbRect();
        if (vertical.width > 0.0f)
        {
            context.FillRoundedRectangle(
                {vertical.x, m_bounds.y + m_inset, vertical.width, LKT::Max(0.0f, m_bounds.height - m_inset * 2.0f)},
                m_thickness * 0.5f,
                trackColor);
            context.FillRoundedRectangle(vertical, m_thickness * 0.5f, thumbColor);
        }
        const Rect horizontal = HorizontalThumbRect();
        if (horizontal.height > 0.0f)
        {
            context.FillRoundedRectangle({m_bounds.x + m_inset,
                                          horizontal.y,
                                          LKT::Max(0.0f, m_bounds.width - m_inset * 2.0f),
                                          horizontal.height},
                                         m_thickness * 0.5f,
                                         trackColor);
            context.FillRoundedRectangle(horizontal, m_thickness * 0.5f, thumbColor);
        }
    }

    ScrollViewer::ScrollViewer()
    {
        SetClipToBounds(true);
        SetFocusable(false);
        m_overlay.SetStates(&m_horizontal, &m_vertical);
    }

    ScrollViewer::~ScrollViewer()
    {
        delete m_content;
        m_content = nullptr;
    }

    void ScrollViewer::SyncOverlay() noexcept
    {
        m_overlay.SetBounds(Bounds());
    }

    UIElement* ScrollViewer::SetContent(UIElement* content)
    {
        if (!CheckAccess())
        {
            delete content;
            return nullptr;
        }
        if (m_content != content)
        {
            delete m_content;
            m_content = content;
        }
        if (m_content)
        {
            m_content->SetParent(this);
            if (OwningWindow())
                m_content->AttachToWindow(OwningWindow());
        }
        InvalidateLayout();
        return m_content;
    }

    void ScrollViewer::SetVerticalOffset(float value)
    {
        if (!CheckAccess())
            return;
        if (m_vertical.SetOffset(value))
        {
            ArrangeOverride({Bounds().width, Bounds().height});
            InvalidateVisual();
        }
    }

    void ScrollViewer::SetHorizontalScrollEnabled(bool value) noexcept
    {
        if (!CheckAccess() || m_horizontalScrollEnabled == value)
            return;
        m_horizontalScrollEnabled = value;
        if (!value)
            m_horizontal.SetOffset(0.0f);
        InvalidateLayout();
        InvalidateVisual();
    }

    void ScrollViewer::SetHorizontalOffset(float value)
    {
        if (!CheckAccess())
            return;
        if (m_horizontal.SetOffset(m_horizontalScrollEnabled ? value : 0.0f))
        {
            ArrangeOverride({Bounds().width, Bounds().height});
            InvalidateVisual();
        }
    }

    UIElement* ScrollViewer::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
            return nullptr;
        SyncOverlay();
        if (m_showScrollBars && m_overlay.IsInteractiveAt(point))
            return this;
        if (m_content)
        {
            if (UIElement* hit = m_content->HitTest(point))
                return hit;
        }
        return this;
    }

    UIElement* ScrollViewer::FindName(const LKT::String& name)
    {
        if (UIElement* own = FrameworkElement::FindName(name))
            return own;
        return m_content ? m_content->FindName(name) : nullptr;
    }

    void ScrollViewer::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);
        if (m_content)
            m_content->CollectFocusable(elements);
    }

    bool ScrollViewer::ProcessAccessKey(wchar_t key)
    {
        return FrameworkElement::ProcessAccessKey(key) || (m_content && m_content->ProcessAccessKey(key));
    }

    void ScrollViewer::AttachToWindow(Window* window)
    {
        FrameworkElement::AttachToWindow(window);
        if (m_content)
            m_content->AttachToWindow(window);
    }

    void ScrollViewer::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        InvalidateVisual();
    }

    void ScrollViewer::OnMouseEnter(MouseEventArgs&)
    {
        m_overlay.SetPointerWithin(true);
        InvalidateVisual();
    }

    void ScrollViewer::OnMouseLeave(MouseEventArgs&)
    {
        if (!m_overlay.IsDragging())
            m_overlay.SetPointerWithin(false);
        InvalidateVisual();
    }

    void ScrollViewer::OnMouseMove(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseMove(args.position))
        {
            ArrangeOverride({Bounds().width, Bounds().height});
            InvalidateVisual();
            args.handled = true;
        }
    }

    void ScrollViewer::OnMouseDown(MouseEventArgs& args)
    {
        SyncOverlay();
        if (m_showScrollBars && m_overlay.OnMouseDown(args.position))
        {
            args.handled = true;
            InvalidateVisual();
        }
    }

    void ScrollViewer::OnMouseUp(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseUp())
        {
            args.handled = true;
            InvalidateVisual();
        }
    }

    void ScrollViewer::OnMouseWheel(MouseWheelEventArgs& args)
    {
        const float lines = static_cast<float>(args.delta) / 120.0f;
        if (m_vertical.ScrollBy(-lines * m_wheelStep))
        {
            ArrangeOverride({Bounds().width, Bounds().height});
            InvalidateVisual();
        }
        m_overlay.SetPointerWithin(true);
        args.handled = true;
    }

    Size ScrollViewer::MeasureOverride(const Size& availableSize)
    {
        if (!m_content)
            return availableSize;
        const Size extended{m_horizontalScrollEnabled ? LKT::Max(availableSize.width, 100000.0f) : availableSize.width,
                            LKT::Max(availableSize.height, 100000.0f)};
        m_content->Measure(extended);
        return {LKT::Min(availableSize.width, m_content->DesiredSize().width),
                LKT::Min(availableSize.height, m_content->DesiredSize().height)};
    }

    void ScrollViewer::UpdateMetrics()
    {
        if (!m_content)
        {
            m_vertical.SetMetrics(Bounds().height, 0.0f);
            m_horizontal.SetMetrics(Bounds().width, 0.0f);
            return;
        }
        m_vertical.SetMetrics(Bounds().height, m_content->DesiredSize().height);
        m_horizontal.SetMetrics(Bounds().width,
                                m_horizontalScrollEnabled ? m_content->DesiredSize().width : Bounds().width);
    }

    void ScrollViewer::ArrangeOverride(const Size&)
    {
        if (m_content && !m_horizontalScrollEnabled)
            m_content->Measure({Bounds().width, 100000.0f});
        UpdateMetrics();
        SyncOverlay();
        if (!m_content)
            return;
        const float width =
            m_horizontalScrollEnabled ? LKT::Max(Bounds().width, m_content->DesiredSize().width) : Bounds().width;
        const float height = LKT::Max(Bounds().height, m_content->DesiredSize().height);
        m_content->Arrange({Bounds().x - m_horizontal.Offset(), Bounds().y - m_vertical.Offset(), width, height});
    }

    void ScrollViewer::OnRender(RenderContext& context)
    {
        SyncOverlay();
        if (m_content)
            m_content->Render(context);
        if (m_showScrollBars)
        {
            Color track = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
            Color thumb = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
            track.a *= 0.28f;
            thumb.a *= 0.78f;
            m_overlay.Draw(context, track, thumb);
        }
    }

    CursorKind ScrollViewer::QueryCursor(Point point) const noexcept
    {
        return m_showScrollBars && (m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point)) ? CursorKind::Hand
                                                                                                : CursorKind::Auto;
    }

}
