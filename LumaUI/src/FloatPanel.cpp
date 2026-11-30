#include <LumaUI/UI/FloatPanel.h>
#include "FloatPanelContent.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <math.h>
#include <Windows.h>

namespace
{
    float Finite(float value, float fallback = 0.0f) noexcept
    {
        return value == value && value >= -10000000.0f && value <= 10000000.0f ? value : fallback;
    }

    float Positive(float value) noexcept
    {
        return LKT::Max(0.0f, Finite(value));
    }

    bool HasEdge(LUI::FloatPanelEdge edges, LUI::FloatPanelEdge edge) noexcept
    {
        return (static_cast<unsigned int>(edges) & static_cast<unsigned int>(edge)) != 0;
    }

    LUI::Rect Intersect(const LUI::Rect& a, const LUI::Rect& b) noexcept
    {
        const float x = LKT::Max(a.x, b.x);
        const float y = LKT::Max(a.y, b.y);
        return {x,
                y,
                LKT::Max(0.0f, LKT::Min(a.x + a.width, b.x + b.width) - x),
                LKT::Max(0.0f, LKT::Min(a.y + a.height, b.y + b.height) - y)};
    }

    LUI::Rect Union(const LUI::Rect& a, const LUI::Rect& b) noexcept
    {
        if (a.width <= 0.0f || a.height <= 0.0f)
            return b;
        if (b.width <= 0.0f || b.height <= 0.0f)
            return a;
        const float x = LKT::Min(a.x, b.x);
        const float y = LKT::Min(a.y, b.y);
        return {x, y, LKT::Max(a.x + a.width, b.x + b.width) - x, LKT::Max(a.y + a.height, b.y + b.height) - y};
    }

    bool SameRect(const LUI::Rect& a, const LUI::Rect& b) noexcept
    {
        return fabsf(a.x - b.x) < 0.01f && fabsf(a.y - b.y) < 0.01f && fabsf(a.width - b.width) < 0.01f &&
               fabsf(a.height - b.height) < 0.01f;
    }
}

namespace LUI
{
    FloatPanel::FloatPanel()
    {
        SetFocusable(false);
        SetClipToBounds(true);
        SetClipCornerRadius(m_cornerRadius);
    }

    FloatPanelMode FloatPanel::Mode() const noexcept
    {
        return m_mode;
    }

    void FloatPanel::SetMode(FloatPanelMode value) noexcept
    {
        if (!CheckAccess() || value == m_mode)
            return;
        InvalidateConfirmation();
        CancelDrag();
        if (m_drawerAnimating)
        {
            m_drawerAnimating = false;
            if (OwningWindow())
            {
                OwningWindow()->UnregisterAnimationClient(this);
            }
        }
        m_drawerProgress = m_open ? 1.0f : 0.0f;
        SetFocusable(value == FloatPanelMode::Drawer || value == FloatPanelMode::Dialog);
        // Preserve current placement when changing modes instead of jumping back
        // to the construction anchor. Initial XAML parsing has no viewport yet.
        if (m_hasViewport)
        {
            m_offset = Position();
            m_anchor = FloatPanelAnchor::TopLeft;
        }
        ResetAutoHide();
        const bool leavingDrawer =
            IsModalPresentation() && value != FloatPanelMode::Drawer && value != FloatPanelMode::Dialog;
        m_mode = value;
        m_snappedEdge = FloatPanelEdge::None;
        if (leavingDrawer)
        {
            if (!m_open && OwningWindow())
            {
                OwningWindow()->FinishModalPanelFocus(this);
            }
            else
            {
                m_drawerRestoreFocus = nullptr;
                m_drawerFocusPending = false;
            }
        }
        RefreshStandardContent();
    }

    void FloatPanel::SetAnchor(FloatPanelAnchor value) noexcept
    {
        if (!CheckAccess())
            return;
        CancelDrag();
        ResetAutoHide();
        m_anchor = value;
        m_snappedEdge = FloatPanelEdge::None;
        RefreshPlacement();
    }

    FloatPanelAnchor FloatPanel::Anchor() const noexcept
    {
        return m_anchor;
    }

    void FloatPanel::SetOffset(Point value) noexcept
    {
        if (!CheckAccess())
            return;
        CancelDrag();
        ResetAutoHide();
        m_offset = {Finite(value.x), Finite(value.y)};
        m_snappedEdge = FloatPanelEdge::None;
        RefreshPlacement();
    }

    Point FloatPanel::Offset() const noexcept
    {
        return m_offset;
    }

    void FloatPanel::SetPosition(Point value) noexcept
    {
        if (!CheckAccess())
            return;
        m_anchor = FloatPanelAnchor::TopLeft;
        SetOffset(value);
    }

    Point FloatPanel::Position() const noexcept
    {
        return m_hasViewport ? Point{m_layoutRect.x - m_viewport.x, m_layoutRect.y - m_viewport.y} : m_offset;
    }

    void FloatPanel::SetSnapEdges(FloatPanelEdge value) noexcept
    {
        if (!CheckAccess())
            return;
        CancelDrag();
        unsigned int mask = static_cast<unsigned int>(value) & 15u;
        ResetAutoHide();
        m_snapEdges = static_cast<FloatPanelEdge>(mask);
        m_snappedEdge = FloatPanelEdge::None;
        RefreshPlacement();
    }

    FloatPanelEdge FloatPanel::SnapEdges() const noexcept
    {
        return m_snapEdges;
    }

    FloatPanelEdge FloatPanel::SnappedEdge() const noexcept
    {
        return m_snappedEdge;
    }

    void FloatPanel::SetEdgeMargin(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_edgeMargin = Positive(value);
        RefreshPlacement();
    }

    float FloatPanel::EdgeMargin() const noexcept
    {
        return m_edgeMargin;
    }

    void FloatPanel::SetDragHandleVisible(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        CancelDrag();
        m_showDragHandle = value;
        RefreshPlacement();
    }

    bool FloatPanel::DragHandleVisible() const noexcept
    {
        return m_showDragHandle;
    }

    void FloatPanel::SetDragHandleHeight(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_handleHeight = LKT::Max(16.0f, Positive(value));
        RefreshPlacement();
    }

    float FloatPanel::DragHandleHeight() const noexcept
    {
        return m_handleHeight;
    }

    void FloatPanel::SetTitle(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_title = value;
        RefreshStandardContent();
        InvalidateVisual();
    }

    const LKT::String& FloatPanel::Title() const noexcept
    {
        return m_title;
    }

    void FloatPanel::SetPadding(const Thickness& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_padding = {Positive(value.left), Positive(value.top), Positive(value.right), Positive(value.bottom)};
        RefreshPlacement();
    }

    const Thickness& FloatPanel::Padding() const noexcept
    {
        return m_padding;
    }

    void FloatPanel::SetOrientation(Orientation value) noexcept
    {
        if (!CheckAccess())
            return;
        m_orientation = value;
        RefreshPlacement();
    }

    Orientation FloatPanel::GetOrientation() const noexcept
    {
        return m_orientation;
    }

    void FloatPanel::SetSpacing(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_spacing = Positive(value);
        RefreshPlacement();
    }

    float FloatPanel::Spacing() const noexcept
    {
        return m_spacing;
    }

    void FloatPanel::SetOpen(bool value)
    {
        if (!CheckAccess() || m_open == value || (value && !AllowsOpen()))
        {
            return;
        }
        if (value && m_mode == FloatPanelMode::Popover)
        {
            SyncAnchorTarget();
            if (OwningWindow() && !m_anchorAvailable)
            {
                return;
            }
        }
        InvalidateConfirmation();
        m_triggerOpenDue = m_triggerCloseDue = 0;
        m_triggerDismissed = !value;
        if (value)
        {
            EnsureStandardContent();
            RestartAutoClose();
        }
        if (IsModalPresentation())
        {
            SetDrawerOpen(value);
            RefreshStandardContent();
            return;
        }
        CancelDrag();
        ResetAutoHide();
        Window* window = OwningWindow();
        if (value && m_mode == FloatPanelMode::Popover && window)
        {
            m_popoverRestoreFocus = window->FocusedElement();
        }
        m_open = value;
        if (!value && window)
        {
            window->DeactivateFloatPanel(this);
        }
        RefreshStandardContent();
        if (value)
        {
            BringToFront();
            if (m_mode == FloatPanelMode::Popover && m_confirmation && window && m_standardContent)
            {
                if (UIElement* focus = m_standardContent->InitialFocus())
                {
                    window->FocusElement(focus);
                }
            }
        }
        else if (m_mode == FloatPanelMode::Popover && window)
        {
            // Focus(nullptr) from DeactivateFloatPanel only happens if focus was
            // inside this panel. Never steal a different control's new focus.
            UIElement* previous = m_popoverRestoreFocus;
            m_popoverRestoreFocus = nullptr;
            if (!window->FocusedElement() && previous && previous->OwningWindow() == window)
            {
                window->FocusElement(previous);
            }
        }
        NotifyPropertyChanged(L"IsOpen");
        if (m_openChanged)
        {
            m_openChanged(*this, value, m_openContext);
        }
    }

    bool FloatPanel::IsOpen() const noexcept
    {
        return m_open;
    }

    void FloatPanel::Open()
    {
        if (m_open)
            Reveal();
        else
            SetOpen(true);
    }

    void FloatPanel::Close()
    {
        SetOpen(false);
    }

    void FloatPanel::Toggle()
    {
        SetOpen(!m_open);
    }

    bool FloatPanel::IsDragging() const noexcept
    {
        return m_dragging;
    }

    void FloatPanel::CancelDrag()
    {
        FinishDrag(false);
    }

    void FloatPanel::BringToFront()
    {
        if (CheckAccess() && OwningWindow())
            OwningWindow()->BringFloatPanelToFront(this);
    }

    void FloatPanel::SetOpenChangedHandler(OpenChangedHandler handler, void* context) noexcept
    {
        if (!CheckAccess())
            return;
        m_openChanged = handler;
        m_openContext = context;
    }

    void FloatPanel::SetPositionChangedHandler(PositionChangedHandler handler, void* context) noexcept
    {
        if (!CheckAccess())
            return;
        m_positionChanged = handler;
        m_positionContext = context;
    }

    void FloatPanel::SetBorderColor(const Color& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_borderColor = value;
        m_borderColorExplicit = true;
        InvalidateVisual();
    }

    void FloatPanel::SetBorderThickness(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_borderThickness = Positive(value);
        RefreshPlacement();
    }

    float FloatPanel::BorderThickness() const noexcept
    {
        return m_borderThickness;
    }

    void FloatPanel::SetCornerRadius(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_cornerRadius = Positive(value);
        SetClipCornerRadius(m_cornerRadius);
        InvalidateVisual();
    }

    float FloatPanel::CornerRadius() const noexcept
    {
        return m_cornerRadius;
    }

    bool FloatPanel::IsInputEnabled() const noexcept
    {
        return m_open && !m_disabled && m_targetAvailable && (m_mode != FloatPanelMode::Popover || m_anchorAvailable) &&
               (!IsModalPresentation() || !m_drawerAnimating) && m_autoHideState == FloatPanelAutoHideState::Expanded;
    }

    bool FloatPanel::ProvidesOpaqueCoverage(Rect& coverage) const noexcept
    {
        if (!IsInputEnabled() || m_targetRequired || Opacity() < 0.999f || !ClipPath().IsEmpty() ||
            m_cornerRadius > 0.01f)
            return false;
        if (BackBrush())
            return Panel::ProvidesOpaqueCoverage(coverage);
        const Color fill = ResolveThemeColor(ThemeColorRole::Surface, Color::White());
        coverage = Bounds();
        return fill.a >= 0.999f && coverage.width > 0.0f && coverage.height > 0.0f;
    }

    Thickness FloatPanel::ContentInsets() const noexcept
    {
        const float handle = IsModalPresentation()
                                 ? 48.0f
                                 : (m_mode != FloatPanelMode::Popover && m_showDragHandle ? m_handleHeight : 0.0f);
        return {m_padding.left + m_borderThickness,
                m_padding.top + m_borderThickness + handle,
                m_padding.right + m_borderThickness,
                m_padding.bottom + m_borderThickness};
    }

    Size FloatPanel::MeasureOverride(const Size& availableSize)
    {
        EnsureStandardContent();
        const Thickness insets = ContentInsets();
        const Size inner = Deflate(availableSize, insets);
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure(inner);
            const Size size = child->DesiredSize();
            if (m_orientation == Orientation::Vertical)
            {
                desired.width = LKT::Max(desired.width, size.width);
                desired.height += size.height;
            }
            else
            {
                desired.width += size.width;
                desired.height = LKT::Max(desired.height, size.height);
            }
        }
        const float gaps = ChildCount() > 1 ? static_cast<float>(ChildCount() - 1) * m_spacing : 0.0f;
        if (m_orientation == Orientation::Vertical)
            desired.height += gaps;
        else
            desired.width += gaps;
        desired.width += insets.left + insets.right;
        desired.height += insets.top + insets.bottom;
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void FloatPanel::ArrangeOverride(const Size& finalSize)
    {
        const Thickness insets = ContentInsets();
        const Size inner = Deflate(finalSize, insets);
        const Rect r{Bounds().x + insets.left, Bounds().y + insets.top, inner.width, inner.height};
        float cursor = 0.0f;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            if (ChildCount() == 1)
            {
                child->Arrange(r);
            }
            else if (m_orientation == Orientation::Vertical)
            {
                const float height = LKT::Min(child->DesiredSize().height, LKT::Max(0.0f, inner.height - cursor));
                child->Arrange({r.x, r.y + cursor, inner.width, height});
                cursor += height + m_spacing;
            }
            else
            {
                const float width = LKT::Min(child->DesiredSize().width, LKT::Max(0.0f, inner.width - cursor));
                child->Arrange({r.x + cursor, r.y, width, inner.height});
                cursor += width + m_spacing;
            }
        }
    }

    Rect FloatPanel::WorkArea(const Rect& viewport) const noexcept
    {
        // Never make a negative viewport, even when the Window is smaller than the margin.
        const float dx = LKT::Min(m_edgeMargin, LKT::Max(0.0f, viewport.width * 0.5f));
        const float dy = LKT::Min(m_edgeMargin, LKT::Max(0.0f, viewport.height * 0.5f));
        return {viewport.x + dx,
                viewport.y + dy,
                LKT::Max(0.0f, viewport.width - dx * 2.0f),
                LKT::Max(0.0f, viewport.height - dy * 2.0f)};
    }

    void FloatPanel::Snap(Rect& r, const Rect& work, bool chooseEdge)
    {
        const float maxX = work.x + work.width - r.width;
        const float maxY = work.y + work.height - r.height;
        if (chooseEdge || !HasEdge(m_snapEdges, m_snappedEdge))
        {
            const FloatPanelEdge edges[] = {
                FloatPanelEdge::Left, FloatPanelEdge::Right, FloatPanelEdge::Top, FloatPanelEdge::Bottom};
            const float distances[] = {fabsf(r.x - work.x), fabsf(maxX - r.x), fabsf(r.y - work.y), fabsf(maxY - r.y)};
            float nearest = 1.0e20f;
            m_snappedEdge = FloatPanelEdge::None;
            for (int i = 0; i < 4; ++i)
            {
                if (HasEdge(m_snapEdges, edges[i]) && distances[i] < nearest)
                {
                    nearest = distances[i];
                    m_snappedEdge = edges[i];
                }
            }
            const bool vertical = m_snappedEdge == FloatPanelEdge::Left || m_snappedEdge == FloatPanelEdge::Right;
            const float travel = vertical ? maxY - work.y : maxX - work.x;
            m_edgeFraction = travel > 0.01f ? (vertical ? r.y - work.y : r.x - work.x) / travel : 0.0f;
            m_edgeFraction = LKT::Clamp(m_edgeFraction, 0.0f, 1.0f);
        }
        if (m_snappedEdge == FloatPanelEdge::Left || m_snappedEdge == FloatPanelEdge::Right)
        {
            r.x = m_snappedEdge == FloatPanelEdge::Left ? work.x : maxX;
            r.y = work.y + m_edgeFraction * (maxY - work.y);
        }
        else if (m_snappedEdge == FloatPanelEdge::Top || m_snappedEdge == FloatPanelEdge::Bottom)
        {
            r.x = work.x + m_edgeFraction * (maxX - work.x);
            r.y = m_snappedEdge == FloatPanelEdge::Top ? work.y : maxY;
        }
    }

    void FloatPanel::ArrangeInViewport(const Rect& viewport)
    {
        if (m_mode == FloatPanelMode::Dialog)
        {
            ArrangeDialogInViewport(viewport);
            return;
        }
        if (m_mode == FloatPanelMode::Popover)
        {
            ArrangePopoverInViewport(viewport);
            return;
        }
        if (m_mode == FloatPanelMode::Drawer)
        {
            ArrangeDrawerInViewport(viewport);
            return;
        }
        if (m_arranging)
            return;
        m_arranging = true;
        const Rect work = WorkArea(viewport);
        m_viewport = viewport;
        m_hasViewport = true;
        Measure({work.width, work.height});
        Rect r{viewport.x + m_offset.x,
               viewport.y + m_offset.y,
               LKT::Min(work.width, DesiredSize().width),
               LKT::Min(work.height, DesiredSize().height)};
        const float right = work.x + work.width - r.width;
        const float bottom = work.y + work.height - r.height;
        if (m_anchor == FloatPanelAnchor::TopRight || m_anchor == FloatPanelAnchor::Right ||
            m_anchor == FloatPanelAnchor::BottomRight)
            r.x = right - m_offset.x;
        else if (m_anchor == FloatPanelAnchor::Top || m_anchor == FloatPanelAnchor::Center ||
                 m_anchor == FloatPanelAnchor::Bottom)
            r.x = work.x + (work.width - r.width) * 0.5f + m_offset.x;
        if (m_anchor == FloatPanelAnchor::BottomLeft || m_anchor == FloatPanelAnchor::Bottom ||
            m_anchor == FloatPanelAnchor::BottomRight)
            r.y = bottom - m_offset.y;
        else if (m_anchor == FloatPanelAnchor::Left || m_anchor == FloatPanelAnchor::Center ||
                 m_anchor == FloatPanelAnchor::Right)
            r.y = work.y + (work.height - r.height) * 0.5f + m_offset.y;
        if (m_dragging)
        {
            r.x = m_dragPosition.x;
            r.y = m_dragPosition.y;
        }
        r.x = LKT::Clamp(r.x, work.x, right);
        r.y = LKT::Clamp(r.y, work.y, bottom);
        if (m_mode == FloatPanelMode::SnapEdges && !m_dragging)
            Snap(r, work, m_snappedEdge == FloatPanelEdge::None);
        // Re-measure against the clamped rectangle so wrapped text and layouts do
        // not keep a wider/stale desired height after a narrow Window resize.
        Measure({r.width, r.height});
        m_layoutRect = r;
        Arrange(r);
        // Layout changes only re-anchor presentation. They never turn auto-hide
        // into Close(), shrink children or overwrite the saved expanded position.
        if (!AutoHideEffective())
            ResetAutoHide();
        m_arranging = false;
    }

    void FloatPanel::RefreshPlacement()
    {
        if (m_arranging)
            return;
        if (m_targetRequired)
        {
            SyncPlacementTarget();
            if (m_targetAvailable)
                ArrangeInViewport(m_viewport);
        }
        else if (OwningWindow() && OwningWindow()->Handle())
            ArrangeInViewport(OwningWindow()->FloatPanelViewport());
        else if (m_hasViewport)
            ArrangeInViewport(m_viewport);
        InvalidateVisual();
        InvalidateCursor();
    }

    Rect FloatPanel::DragHandleRect() const noexcept
    {
        if (!m_showDragHandle || m_mode == FloatPanelMode::Popover)
            return {};
        const Rect r = Bounds();
        return {r.x + m_borderThickness,
                r.y + m_borderThickness,
                LKT::Max(0.0f, r.width - 2.0f * m_borderThickness),
                LKT::Min(m_handleHeight, LKT::Max(0.0f, r.height - 2.0f * m_borderThickness))};
    }

    UIElement* FloatPanel::HitTest(Point point)
    {
        if (IsModalPresentation())
        {
            if (!IsPresented() || !m_targetAvailable || Opacity() <= 0.001f || !DrawerMaskBounds().Contains(point))
            {
                return nullptr;
            }
            if (Bounds().Contains(point))
            {
                if (!IsInputEnabled() || DrawerCloseBounds().Contains(point))
                {
                    return this;
                }
                return Panel::HitTest(point);
            }
            return m_drawerMask ? this : nullptr;
        }
        if (!m_open || m_disabled || !m_targetAvailable || (m_mode == FloatPanelMode::Popover && !m_anchorAvailable) ||
            Opacity() <= 0.001f || (m_targetRequired && !m_attachmentClip.Contains(point)))
            return nullptr;
        if (m_autoHideState != FloatPanelAutoHideState::Expanded)
        {
            // Only the reveal band / still visible transition strip consumes input.
            // The old expanded footprint must not block the page below the panel.
            if (AutoHideActivationRect().Contains(point) || AutoHideContentClip().Contains(point))
                return this;
            return nullptr;
        }
        if (!IsPointInsideVisualClip(point))
            return nullptr;
        return Panel::HitTest(point);
    }

    bool FloatPanel::AcceptsPointerAction(Point point) const noexcept
    {
        if (IsModalPresentation())
        {
            return m_open && DrawerPartAt(point) != 0;
        }
        (void)point;
        // Hover restores the panel. A down message during the reveal delay is not
        // replayed onto a newly exposed Button and cannot accidentally start a drag.
        return IsInputEnabled();
    }

    void FloatPanel::CollectFocusable(LKT::PointerArray& elements)
    {
        if (IsInputEnabled())
            Panel::CollectFocusable(elements);
    }

    bool FloatPanel::ProcessAccessKey(wchar_t key)
    {
        return IsInputEnabled() && Panel::ProcessAccessKey(key);
    }

    CursorKind FloatPanel::QueryCursor(Point point) const noexcept
    {
        if (IsModalPresentation())
        {
            return m_open && DrawerPartAt(point) == 1 ? CursorKind::Hand : CursorKind::Arrow;
        }
        if (IsInputEnabled() && (m_mode == FloatPanelMode::Free || m_mode == FloatPanelMode::SnapEdges) &&
            m_showDragHandle && DragHandleRect().Contains(point))
            return CursorKind::SizeAll;
        return CursorKind::Arrow;
    }

    void FloatPanel::OnMouseDown(MouseEventArgs& args)
    {
        if (IsModalPresentation())
        {
            m_drawerPressedPart = m_open ? DrawerPartAt(args.position) : 0;
            args.handled = true;
            InvalidateVisual();
            return;
        }
        if (!IsInputEnabled() || (m_mode != FloatPanelMode::Free && m_mode != FloatPanelMode::SnapEdges) ||
            !m_hasViewport || !DragHandleRect().Contains(args.position))
            return;
        ResetAutoHide();
        BringToFront();
        m_dragging = true;
        m_dragPointerStart = args.position;
        m_dragOrigin = {m_layoutRect.x, m_layoutRect.y};
        m_dragPosition = m_dragOrigin;
        args.handled = true;
        InvalidateVisual();
    }

    void FloatPanel::OnMouseMove(MouseEventArgs& args)
    {
        if (IsModalPresentation())
        {
            const int part = DrawerPartAt(args.position);
            if (part != m_drawerHotPart)
            {
                m_drawerHotPart = part;
                InvalidateVisual();
            }
            return;
        }
        if (!m_dragging)
            return;
        if (!args.leftButtonDown)
        {
            FinishDrag(false);
            return;
        }
        const Point next{m_dragOrigin.x + args.position.x - m_dragPointerStart.x,
                         m_dragOrigin.y + args.position.y - m_dragPointerStart.y};
        if (fabsf(next.x - m_dragPosition.x) < 0.01f && fabsf(next.y - m_dragPosition.y) < 0.01f)
            return;
        m_dragPosition = next;
        const Rect previous = Bounds();
        ArrangeInViewport(m_viewport);
        if (!SameRect(previous, Bounds()))
        {
            InvalidateVisual();
            InvalidateCursor();
        }
        args.handled = true;
    }

    void FloatPanel::OnMouseUp(MouseEventArgs& args)
    {
        if (IsModalPresentation())
        {
            const int part = m_drawerPressedPart;
            m_drawerPressedPart = 0;
            args.handled = true;
            if (part && part == DrawerPartAt(args.position))
            {
                Close();
            }
            InvalidateVisual();
            return;
        }
        if (!m_dragging)
            return;
        MouseEventArgs finalMove = args;
        finalMove.leftButtonDown = true;
        OnMouseMove(finalMove);
        args.handled = true;
        FinishDrag(true);
    }

    void FloatPanel::FinishDrag(bool commit)
    {
        if (!m_dragging)
            return;
        m_dragging = false;
        ResetAutoHideDeadlines();
        if (commit)
        {
            m_offset = {m_layoutRect.x - m_viewport.x, m_layoutRect.y - m_viewport.y};
            m_anchor = FloatPanelAnchor::TopLeft;
            m_snappedEdge = FloatPanelEdge::None;
        }
        // Cancellation keeps the pre-drag anchor/offset and snapped edge. Window
        // resize during capture is still respected by the final boundary clamp.
        RefreshPlacement();
        if (commit && m_positionChanged)
            m_positionChanged(*this, Position(), m_snappedEdge, m_positionContext);
    }

    void FloatPanel::OnMouseCaptureLost()
    {
        m_drawerPressedPart = 0;
        InvalidateVisual();
        FinishDrag(false);
    }

    void FloatPanel::OnKeyDown(KeyEventArgs& args)
    {
        if (IsModalPresentation() && m_open && !args.alt && !args.control)
        {
            if ((args.virtualKey == VK_ESCAPE && m_drawerKeyboard) ||
                ((args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE) && m_drawerClosable))
            {
                args.handled = true;
                if (!args.repeat)
                {
                    Close();
                }
            }
            return;
        }
        if (m_dragging && args.virtualKey == VK_ESCAPE)
        {
            args.handled = true;
            CancelDrag();
        }
    }

    void FloatPanel::SetAutoHide(bool value) noexcept
    {
        if (!CheckAccess() || value == m_autoHide)
            return;
        m_autoHide = value;
        ResetAutoHide();
        NotifyPropertyChanged(L"AutoHide");
    }

    bool FloatPanel::AutoHide() const noexcept
    {
        return m_autoHide;
    }

    void FloatPanel::SetAutoHideDelay(unsigned int milliseconds) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideDelay = milliseconds > 60000u ? 60000u : milliseconds;
        ResetAutoHideDeadlines();
    }

    unsigned int FloatPanel::AutoHideDelay() const noexcept
    {
        return m_autoHideDelay;
    }

    void FloatPanel::SetAutoHideRevealDelay(unsigned int milliseconds) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideRevealDelay = milliseconds > 5000u ? 5000u : milliseconds;
        ResetAutoHideDeadlines();
    }

    unsigned int FloatPanel::AutoHideRevealDelay() const noexcept
    {
        return m_autoHideRevealDelay;
    }

    void FloatPanel::SetAutoHideDuration(unsigned int milliseconds) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideDuration = milliseconds > 2000u ? 2000u : milliseconds;
        // Finish an in-flight transition, rather than retiming it from old ticks.
        if (m_autoHideState == FloatPanelAutoHideState::Collapsing ||
            m_autoHideState == FloatPanelAutoHideState::Revealing)
            ResetAutoHide();
    }

    unsigned int FloatPanel::AutoHideDuration() const noexcept
    {
        return m_autoHideDuration;
    }

    void FloatPanel::SetAutoHideLineThickness(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideLineThickness = LKT::Clamp(Finite(value, 3.0f), 1.0f, 12.0f);
        InvalidateVisual();
        InvalidateCursor();
    }

    float FloatPanel::AutoHideLineThickness() const noexcept
    {
        return m_autoHideLineThickness;
    }

    void FloatPanel::SetAutoHideRevealDistance(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideRevealDistance = LKT::Clamp(Finite(value, 12.0f), 0.0f, 128.0f);
        ResetAutoHideDeadlines();
        InvalidateCursor();
    }

    float FloatPanel::AutoHideRevealDistance() const noexcept
    {
        return m_autoHideRevealDistance;
    }

    void FloatPanel::SetAutoHideLineColor(const Color& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideLineColor = value;
        m_autoHideLineColorExplicit = true;
        InvalidateVisual();
    }

    void FloatPanel::ClearAutoHideLineColor() noexcept
    {
        if (!CheckAccess())
            return;
        m_autoHideLineColorExplicit = false;
        InvalidateVisual();
    }

    Color FloatPanel::AutoHideLineColor() const noexcept
    {
        return m_autoHideLineColorExplicit ? m_autoHideLineColor
                                           : ResolveThemeColor(ThemeColorRole::Focus, Color::FromRgb(70, 150, 240));
    }

    FloatPanelAutoHideState FloatPanel::AutoHideState() const noexcept
    {
        return m_autoHideState;
    }

    bool FloatPanel::IsAutoHidden() const noexcept
    {
        return m_autoHideState == FloatPanelAutoHideState::Hidden;
    }

    void FloatPanel::Reveal()
    {
        if (!CheckAccess() || !m_open)
            return;
        ResetAutoHide();
        BringToFront();
    }

    bool FloatPanel::AutoHideEffective() const noexcept
    {
        return m_autoHide && m_open && m_hasViewport && m_mode == FloatPanelMode::SnapEdges &&
               m_snappedEdge != FloatPanelEdge::None && HasEdge(m_snapEdges, m_snappedEdge) && Bounds().width > 0.0f &&
               Bounds().height > 0.0f && Opacity() > 0.001f;
    }

    void FloatPanel::ResetAutoHideDeadlines() noexcept
    {
        m_hideDue = 0;
        m_revealDue = 0;
    }

    void FloatPanel::ResetAutoHide()
    {
        ResetAutoHideDeadlines();
        m_lastAutoHideTick = 0;
        m_transitionStart = 0;
        m_transitionDuration = 0;
        m_revealProgress = 1.0f;
        SetAutoHideState(FloatPanelAutoHideState::Expanded);
    }

    void FloatPanel::SetAutoHideState(FloatPanelAutoHideState state)
    {
        if (m_autoHideState == state)
            return;
        m_autoHideState = state;
        // No layout and no OpenChanged event: only presentation/input eligibility
        // changes. Binding handlers must not synchronously delete the sender.
        InvalidateVisual();
        InvalidateCursor();
        NotifyPropertyChanged(L"AutoHideState");
        NotifyPropertyChanged(L"IsAutoHidden");
    }

    Rect FloatPanel::AutoHideStripRect() const noexcept
    {
        if (!AutoHideEffective())
            return {};
        Rect strip = Bounds();
        const float thickness = m_autoHideLineThickness;
        switch (m_snappedEdge)
        {
            case FloatPanelEdge::Left:
                strip.x = m_viewport.x;
                strip.width = thickness;
                break;
            case FloatPanelEdge::Right:
                strip.x = LKT::Max(m_viewport.x, m_viewport.x + m_viewport.width - thickness);
                strip.width = thickness;
                break;
            case FloatPanelEdge::Top:
                strip.y = m_viewport.y;
                strip.height = thickness;
                break;
            case FloatPanelEdge::Bottom:
                strip.y = LKT::Max(m_viewport.y, m_viewport.y + m_viewport.height - thickness);
                strip.height = thickness;
                break;
            default:
                return {};
        }
        // The strip touches the real content edge, not the inset EdgeMargin.
        return Intersect(strip, m_viewport);
    }

    Rect FloatPanel::AutoHideActivationRect() const noexcept
    {
        const Rect strip = AutoHideStripRect();
        if (strip.width <= 0.0f || strip.height <= 0.0f)
            return {};
        const float distance = m_autoHideRevealDistance;
        return Intersect(
            {strip.x - distance, strip.y - distance, strip.width + distance * 2.0f, strip.height + distance * 2.0f},
            m_viewport);
    }

    Rect FloatPanel::AutoHideKeepOpenRect() const noexcept
    {
        // Include the EdgeMargin corridor so crossing from the line to the restored
        // content does not immediately arm another hide deadline.
        const Rect area = Union(Bounds(), AutoHideStripRect());
        return Intersect({area.x - 4.0f, area.y - 4.0f, area.width + 8.0f, area.height + 8.0f}, m_viewport);
    }

    Rect FloatPanel::AutoHideContentClip() const noexcept
    {
        if (!m_open || m_revealProgress <= 0.001f)
            return {};
        Rect clip = Bounds();
        if (m_snappedEdge == FloatPanelEdge::Left || m_snappedEdge == FloatPanelEdge::Right)
        {
            clip.width *= m_revealProgress;
            if (m_snappedEdge == FloatPanelEdge::Right)
                clip.x += Bounds().width - clip.width;
        }
        else
        {
            clip.height *= m_revealProgress;
            if (m_snappedEdge == FloatPanelEdge::Bottom)
                clip.y += Bounds().height - clip.height;
        }
        return Intersect(clip, m_viewport);
    }

    Rect FloatPanel::PresentationBounds() const noexcept
    {
        if (IsModalPresentation())
        {
            return IsPresented() ? (m_drawerMask ? DrawerMaskBounds() : Intersect(Bounds(), DrawerMaskBounds()))
                                 : Rect{};
        }
        if (!m_open)
            return {};
        if (m_autoHideState == FloatPanelAutoHideState::Expanded)
            return Bounds();
        return Union(AutoHideContentClip(), AutoHideStripRect());
    }

    void FloatPanel::BeginAutoHideTransition(bool reveal, unsigned long long now)
    {
        const FloatPanelAutoHideState direction =
            reveal ? FloatPanelAutoHideState::Revealing : FloatPanelAutoHideState::Collapsing;
        if (m_autoHideState == direction)
            return;
        m_transitionFrom = m_revealProgress;
        m_transitionStart = now;
        const float distance = reveal ? 1.0f - m_revealProgress : m_revealProgress;
        m_transitionDuration = static_cast<unsigned long long>(m_autoHideDuration * distance);
        ResetAutoHideDeadlines();
        if (m_transitionDuration == 0)
        {
            m_revealProgress = reveal ? 1.0f : 0.0f;
            SetAutoHideState(reveal ? FloatPanelAutoHideState::Expanded : FloatPanelAutoHideState::Hidden);
        }
        else
            SetAutoHideState(direction);
    }

    void FloatPanel::AdvanceAutoHideTransition(unsigned long long now)
    {
        const bool revealing = m_autoHideState == FloatPanelAutoHideState::Revealing;
        if (!revealing && m_autoHideState != FloatPanelAutoHideState::Collapsing)
            return;
        const unsigned long long elapsed = now >= m_transitionStart ? now - m_transitionStart : 0;
        const float t = m_transitionDuration > 0
                            ? LKT::Min(1.0f, static_cast<float>(elapsed) / static_cast<float>(m_transitionDuration))
                            : 1.0f;
        const float smooth = t * t * (3.0f - 2.0f * t);
        const float target = revealing ? 1.0f : 0.0f;
        m_revealProgress = m_transitionFrom + (target - m_transitionFrom) * smooth;
        if (t >= 1.0f)
        {
            m_revealProgress = target;
            SetAutoHideState(revealing ? FloatPanelAutoHideState::Expanded : FloatPanelAutoHideState::Hidden);
        }
        else
        {
            // Window called us only while visible. The body is clipped during this
            // short transition; no child Measure/Arrange or background capture runs.
            InvalidateVisual();
            InvalidateCursor();
        }
    }

    void FloatPanel::TickAutoHide(unsigned long long now, bool pointerNearPanel, bool protectedInput, bool paused)
    {
        if (!AutoHideEffective())
        {
            ResetAutoHide();
            return;
        }
        if (paused)
        {
            // Suspend, rather than accumulating a hide timeout behind a modal,
            // minimized/hidden HWND, mouse capture, native move/resize or OS drag.
            if (m_lastAutoHideTick && now >= m_lastAutoHideTick)
                m_transitionStart += now - m_lastAutoHideTick;
            m_lastAutoHideTick = now;
            ResetAutoHideDeadlines();
            return;
        }
        m_lastAutoHideTick = now;
        if (protectedInput || m_dragging)
        {
            ResetAutoHide();
            return;
        }
        AdvanceAutoHideTransition(now);
        if (pointerNearPanel)
        {
            m_hideDue = 0;
            if (m_autoHideState == FloatPanelAutoHideState::Collapsing)
                BeginAutoHideTransition(true, now);
            else if (m_autoHideState == FloatPanelAutoHideState::Hidden)
            {
                if (!m_revealDue)
                    m_revealDue = now + m_autoHideRevealDelay;
                if (now >= m_revealDue)
                    BeginAutoHideTransition(true, now);
            }
        }
        else
        {
            m_revealDue = 0;
            // Finish revealing before starting the leave delay. Crossing the margin
            // corridor or a momentary mouse loss cannot oscillate the two states.
            if (m_autoHideState == FloatPanelAutoHideState::Expanded)
            {
                if (!m_hideDue)
                    m_hideDue = now + m_autoHideDelay;
                if (now >= m_hideDue)
                    BeginAutoHideTransition(false, now);
            }
        }
    }

    void FloatPanel::Render(RenderContext& context)
    {
        if (!IsPresented() || !m_targetAvailable || (m_mode == FloatPanelMode::Popover && !m_anchorAvailable) ||
            Opacity() <= 0.001f)
            return;
        if (m_targetRequired)
            context.PushClip(m_attachmentClip);
        if (m_autoHideState == FloatPanelAutoHideState::Expanded)
        {
            DrawPopoverArrow(context);
            if (m_mode == FloatPanelMode::Dialog)
            {
                context.PushOpacity(Bounds(), m_drawerProgress);
            }
            Panel::Render(context);
            if (m_mode == FloatPanelMode::Dialog)
            {
                context.PopOpacity();
            }
            if (m_targetRequired)
                context.PopClip();
            return;
        }
        // Edge-directed clip animation. The expanded layout and child coordinates
        // remain unchanged, which avoids per-tick layout / synthetic drag loops.
        const Rect clip = AutoHideContentClip();
        if (clip.width > 0.0f && clip.height > 0.0f)
        {
            context.PushClip(clip);
            Panel::Render(context);
            context.PopClip();
        }
        const Rect strip = AutoHideStripRect();
        if (context.IsRectVisible(strip))
        {
            Color color = AutoHideLineColor();
            color.a *= Opacity() * (1.0f - m_revealProgress);
            if (color.a > 0.001f)
                context.FillRectangle(strip, color);
        }
        // Hidden: only this one rectangle is drawn, never the child visual tree.
        if (m_targetRequired)
            context.PopClip();
    }

    void FloatPanel::OnRender(RenderContext& context)
    {
        if (!IsPresented())
            return;
        if (BackBrush())
            context.FillRoundedRectangle(Bounds(), m_cornerRadius, *BackBrush());
        else
            context.FillRoundedRectangle(
                Bounds(), m_cornerRadius, ResolveThemeColor(ThemeColorRole::Surface, Color::White()));
        if (IsModalPresentation())
        {
            DrawDrawerHeader(context);
        }
        const Rect handle = IsModalPresentation() ? Rect{} : DragHandleRect();
        if (handle.height > 0.0f)
        {
            const Color ink = ResolveThemeColor(m_dragging ? ThemeColorRole::Accent : ThemeColorRole::MutedText,
                                                Color::FromRgb(120, 120, 120));
            if (m_mode != FloatPanelMode::Fixed)
            {
                const float cy = handle.y + handle.height * 0.5f;
                context.DrawLine({handle.x + 8.0f, cy - 2.0f}, {handle.x + 24.0f, cy - 2.0f}, ink, 1.0f);
                context.DrawLine({handle.x + 8.0f, cy + 2.0f}, {handle.x + 24.0f, cy + 2.0f}, ink, 1.0f);
            }
            context.DrawText(
                m_title, {handle.x + 32.0f, handle.y, LKT::Max(0.0f, handle.width - 40.0f), handle.height}, 12.0f, ink);
        }
        // Do not call Panel::OnRender: it would draw the same translucent Back twice.
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            if (!ChildFullyOccludedByLaterSibling(i))
                ChildAt(i)->Render(context);
        }
    }

    void FloatPanel::OnRenderBorder(RenderContext& context)
    {
        if (IsPresented() && m_showAutoCloseProgress && m_autoCloseDelay)
        {
            const Rect bounds = Bounds();
            const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
            context.FillRectangle({bounds.x + m_cornerRadius,
                                   bounds.y + bounds.height - 4.0f,
                                   LKT::Max(0.0f, bounds.width - 2.0f * m_cornerRadius) * AutoCloseRemaining(),
                                   2.0f},
                                  accent);
        }
        if (IsPresented() && m_borderThickness > 0.0f)
        {
            const Color color = m_borderColorExplicit
                                    ? m_borderColor
                                    : ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(120, 120, 120));
            const float half = m_borderThickness * 0.5f;
            const Rect b = Bounds();
            context.DrawRoundedRectangle({b.x + half,
                                          b.y + half,
                                          LKT::Max(0.0f, b.width - m_borderThickness),
                                          LKT::Max(0.0f, b.height - m_borderThickness)},
                                         LKT::Max(0.0f, m_cornerRadius - half),
                                         color,
                                         m_borderThickness);
        }
    }
}

namespace LUI
{
    void FloatPanel::SetPlacementTarget(UIElement* target)
    {
        if (!CheckAccess() || target == this)
            return;
        CancelDrag();
        m_placementTargetName.Clear();
        m_placementTarget = target;
        m_targetRequired = target != nullptr;
        m_targetAvailable = !m_targetRequired;
        SyncPlacementTarget();
        RefreshPlacement();
    }

    void FloatPanel::SetPlacementTargetName(const LKT::String& name)
    {
        if (!CheckAccess())
            return;
        CancelDrag();
        m_placementTarget = nullptr;
        m_placementTargetName = name;
        m_targetRequired = !name.IsEmpty();
        m_targetAvailable = !m_targetRequired;
        SyncPlacementTarget();
        RefreshPlacement();
    }

    void FloatPanel::ClearPlacementTarget()
    {
        SetPlacementTarget(nullptr);
    }

    void FloatPanel::SyncPlacementTarget()
    {
        if (!m_targetRequired || m_arranging)
            return;
        Window* window = OwningWindow();
        if (!window)
        {
            m_targetAvailable = false;
            return;
        }
        if (!m_placementTarget && !m_placementTargetName.IsEmpty())
            m_placementTarget = window->FindName(m_placementTargetName);
        Rect viewport{}, clip{};
        const bool available =
            m_placementTarget != this && window->PlacementTargetViewport(m_placementTarget, viewport, clip);
        const bool previous = m_targetAvailable;
        m_targetAvailable = available;
        m_attachmentClip = clip;
        if (!available)
        {
            if (previous)
            {
                m_dragging = false;
                window->DeactivateFloatPanel(this);
                InvalidateVisual();
            }
            return;
        }
        if (!previous || !m_hasViewport || viewport.x != m_viewport.x || viewport.y != m_viewport.y ||
            viewport.width != m_viewport.width || viewport.height != m_viewport.height)
        {
            ArrangeInViewport(viewport);
            InvalidateVisual();
        }
    }
}
