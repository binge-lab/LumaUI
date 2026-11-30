#include <LumaUI/UI/Splitter.h>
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
    Splitter::Splitter()
    {
        SetBackColor(Color::Transparent());
    }

    Splitter::~Splitter()
    {
        StopDrag();
    }

    void Splitter::AttachToWindow(Window* window)
    {
        if (window != OwningWindow())
            OnMouseCaptureLost();
        Panel::AttachToWindow(window);
    }

    bool Splitter::IsDragCurrent() const noexcept
    {
        if (m_dragDivider < 0 || ChildCount() != m_dragChildCount ||
            PaneAt(m_dragDivider) != m_dragBeforePane || PaneAt(m_dragDivider + 1) != m_dragAfterPane ||
            !DividerResizable(m_dragDivider))
            return false;
        const Rect b = Bounds();
        if (::fabsf(b.x - m_dragBounds.x) > 0.001f || ::fabsf(b.y - m_dragBounds.y) > 0.001f ||
            ::fabsf(b.width - m_dragBounds.width) > 0.001f ||
            ::fabsf(b.height - m_dragBounds.height) > 0.001f)
            return false;
        return ::fabsf(m_dragBeforePane->PaneSize() - m_expectedBeforeSize) < 0.001f &&
               ::fabsf(m_dragAfterPane->PaneSize() - m_expectedAfterSize) < 0.001f;
    }

    bool Splitter::DragGeometryMatches() const noexcept
    {
        if (!IsDragCurrent())
            return false;
        const Rect before = m_dragBeforePane->Bounds();
        const Rect after = m_dragAfterPane->Bounds();
        const float beforeSize = m_orientation == Orientation::Horizontal ? before.width : before.height;
        const float afterSize = m_orientation == Orientation::Horizontal ? after.width : after.height;
        const Rect divider = DividerRect(m_dragDivider);
        const float expectedX = m_dragDividerBounds.x +
            (m_orientation == Orientation::Horizontal ? m_committedDelta : 0.0f);
        const float expectedY = m_dragDividerBounds.y +
            (m_orientation == Orientation::Vertical ? m_committedDelta : 0.0f);
        return ::fabsf(beforeSize - (m_dragBeforeStart + m_committedDelta)) < 0.001f &&
               ::fabsf(afterSize - (m_dragAfterStart - m_committedDelta)) < 0.001f &&
               ::fabsf(divider.x - expectedX) < 0.001f && ::fabsf(divider.y - expectedY) < 0.001f;
    }

    void Splitter::StopDrag() noexcept
    {
        m_dragDivider = -1;
        m_previewDelta = 0.0f;
        m_committedDelta = 0.0f;
        m_dragBeforePane = nullptr;
        m_dragAfterPane = nullptr;
    }

    SplitterPanel* Splitter::PaneAt(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(ChildCount())
                   ? dynamic_cast<SplitterPanel*>(ChildAt(static_cast<LKT::usize>(index)))
                   : nullptr;
    }

    Rect Splitter::DividerRect(int dividerIndex) const noexcept
    {
        if (dividerIndex < 0 || dividerIndex + 1 >= static_cast<int>(ChildCount()))
            return {};
        SplitterPanel* pane = PaneAt(dividerIndex);
        if (!pane)
            return {};
        const Rect b = pane->Bounds();
        if (m_orientation == Orientation::Horizontal)
            return {b.x + b.width, Bounds().y, m_dividerSize, Bounds().height};
        return {Bounds().x, b.y + b.height, Bounds().width, m_dividerSize};
    }

    Rect Splitter::DividerHitRect(int dividerIndex) const noexcept
    {
        Rect d = DividerRect(dividerIndex);
        if (d.width <= 0.0f || d.height <= 0.0f)
            return {};
        if (m_orientation == Orientation::Horizontal)
        {
            const float width = LKT::Max(m_dividerHitSize, d.width);
            return {d.x + (d.width - width) * 0.5f, d.y, width, d.height};
        }
        const float height = LKT::Max(m_dividerHitSize, d.height);
        return {d.x, d.y + (d.height - height) * 0.5f, d.width, height};
    }

    bool Splitter::ShouldShowCollapseButtons(int dividerIndex) const noexcept
    {
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if ((!before || !before->Collapsible()) && (!after || !after->Collapsible()))
            return false;
        if (m_collapsibleIconMode == SplitterCollapsibleIconMode::Never)
            return false;
        if (m_collapsibleIconMode == SplitterCollapsibleIconMode::Always)
            return true;
        if ((before && before->Collapsed()) || (after && after->Collapsed()))
            return true;
        return dividerIndex == m_hoverDivider || dividerIndex == m_dragDivider ||
               dividerIndex == m_hoverCollapseDivider;
    }

    Rect Splitter::CollapseButtonRect(int dividerIndex, bool beforePane) const noexcept
    {
        if (!ShouldShowCollapseButtons(dividerIndex))
            return {};
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        SplitterPanel* pane = beforePane ? before : after;
        if (!pane || !pane->Collapsible())
            return {};

        // When one side is collapsed, only show that side's expand affordance and
        // place it inside the still-visible neighbor. This avoids an off-control
        // button at the outer edge and mirrors Ant Design's collapsed behavior.
        bool placeBeforeSide = beforePane;
        if (before && before->Collapsed())
        {
            if (!beforePane)
                return {};
            placeBeforeSide = false;
        }
        else if (after && after->Collapsed())
        {
            if (beforePane)
                return {};
            placeBeforeSide = true;
        }

        const Rect d = DividerRect(dividerIndex);
        if (d.width <= 0.0f || d.height <= 0.0f)
            return {};
        const float centerX = d.x + d.width * 0.5f;
        const float centerY = d.y + d.height * 0.5f;
        if (m_orientation == Orientation::Horizontal)
        {
            const float width = 16.0f;
            const float height = 30.0f;
            const float gap = 1.0f;
            return placeBeforeSide ? Rect{centerX - gap - width, centerY - height * 0.5f, width, height}
                                   : Rect{centerX + gap, centerY - height * 0.5f, width, height};
        }
        const float width = 30.0f;
        const float height = 16.0f;
        const float gap = 1.0f;
        return placeBeforeSide ? Rect{centerX - width * 0.5f, centerY - gap - height, width, height}
                               : Rect{centerX - width * 0.5f, centerY + gap, width, height};
    }

    bool Splitter::CollapseButtonAt(Point point, int& dividerIndex, bool& beforePane) const noexcept
    {
        for (int i = 0; i + 1 < static_cast<int>(ChildCount()); ++i)
        {
            Rect before = CollapseButtonRect(i, true);
            if (before.width > 0.0f && before.height > 0.0f && before.Contains(point))
            {
                dividerIndex = i;
                beforePane = true;
                return true;
            }
            Rect after = CollapseButtonRect(i, false);
            if (after.width > 0.0f && after.height > 0.0f && after.Contains(point))
            {
                dividerIndex = i;
                beforePane = false;
                return true;
            }
        }
        return false;
    }

    bool Splitter::DividerResizable(int dividerIndex) const noexcept
    {
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        return before && after && before->Resizable() && after->Resizable() && !before->Collapsed() &&
               !after->Collapsed();
    }

    int Splitter::DividerAt(Point point) const noexcept
    {
        for (int i = 0; i + 1 < static_cast<int>(ChildCount()); ++i)
            if (DividerHitRect(i).Contains(point))
                return i;
        return -1;
    }

    UIElement* Splitter::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
            return nullptr;
        int divider = -1;
        bool beforePane = false;
        if (CollapseButtonAt(point, divider, beforePane) || DividerAt(point) >= 0)
            return this;
        return Panel::HitTest(point);
    }

    Size Splitter::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure(availableSize);
            if (m_orientation == Orientation::Horizontal)
            {
                desired.width += child->DesiredSize().width;
                desired.height = LKT::Max(desired.height, child->DesiredSize().height);
            }
            else
            {
                desired.height += child->DesiredSize().height;
                desired.width = LKT::Max(desired.width, child->DesiredSize().width);
            }
        }
        const float dividers = ChildCount() > 1 ? static_cast<float>(ChildCount() - 1) * m_dividerSize : 0.0f;
        if (m_orientation == Orientation::Horizontal)
            desired.width += dividers;
        else
            desired.height += dividers;
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void Splitter::ArrangeOverride(const Size&)
    {
        if (m_dragDivider >= 0 && !IsDragCurrent())
            OnMouseCaptureLost();
        const int count = static_cast<int>(ChildCount());
        if (count <= 0)
            return;
        const float total = m_orientation == Orientation::Horizontal ? Bounds().width : Bounds().height;
        const float paneTotal = LKT::Max(0.0f, total - static_cast<float>(LKT::Max(0, count - 1)) * m_dividerSize);
        float explicitTotal = 0.0f;
        int autoCount = 0;
        for (int i = 0; i < count; ++i)
        {
            SplitterPanel* pane = PaneAt(i);
            if (!pane || pane->Collapsed())
                continue;
            if (pane->PaneSize() >= 0.0f)
                explicitTotal += LKT::Clamp(pane->PaneSize(), pane->MinimumSize(), pane->MaximumSize());
            else
                ++autoCount;
        }
        float remaining = LKT::Max(0.0f, paneTotal - explicitTotal);
        const float autoSize = autoCount > 0 ? remaining / static_cast<float>(autoCount) : 0.0f;
        float cursor = m_orientation == Orientation::Horizontal ? Bounds().x : Bounds().y;
        for (int i = 0; i < count; ++i)
        {
            SplitterPanel* pane = PaneAt(i);
            UIElement* child = ChildAt(static_cast<LKT::usize>(i));
            if (!child)
                continue;
            float extent = 0.0f;
            if (pane && !pane->Collapsed())
            {
                extent = pane->PaneSize() >= 0.0f ? pane->PaneSize() : autoSize;
                extent = LKT::Clamp(extent, pane->MinimumSize(), pane->MaximumSize());
            }
            Rect r{};
            if (m_orientation == Orientation::Horizontal)
                r = {cursor, Bounds().y, extent, Bounds().height};
            else
                r = {Bounds().x, cursor, Bounds().width, extent};
            child->Arrange(r);
            cursor += extent;
            if (i + 1 < count)
                cursor += m_dividerSize;
        }
        // Parent geometry, pane constraints or programmatic sizing may change
        // during capture. Do not apply an old gesture to the new arrangement.
        if (m_dragDivider >= 0 && !DragGeometryMatches())
            OnMouseCaptureLost();
    }

    float Splitter::ClampDividerDelta(int dividerIndex, float delta) const noexcept
    {
        const SplitterPanel* before = PaneAt(dividerIndex);
        const SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after)
            return 0.0f;
        const float total = m_dragBeforeStart + m_dragAfterStart;
        const float lower = LKT::Max(0.0f, LKT::Max(before->MinimumSize(), total - after->MaximumSize()));
        const float upper = LKT::Min(total, LKT::Min(before->MaximumSize(), total - after->MinimumSize()));
        // Incompatible constraints have no feasible pair. Do not oscillate.
        if (lower > upper)
            return 0.0f;
        return LKT::Clamp(m_dragBeforeStart + delta, lower, upper) - m_dragBeforeStart;
    }

    void Splitter::ApplyDividerDelta(int dividerIndex, float delta, bool raiseEvent)
    {
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after)
            return;
        delta = ClampDividerDelta(dividerIndex, delta);
        const float beforeSize = m_dragBeforeStart + delta;
        const float afterSize = m_dragAfterStart - delta;
        const float oldBefore =
            m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height;
        const float oldAfter =
            m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height;
        if (::fabsf(before->PaneSize() - beforeSize) < 0.001f &&
            ::fabsf(after->PaneSize() - afterSize) < 0.001f)
            return;
        if (::fabsf(beforeSize - oldBefore) < 0.001f && ::fabsf(afterSize - oldAfter) < 0.001f)
            return;

        // Set both logical extents before a single layout sees them. The public
        // pane setters each request layout and must not be used sequentially here.
        before->m_size = LKT::Max(0.0f, beforeSize);
        after->m_size = LKT::Max(0.0f, afterSize);
        if (m_dragDivider == dividerIndex)
        {
            m_expectedBeforeSize = before->m_size;
            m_expectedAfterSize = after->m_size;
            m_committedDelta = delta;
        }
        InvalidateLayout();
        InvalidateVisual();
        if (raiseEvent && m_resize)
            m_resize(*this, dividerIndex, beforeSize, afterSize, m_resizeContext);
    }

    void Splitter::ResetDivider(int dividerIndex)
    {
        if (!CheckAccess())
            return;
        if (m_dragDivider >= 0)
            OnMouseCaptureLost();
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after)
            return;
        before->SetCollapsed(false);
        after->SetCollapsed(false);
        before->SetPaneSize(before->DefaultSize());
        after->SetPaneSize(after->DefaultSize());
        InvalidateLayout();
        InvalidateVisual();
    }

    void Splitter::OnMouseMove(MouseEventArgs& args)
    {
        if (m_dragDivider >= 0)
        {
            args.handled = true;
            if (!args.leftButtonDown || !IsDragCurrent())
            {
                OnMouseCaptureLost();
                return;
            }
            const float rawDelta = m_orientation == Orientation::Horizontal ? args.position.x - m_dragStart.x
                                                                            : args.position.y - m_dragStart.y;
            const float delta = ClampDividerDelta(m_dragDivider, rawDelta);
            // Identical positions and repeated motion beyond a min/max boundary
            // must not produce more layout passes or Resize callbacks.
            if (::fabsf(delta - m_previewDelta) < 0.001f)
                return;
            m_previewDelta = delta;
            if (!m_lazy)
                ApplyDividerDelta(m_dragDivider, delta, true);
            else
            {
                InvalidateVisual();
            }
            return;
        }

        int collapseDivider = -1;
        bool collapseBefore = false;
        const bool overCollapse = CollapseButtonAt(args.position, collapseDivider, collapseBefore);
        const int hover = overCollapse ? collapseDivider : DividerAt(args.position);
        const bool changed =
            hover != m_hoverDivider ||
            (overCollapse ? (m_hoverCollapseDivider != collapseDivider || m_hoverCollapseBefore != collapseBefore)
                          : m_hoverCollapseDivider != -1);
        m_hoverDivider = hover;
        m_hoverCollapseDivider = overCollapse ? collapseDivider : -1;
        m_hoverCollapseBefore = overCollapse && collapseBefore;
        if (changed)
            InvalidateVisual();
    }

    void Splitter::OnMouseLeave(MouseEventArgs&)
    {
        if (m_dragDivider < 0)
        {
            const bool changed = m_hoverDivider != -1 || m_hoverCollapseDivider != -1;
            m_hoverDivider = -1;
            m_hoverCollapseDivider = -1;
            if (changed)
                InvalidateVisual();
        }
    }

    void Splitter::OnMouseDown(MouseEventArgs& args)
    {
        if (m_dragDivider >= 0)
            OnMouseCaptureLost();
        int collapseDivider = -1;
        bool collapseBefore = false;
        if (CollapseButtonAt(args.position, collapseDivider, collapseBefore))
        {
            SplitterPanel* pane = PaneAt(collapseBefore ? collapseDivider : collapseDivider + 1);
            SplitterPanel* other = PaneAt(collapseBefore ? collapseDivider + 1 : collapseDivider);
            if (pane && pane->Collapsible())
            {
                const bool collapse = !pane->Collapsed();
                if (collapse && other && other->Collapsed())
                    other->SetCollapsed(false);
                pane->SetCollapsed(collapse);
                InvalidateLayout();
                InvalidateVisual();
                args.handled = true;
                return;
            }
        }

        const int divider = DividerAt(args.position);
        if (divider < 0 || !DividerResizable(divider))
            return;
        SplitterPanel* before = PaneAt(divider);
        SplitterPanel* after = PaneAt(divider + 1);
        if (!before || !after)
            return;
        m_dragDivider = divider;
        m_dragStart = args.position;
        m_dragBeforeStart = m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height;
        m_dragAfterStart = m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height;
        m_previewDelta = 0.0f;
        m_committedDelta = 0.0f;
        m_dragBounds = Bounds();
        m_dragDividerBounds = DividerRect(divider);
        m_dragBeforePane = before;
        m_dragAfterPane = after;
        m_dragChildCount = ChildCount();
        m_expectedBeforeSize = before->PaneSize();
        m_expectedAfterSize = after->PaneSize();
        if (m_resizeStart)
            m_resizeStart(*this, divider, m_dragBeforeStart, m_dragAfterStart, m_resizeStartContext);
        args.handled = true;
        InvalidateVisual();
    }

    void Splitter::OnMouseUp(MouseEventArgs& args)
    {
        if (m_dragDivider < 0)
            return;
        if (!IsDragCurrent())
        {
            OnMouseCaptureLost();
            args.handled = true;
            return;
        }
        const int divider = m_dragDivider;
        const bool canResize = DividerResizable(divider);
        const float rawDelta = m_orientation == Orientation::Horizontal ? args.position.x - m_dragStart.x
                                                                        : args.position.y - m_dragStart.y;
        const float delta = ClampDividerDelta(divider, rawDelta);
        // Stop the gesture before invoking callbacks. Commit the release position
        // too, including when no final WM_MOUSEMOVE preceded WM_LBUTTONUP.
        StopDrag();
        args.handled = true;
        if (canResize)
            ApplyDividerDelta(divider, delta, true);
        SplitterPanel* before = PaneAt(divider);
        SplitterPanel* after = PaneAt(divider + 1);
        const float beforeSize =
            before ? (m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height)
                   : 0.0f;
        const float afterSize =
            after ? (m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height) : 0.0f;
        InvalidateVisual();
        if (m_resizeEnd)
            m_resizeEnd(*this, divider, beforeSize, afterSize, m_resizeEndContext);
    }

    void Splitter::OnMouseDoubleClick(MouseEventArgs& args)
    {
        int collapseDivider = -1;
        bool collapseBefore = false;
        if (CollapseButtonAt(args.position, collapseDivider, collapseBefore))
        {
            args.handled = true;
            return;
        }
        const int divider = DividerAt(args.position);
        if (divider < 0)
            return;
        ResetDivider(divider);
        args.handled = true;
    }

    void Splitter::OnRender(RenderContext& context)
    {
        if (BackBrush())
            context.FillRectangle(Bounds(), *BackBrush());

        // Regions are rendered first. The splitter seam, drag affordance and
        // collapse buttons are then drawn as one overlay owned by Splitter.
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(context);
        }

        Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        Color surfaceHover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        border.a *= 0.58f;
        muted.a *= 0.82f;

        for (int i = 0; i + 1 < static_cast<int>(ChildCount()); ++i)
        {
            const Rect d = DividerRect(i);
            Color seam = border;
            seam.a *= 0.78f;
            context.FillRectangle(d, seam);

            if (ShouldShowCollapseButtons(i))
            {
                SplitterPanel* before = PaneAt(i);
                SplitterPanel* after = PaneAt(i + 1);
                if (before && before->Collapsible())
                {
                    Rect button = CollapseButtonRect(i, true);
                    const bool hovered = m_hoverCollapseDivider == i && m_hoverCollapseBefore;
                    context.FillRoundedRectangle(button, 3.0f, hovered ? surfaceHover : surface);
                    context.DrawRoundedRectangle(button, 3.0f, border, 1.0f);
                    const wchar_t* icon = nullptr;
                    if (m_orientation == Orientation::Horizontal)
                        icon = before->Collapsed() ? L"Right" : L"Left";
                    else
                        icon = before->Collapsed() ? L"Down" : L"Up";
                    Icon::DrawNamed(context,
                                    icon,
                                    {button.x + (button.width - 12.0f) * 0.5f,
                                     button.y + (button.height - 12.0f) * 0.5f,
                                     12.0f,
                                     12.0f},
                                    hovered ? accent : muted);
                }
                if (after && after->Collapsible())
                {
                    Rect button = CollapseButtonRect(i, false);
                    const bool hovered = m_hoverCollapseDivider == i && !m_hoverCollapseBefore;
                    context.FillRoundedRectangle(button, 3.0f, hovered ? surfaceHover : surface);
                    context.DrawRoundedRectangle(button, 3.0f, border, 1.0f);
                    const wchar_t* icon = nullptr;
                    if (m_orientation == Orientation::Horizontal)
                        icon = after->Collapsed() ? L"Left" : L"Right";
                    else
                        icon = after->Collapsed() ? L"Up" : L"Down";
                    Icon::DrawNamed(context,
                                    icon,
                                    {button.x + (button.width - 12.0f) * 0.5f,
                                     button.y + (button.height - 12.0f) * 0.5f,
                                     12.0f,
                                     12.0f},
                                    hovered ? accent : muted);
                }
            }
            else if (DividerResizable(i))
            {
                // Ant-style center grip: always keep a quiet drag affordance on a
                // resizable seam; only the short grip, not the full divider, gains
                // Accent on hover/drag.
                const bool activeGrip = i == m_hoverDivider || i == m_dragDivider;
                Color grip = activeGrip ? accent : muted;
                if (!activeGrip)
                    grip.a *= 0.72f;
                const float thickness = activeGrip ? 3.0f : 2.0f;
                if (m_orientation == Orientation::Horizontal)
                {
                    const float cx = d.x + d.width * 0.5f;
                    const float cy = d.y + d.height * 0.5f;
                    context.FillRoundedRectangle(
                        {cx - thickness * 0.5f, cy - 12.0f, thickness, 24.0f}, thickness * 0.5f, grip);
                }
                else
                {
                    const float cx = d.x + d.width * 0.5f;
                    const float cy = d.y + d.height * 0.5f;
                    context.FillRoundedRectangle(
                        {cx - 12.0f, cy - thickness * 0.5f, 24.0f, thickness}, thickness * 0.5f, grip);
                }
            }
        }

        if (m_lazy && m_dragDivider >= 0 && IsDragCurrent())
        {
            // Preview against the original divider while both panes keep their
            // current sizes until the left button is released.
            Rect preview = m_dragDividerBounds;
            Color previewColor = accent;
            previewColor.a *= 0.86f;
            context.PushClip(Bounds());
            if (m_orientation == Orientation::Horizontal)
            {
                preview.x += m_previewDelta;
                const float x = preview.x + preview.width * 0.5f;
                context.DrawLine({x, preview.y}, {x, preview.y + preview.height},
                                 previewColor, 1.0f, StrokeStyle::Dash);
            }
            else
            {
                preview.y += m_previewDelta;
                const float y = preview.y + preview.height * 0.5f;
                context.DrawLine({preview.x, y}, {preview.x + preview.width, y},
                                 previewColor, 1.0f, StrokeStyle::Dash);
            }
            context.PopClip();
        }
    }

    CursorKind Splitter::QueryCursor(Point point) const noexcept
    {
        if (m_dragDivider >= 0)
            return m_orientation == Orientation::Horizontal ? CursorKind::SizeWE : CursorKind::SizeNS;
        int divider = -1;
        bool before = false;
        if (CollapseButtonAt(point, divider, before))
            return CursorKind::Hand;
        divider = DividerAt(point);
        if (divider >= 0 && DividerResizable(divider))
            return m_orientation == Orientation::Horizontal ? CursorKind::SizeWE : CursorKind::SizeNS;
        return CursorKind::Arrow;
    }

    void Splitter::OnMouseCaptureLost()
    {
        // Discard the lazy preview without resizing; retain committed live sizes.
        StopDrag();
        m_hoverDivider = -1;
        m_hoverCollapseDivider = -1;
        m_hoverCollapseBefore = false;
        InvalidateVisual();
    }

}
