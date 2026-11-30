#include <LumaUI/UI/CommonControls.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    namespace
    {
        void FillRadioGroupSegment(RenderContext& context, const Rect& rect, float radius,
            bool first, bool last, Orientation orientation, const Color& color)
        {
            if (first && last)
            {
                context.FillRoundedRectangle(rect, radius, color);
                return;
            }
            if (!first && !last)
            {
                context.FillRectangle(rect, color);
                return;
            }

            const float r = LKT::Min(radius, LKT::Min(rect.width, rect.height) * 0.5f);
            context.FillRoundedRectangle(rect, r, color);
            if (orientation == Orientation::Horizontal)
            {
                if (first)
                    context.FillRectangle({ rect.x + r, rect.y, LKT::Max(0.0f, rect.width - r), rect.height }, color);
                else
                    context.FillRectangle({ rect.x, rect.y, LKT::Max(0.0f, rect.width - r), rect.height }, color);
            }
            else
            {
                if (first)
                    context.FillRectangle({ rect.x, rect.y + r, rect.width, LKT::Max(0.0f, rect.height - r) }, color);
                else
                    context.FillRectangle({ rect.x, rect.y, rect.width, LKT::Max(0.0f, rect.height - r) }, color);
            }
        }
    }
    Size Border::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i); if (!child) continue;
            child->Measure({ LKT::Max(0.0f, availableSize.width - m_padding.left - m_padding.right - m_borderThickness * 2.0f), LKT::Max(0.0f, availableSize.height - m_padding.top - m_padding.bottom - m_borderThickness * 2.0f) });
            desired.width = LKT::Max(desired.width, child->DesiredSize().width);
            desired.height = LKT::Max(desired.height, child->DesiredSize().height);
        }
        desired.width += m_padding.left + m_padding.right + m_borderThickness * 2.0f;
        desired.height += m_padding.top + m_padding.bottom + m_borderThickness * 2.0f;
        return { LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height) };
    }

    void Border::ArrangeOverride(const Size&)
    {
        Rect r = Bounds();
        r.x += m_padding.left + m_borderThickness; r.y += m_padding.top + m_borderThickness;
        r.width = LKT::Max(0.0f, r.width - m_padding.left - m_padding.right - m_borderThickness * 2.0f);
        r.height = LKT::Max(0.0f, r.height - m_padding.top - m_padding.bottom - m_borderThickness * 2.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i) { UIElement* child = ChildAt(i); if (child) child->Arrange(r); }
    }

    Border::~Border()
    {
        if (OwningWindow()) OwningWindow()->UnregisterAnimationClient(this);
    }

    void Border::SetBorderBeam(bool value) noexcept
    {
        if (!CheckAccess() || m_beamEnabled == value) return;
        m_beamEnabled = value;
        m_beamEpoch = 0;
        if (OwningWindow())
        {
            if (value) OwningWindow()->RegisterAnimationClient(this);
            else OwningWindow()->UnregisterAnimationClient(this);
        }
        InvalidateVisual();
    }

    void Border::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window) previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window && m_beamEnabled) window->RegisterAnimationClient(this);
    }

    void Border::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_beamEnabled) return;
        if (m_beamEpoch == 0) m_beamEpoch = now;
        // Keep time/state advancing implicitly through m_beamEpoch, but do not force
        // a Window repaint while this Border was not rendered in the current pass.
        InvalidateAnimationVisual();
    }

    void Border::OnRender(RenderContext& context)
    {
        if (BackBrush()) context.FillRoundedRectangle(Bounds(), m_cornerRadius, *BackBrush());
        const Color border = m_borderColorExplicit ? m_borderColor : ResolveThemeColor(ThemeColorRole::Border, m_borderColor);
        if (m_borderThickness > 0.0f) context.DrawRoundedRectangle(Bounds(), m_cornerRadius, border, m_borderThickness, m_borderStyle);

        if (m_beamEnabled)
        {
            const unsigned long long now = ::GetTickCount64();
            if (m_beamEpoch == 0) m_beamEpoch = now;
            const unsigned long long elapsed = now >= m_beamEpoch ? now - m_beamEpoch : 0;
            float progress = static_cast<float>(elapsed % m_beamDuration) / static_cast<float>(m_beamDuration);
            if (m_beamReverse) progress = 1.0f - progress;
            const Color beam = m_beamColorExplicit ? m_beamColor : ResolveThemeColor(ThemeColorRole::Accent, m_beamColor);
            Color tail = m_beamTailExplicit ? m_beamTailColor : beam;
            if (!m_beamTailExplicit) tail.a = 0.0f;
            context.DrawBorderBeam(Bounds(), m_cornerRadius, beam, tail, m_beamLineWidth, m_beamSize, progress);
        }

        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i)) child->Render(context);
        }
    }

    Size SplitterPanel::MeasureOverride(const Size& availableSize)
    {
        return Grid::MeasureOverride(availableSize);
    }

    void SplitterPanel::ArrangeOverride(const Size& finalSize)
    {
        Grid::ArrangeOverride(finalSize);
    }

    Splitter::Splitter()
    {
        SetBackColor(Color::Transparent());
    }

    SplitterPanel* Splitter::PaneAt(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(ChildCount())
            ? dynamic_cast<SplitterPanel*>(ChildAt(static_cast<LKT::usize>(index))) : nullptr;
    }

    Rect Splitter::DividerRect(int dividerIndex) const noexcept
    {
        if (dividerIndex < 0 || dividerIndex + 1 >= static_cast<int>(ChildCount())) return {};
        SplitterPanel* pane = PaneAt(dividerIndex);
        if (!pane) return {};
        const Rect b = pane->Bounds();
        if (m_orientation == Orientation::Horizontal)
            return { b.x + b.width, Bounds().y, m_dividerSize, Bounds().height };
        return { Bounds().x, b.y + b.height, Bounds().width, m_dividerSize };
    }

    Rect Splitter::DividerHitRect(int dividerIndex) const noexcept
    {
        Rect d = DividerRect(dividerIndex);
        if (d.width <= 0.0f || d.height <= 0.0f) return {};
        if (m_orientation == Orientation::Horizontal)
        {
            const float width = LKT::Max(m_dividerHitSize, d.width);
            return { d.x + (d.width - width) * 0.5f, d.y, width, d.height };
        }
        const float height = LKT::Max(m_dividerHitSize, d.height);
        return { d.x, d.y + (d.height - height) * 0.5f, d.width, height };
    }

    bool Splitter::ShouldShowCollapseButtons(int dividerIndex) const noexcept
    {
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if ((!before || !before->Collapsible()) && (!after || !after->Collapsible())) return false;
        if (m_collapsibleIconMode == SplitterCollapsibleIconMode::Never) return false;
        if (m_collapsibleIconMode == SplitterCollapsibleIconMode::Always) return true;
        if ((before && before->Collapsed()) || (after && after->Collapsed())) return true;
        return dividerIndex == m_hoverDivider || dividerIndex == m_dragDivider || dividerIndex == m_hoverCollapseDivider;
    }

    Rect Splitter::CollapseButtonRect(int dividerIndex, bool beforePane) const noexcept
    {
        if (!ShouldShowCollapseButtons(dividerIndex)) return {};
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        SplitterPanel* pane = beforePane ? before : after;
        if (!pane || !pane->Collapsible()) return {};

        // When one side is collapsed, only show that side's expand affordance and
        // place it inside the still-visible neighbor. This avoids an off-control
        // button at the outer edge and mirrors Ant Design's collapsed behavior.
        bool placeBeforeSide = beforePane;
        if (before && before->Collapsed())
        {
            if (!beforePane) return {};
            placeBeforeSide = false;
        }
        else if (after && after->Collapsed())
        {
            if (beforePane) return {};
            placeBeforeSide = true;
        }

        const Rect d = DividerRect(dividerIndex);
        if (d.width <= 0.0f || d.height <= 0.0f) return {};
        const float centerX = d.x + d.width * 0.5f;
        const float centerY = d.y + d.height * 0.5f;
        if (m_orientation == Orientation::Horizontal)
        {
            const float width = 16.0f;
            const float height = 30.0f;
            const float gap = 1.0f;
            return placeBeforeSide
                ? Rect{ centerX - gap - width, centerY - height * 0.5f, width, height }
                : Rect{ centerX + gap, centerY - height * 0.5f, width, height };
        }
        const float width = 30.0f;
        const float height = 16.0f;
        const float gap = 1.0f;
        return placeBeforeSide
            ? Rect{ centerX - width * 0.5f, centerY - gap - height, width, height }
            : Rect{ centerX - width * 0.5f, centerY + gap, width, height };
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
        return before && after && before->Resizable() && after->Resizable() && !before->Collapsed() && !after->Collapsed();
    }

    int Splitter::DividerAt(Point point) const noexcept
    {
        for (int i = 0; i + 1 < static_cast<int>(ChildCount()); ++i)
            if (DividerHitRect(i).Contains(point)) return i;
        return -1;
    }

    UIElement* Splitter::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point)) return nullptr;
        int divider = -1;
        bool beforePane = false;
        if (CollapseButtonAt(point, divider, beforePane) || DividerAt(point) >= 0) return this;
        return Panel::HitTest(point);
    }

    Size Splitter::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child) continue;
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
        if (m_orientation == Orientation::Horizontal) desired.width += dividers; else desired.height += dividers;
        return { LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height) };
    }

    void Splitter::ArrangeOverride(const Size&)
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0) return;
        const float total = m_orientation == Orientation::Horizontal ? Bounds().width : Bounds().height;
        const float paneTotal = LKT::Max(0.0f, total - static_cast<float>(LKT::Max(0, count - 1)) * m_dividerSize);
        float explicitTotal = 0.0f;
        int autoCount = 0;
        for (int i = 0; i < count; ++i)
        {
            SplitterPanel* pane = PaneAt(i);
            if (!pane || pane->Collapsed()) continue;
            if (pane->PaneSize() >= 0.0f) explicitTotal += LKT::Clamp(pane->PaneSize(), pane->MinimumSize(), pane->MaximumSize());
            else ++autoCount;
        }
        float remaining = LKT::Max(0.0f, paneTotal - explicitTotal);
        const float autoSize = autoCount > 0 ? remaining / static_cast<float>(autoCount) : 0.0f;
        float cursor = m_orientation == Orientation::Horizontal ? Bounds().x : Bounds().y;
        for (int i = 0; i < count; ++i)
        {
            SplitterPanel* pane = PaneAt(i);
            UIElement* child = ChildAt(static_cast<LKT::usize>(i));
            if (!child) continue;
            float extent = 0.0f;
            if (pane && !pane->Collapsed())
            {
                extent = pane->PaneSize() >= 0.0f ? pane->PaneSize() : autoSize;
                extent = LKT::Clamp(extent, pane->MinimumSize(), pane->MaximumSize());
            }
            Rect r{};
            if (m_orientation == Orientation::Horizontal) r = { cursor, Bounds().y, extent, Bounds().height };
            else r = { Bounds().x, cursor, Bounds().width, extent };
            child->Arrange(r);
            cursor += extent;
            if (i + 1 < count) cursor += m_dividerSize;
        }
    }

    float Splitter::ClampDividerDelta(int dividerIndex, float delta) const noexcept
    {
        const SplitterPanel* before = PaneAt(dividerIndex);
        const SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after) return 0.0f;
        const float total = m_dragBeforeStart + m_dragAfterStart;
        const float lower = LKT::Max(0.0f, LKT::Max(before->MinimumSize(), total - after->MaximumSize()));
        const float upper = LKT::Min(total, LKT::Min(before->MaximumSize(), total - after->MinimumSize()));
        // Incompatible constraints have no feasible pair. Do not oscillate.
        if (lower > upper) return 0.0f;
        return LKT::Clamp(m_dragBeforeStart + delta, lower, upper) - m_dragBeforeStart;
    }

    void Splitter::ApplyDividerDelta(int dividerIndex, float delta, bool raiseEvent)
    {
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after) return;
        delta = ClampDividerDelta(dividerIndex, delta);
        const float beforeSize = m_dragBeforeStart + delta;
        const float afterSize = m_dragAfterStart - delta;
        const float oldBefore = m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height;
        const float oldAfter = m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height;
        if (::fabsf(beforeSize - oldBefore) < 0.001f && ::fabsf(afterSize - oldAfter) < 0.001f) return;

        // Set both logical extents before a single layout sees them. The public
        // pane setters each request layout and must not be used sequentially here.
        before->m_size = LKT::Max(0.0f, beforeSize);
        after->m_size = LKT::Max(0.0f, afterSize);
        InvalidateLayout();
        InvalidateVisual();
        if (raiseEvent && m_resize) m_resize(*this, dividerIndex, beforeSize, afterSize, m_resizeContext);
    }

    void Splitter::ResetDivider(int dividerIndex)
    {
        if (!CheckAccess()) return;
        SplitterPanel* before = PaneAt(dividerIndex);
        SplitterPanel* after = PaneAt(dividerIndex + 1);
        if (!before || !after) return;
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
            if (!args.leftButtonDown || !DividerResizable(m_dragDivider))
            {
                OnMouseCaptureLost();
                return;
            }
            const float rawDelta = m_orientation == Orientation::Horizontal ? args.position.x - m_dragStart.x : args.position.y - m_dragStart.y;
            const float delta = ClampDividerDelta(m_dragDivider, rawDelta);
            // Identical positions and repeated motion beyond a min/max boundary
            // must not produce more layout passes or Resize callbacks.
            if (::fabsf(delta - m_previewDelta) < 0.001f) return;
            m_previewDelta = delta;
            if (!m_lazy) ApplyDividerDelta(m_dragDivider, delta, true);
            else InvalidateVisual();
            return;
        }

        int collapseDivider = -1;
        bool collapseBefore = false;
        const bool overCollapse = CollapseButtonAt(args.position, collapseDivider, collapseBefore);
        const int hover = overCollapse ? collapseDivider : DividerAt(args.position);
        const bool changed = hover != m_hoverDivider ||
            (overCollapse ? (m_hoverCollapseDivider != collapseDivider || m_hoverCollapseBefore != collapseBefore) : m_hoverCollapseDivider != -1);
        m_hoverDivider = hover;
        m_hoverCollapseDivider = overCollapse ? collapseDivider : -1;
        m_hoverCollapseBefore = overCollapse && collapseBefore;
        if (changed) InvalidateVisual();
    }

    void Splitter::OnMouseLeave(MouseEventArgs&)
    {
        if (m_dragDivider < 0)
        {
            const bool changed = m_hoverDivider != -1 || m_hoverCollapseDivider != -1;
            m_hoverDivider = -1;
            m_hoverCollapseDivider = -1;
            if (changed) InvalidateVisual();
        }
    }

    void Splitter::OnMouseDown(MouseEventArgs& args)
    {
        int collapseDivider = -1;
        bool collapseBefore = false;
        if (CollapseButtonAt(args.position, collapseDivider, collapseBefore))
        {
            SplitterPanel* pane = PaneAt(collapseBefore ? collapseDivider : collapseDivider + 1);
            SplitterPanel* other = PaneAt(collapseBefore ? collapseDivider + 1 : collapseDivider);
            if (pane && pane->Collapsible())
            {
                const bool collapse = !pane->Collapsed();
                if (collapse && other && other->Collapsed()) other->SetCollapsed(false);
                pane->SetCollapsed(collapse);
                InvalidateLayout();
                InvalidateVisual();
                args.handled = true;
                return;
            }
        }

        const int divider = DividerAt(args.position);
        if (divider < 0 || !DividerResizable(divider)) return;
        SplitterPanel* before = PaneAt(divider);
        SplitterPanel* after = PaneAt(divider + 1);
        if (!before || !after) return;
        m_dragDivider = divider;
        m_dragStart = args.position;
        m_dragBeforeStart = m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height;
        m_dragAfterStart = m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height;
        m_previewDelta = 0.0f;
        if (m_resizeStart) m_resizeStart(*this, divider, m_dragBeforeStart, m_dragAfterStart, m_resizeStartContext);
        args.handled = true;
        InvalidateVisual();
    }

    void Splitter::OnMouseUp(MouseEventArgs& args)
    {
        if (m_dragDivider < 0) return;
        const int divider = m_dragDivider;
        const bool canResize = DividerResizable(divider);
        const float rawDelta = m_orientation == Orientation::Horizontal ? args.position.x - m_dragStart.x : args.position.y - m_dragStart.y;
        const float delta = ClampDividerDelta(divider, rawDelta);
        // Stop the gesture before invoking callbacks. Commit the release position
        // too, including when no final WM_MOUSEMOVE preceded WM_LBUTTONUP.
        m_dragDivider = -1;
        m_previewDelta = 0.0f;
        args.handled = true;
        if (canResize) ApplyDividerDelta(divider, delta, true);
        SplitterPanel* before = PaneAt(divider);
        SplitterPanel* after = PaneAt(divider + 1);
        const float beforeSize = before ? (m_orientation == Orientation::Horizontal ? before->Bounds().width : before->Bounds().height) : 0.0f;
        const float afterSize = after ? (m_orientation == Orientation::Horizontal ? after->Bounds().width : after->Bounds().height) : 0.0f;
        InvalidateVisual();
        if (m_resizeEnd) m_resizeEnd(*this, divider, beforeSize, afterSize, m_resizeEndContext);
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
        if (divider < 0) return;
        ResetDivider(divider);
        args.handled = true;
    }

    void Splitter::OnRender(RenderContext& context)
    {
        if (BackBrush()) context.FillRectangle(Bounds(), *BackBrush());

        // Regions are rendered first. The splitter seam, drag affordance and
        // collapse buttons are then drawn as one overlay owned by Splitter.
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i)) child->Render(context);
        }

        Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71,85,105));
        Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237));
        Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148,163,184));
        Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15,23,42));
        Color surfaceHover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30,41,59));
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
                    if (m_orientation == Orientation::Horizontal) icon = before->Collapsed() ? L"Right" : L"Left";
                    else icon = before->Collapsed() ? L"Down" : L"Up";
                    Icon::DrawNamed(context, icon,
                        { button.x + (button.width-12.0f)*0.5f, button.y + (button.height-12.0f)*0.5f, 12.0f, 12.0f },
                        hovered ? accent : muted);
                }
                if (after && after->Collapsible())
                {
                    Rect button = CollapseButtonRect(i, false);
                    const bool hovered = m_hoverCollapseDivider == i && !m_hoverCollapseBefore;
                    context.FillRoundedRectangle(button, 3.0f, hovered ? surfaceHover : surface);
                    context.DrawRoundedRectangle(button, 3.0f, border, 1.0f);
                    const wchar_t* icon = nullptr;
                    if (m_orientation == Orientation::Horizontal) icon = after->Collapsed() ? L"Left" : L"Right";
                    else icon = after->Collapsed() ? L"Up" : L"Down";
                    Icon::DrawNamed(context, icon,
                        { button.x + (button.width-12.0f)*0.5f, button.y + (button.height-12.0f)*0.5f, 12.0f, 12.0f },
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
                if (!activeGrip) grip.a *= 0.72f;
                const float thickness = activeGrip ? 3.0f : 2.0f;
                if (m_orientation == Orientation::Horizontal)
                {
                    const float cx = d.x + d.width * 0.5f;
                    const float cy = d.y + d.height * 0.5f;
                    context.FillRoundedRectangle({ cx - thickness * 0.5f, cy - 12.0f, thickness, 24.0f }, thickness * 0.5f, grip);
                }
                else
                {
                    const float cx = d.x + d.width * 0.5f;
                    const float cy = d.y + d.height * 0.5f;
                    context.FillRoundedRectangle({ cx - 12.0f, cy - thickness * 0.5f, 24.0f, thickness }, thickness * 0.5f, grip);
                }
            }
        }

        if (m_lazy && m_dragDivider >= 0)
        {
            Rect preview = DividerRect(m_dragDivider);
            if (m_orientation == Orientation::Horizontal)
            {
                preview.x += m_previewDelta;
                preview.width = LKT::Max(2.0f, preview.width);
            }
            else
            {
                preview.y += m_previewDelta;
                preview.height = LKT::Max(2.0f, preview.height);
            }
            Color previewColor = accent;
            previewColor.a *= 0.86f;
            context.FillRectangle(preview, previewColor);
        }
    }

    Size Separator::MeasureOverride(const Size& availableSize)
    {
        const float hitExtent = m_resizable ? LKT::Max(6.0f, m_lineThickness) : m_lineThickness;
        return m_orientation == Orientation::Horizontal
            ? Size{ availableSize.width, hitExtent }
            : Size{ hitExtent, availableSize.height };
    }

    bool Separator::FindResizeSiblings(UIElement*& before, UIElement*& after) const noexcept
    {
        before = nullptr;
        after = nullptr;
        Panel* panel = dynamic_cast<Panel*>(Parent());
        if (!panel) return false;
        for (LKT::usize i = 0; i < panel->ChildCount(); ++i)
        {
            if (panel->ChildAt(i) != this) continue;
            if (i == 0 || i + 1 >= panel->ChildCount()) return false;
            before = panel->ChildAt(i - 1);
            after = panel->ChildAt(i + 1);
            return before != nullptr && after != nullptr;
        }
        return false;
    }

    void Separator::OnMouseEnter(MouseEventArgs& args)
    {
        (void)args;
        if (m_resizable && !m_hovered) { m_hovered = true; InvalidateVisual(); }
    }

    void Separator::OnMouseLeave(MouseEventArgs& args)
    {
        (void)args;
        if (!m_dragging && m_hovered) { m_hovered = false; InvalidateVisual(); }
    }

    void Separator::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_resizable || !FindResizeSiblings(m_before, m_after)) return;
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
        if (!m_dragging || !m_before || !m_after) return;
        const float delta = m_orientation == Orientation::Vertical
            ? args.position.x - m_dragStart.x
            : args.position.y - m_dragStart.y;
        const float total = m_beforeStart + m_afterStart;
        float beforeExtent = m_beforeStart + delta;
        beforeExtent = LKT::Clamp(beforeExtent, m_minimumPaneSize, LKT::Max(m_minimumPaneSize, total - m_minimumPaneSize));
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
        if (!m_dragging) return;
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
            context.DrawLine({ Bounds().x, Bounds().y + Bounds().height * 0.5f }, { Bounds().x + Bounds().width, Bounds().y + Bounds().height * 0.5f }, line, m_lineThickness);
        else
            context.DrawLine({ Bounds().x + Bounds().width * 0.5f, Bounds().y }, { Bounds().x + Bounds().width * 0.5f, Bounds().y + Bounds().height }, line, m_lineThickness);
    }

    RadioButton::RadioButton()
    {
        SetText(L"RadioButton");
        SetBackColor(Color::Transparent());
        SetPadding(Thickness(0.0f));
        SetButtonSize(ButtonSize::Middle);
    }

    bool RadioButton::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        const Rect b = Bounds();
        if (m_variant == RadioVariant::Button)
        {
            rect = b;
            if (const RadioGroup* group = dynamic_cast<const RadioGroup*>(Parent()))
                cornerRadius = group->IsFirstRadio(this) && group->IsLastRadio(this) ? group->CornerRadius() : 0.0f;
            else
                cornerRadius = 7.0f;
            return Focusable() && IsEnabled() && b.width > 0.0f && b.height > 0.0f;
        }
        const float d = SizeMode() == ButtonSize::Small ? 16.0f : (SizeMode() == ButtonSize::Large ? 20.0f : 18.0f);
        rect = { b.x + 1.0f, b.y + (b.height - d) * 0.5f, d, d };
        cornerRadius = d * 0.5f;
        return Focusable() && IsEnabled() && rect.width > 0.0f && rect.height > 0.0f;
    }

    Size RadioButton::MeasureOverride(const Size& availableSize)
    {
        const float font = FontSize();
        const float h = SizeMode() == ButtonSize::Small ? 28.0f : (SizeMode() == ButtonSize::Large ? 40.0f : 34.0f);
        const float textWidth = static_cast<float>(Text().Length()) * font * 0.58f;
        const float w = m_variant == RadioVariant::Button ? LKT::Max(70.0f, textWidth + 30.0f) : textWidth + 34.0f;
        return { LKT::Min(availableSize.width, w), LKT::Min(availableSize.height, h) };
    }

    void RadioButton::OnRender(RenderContext& context)
    {
        const Rect b = Bounds();
        Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237));
        Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100,116,139));
        Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30,41,59));
        Color text = EffectiveForeground();
        if (!IsEnabled()) { accent.a *= 0.45f; border.a *= 0.45f; surface.a *= 0.55f; text.a *= 0.45f; }

        if (m_variant == RadioVariant::Button)
        {
            const bool checked = IsChecked();
            const bool solid = m_buttonStyle == RadioButtonStyle::Solid;
            const Color fill = checked && solid ? accent : (checked ? ResolveThemeColor(ThemeColorRole::Selection, surface) : surface);
            if (const RadioGroup* group = dynamic_cast<const RadioGroup*>(Parent()))
            {
                if (checked)
                    FillRadioGroupSegment(context, b, group->CornerRadius(), group->IsFirstRadio(this), group->IsLastRadio(this), group->GetOrientation(), fill);
                context.DrawText(Text(), b, FontSize(), checked && solid ? ResolveThemeColor(ThemeColorRole::WindowBack, Color::White()) : (checked ? accent : text),
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                return;
            }
            context.FillRoundedRectangle(b, 7.0f, fill);
            context.DrawRoundedRectangle(b, 7.0f, checked ? accent : border, checked ? 1.5f : 1.0f);
            context.DrawText(Text(), b, FontSize(), checked && solid ? ResolveThemeColor(ThemeColorRole::WindowBack, Color::White()) : (checked ? accent : text),
                DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            return;
        }

        const float d = SizeMode() == ButtonSize::Small ? 16.0f : (SizeMode() == ButtonSize::Large ? 20.0f : 18.0f);
        const Rect box{ b.x + 1.0f, b.y + (b.height-d)*0.5f, d, d };
        const Point c{ box.x + d*0.5f, box.y + d*0.5f };
        context.FillRoundedRectangle(box, d*0.5f, surface);
        context.DrawRoundedRectangle(box, d*0.5f, IsChecked() ? accent : border, IsChecked() ? 1.8f : 1.0f);
        if (IsChecked())
        {
            const float inner = d * 0.46f;
            context.FillRoundedRectangle({ c.x-inner*0.5f,c.y-inner*0.5f,inner,inner }, inner*0.5f, accent);
        }
        context.DrawText(Text(), { b.x+d+10.0f,b.y,LKT::Max(0.0f,b.width-d-10.0f),b.height }, FontSize(), text,
            DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void RadioButton::OnClick()
    {
        if (!IsEnabled() || IsChecked()) return;
        if (RadioGroup* group = dynamic_cast<RadioGroup*>(Parent()))
        {
            group->SelectRadio(this);
        }
        else if (Panel* panel = dynamic_cast<Panel*>(Parent()))
        {
            for (LKT::usize i=0;i<panel->ChildCount();++i)
            {
                RadioButton* radio=dynamic_cast<RadioButton*>(panel->ChildAt(i));
                if (radio && radio!=this && radio->GroupName()==m_groupName) radio->SetChecked(false);
            }
            SetChecked(true);
        }
        else
        {
            SetChecked(true);
        }
        Button::OnClick();
    }

    RadioGroup::RadioGroup()
    {
        SetBackColor(Color::Transparent());
    }

    LKT::usize RadioGroup::RadioCount() const noexcept
    {
        LKT::usize count = 0;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
            if (dynamic_cast<const RadioButton*>(ChildAt(i))) ++count;
        return count;
    }

    void RadioGroup::ApplyChildSettings()
    {
        // v1.15: Radio has two supported presentations only:
        // classic radio marks and Block segmented buttons.
        const RadioVariant desiredVariant = m_block ? RadioVariant::Button : RadioVariant::Radio;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* radio = dynamic_cast<RadioButton*>(ChildAt(i));
            if (!radio) continue;
            if (radio->VariantMode() != desiredVariant) radio->SetRadioVariant(desiredVariant);
            if (m_block && radio->RadioStyle() != RadioButtonStyle::Solid) radio->SetRadioButtonStyle(RadioButtonStyle::Solid);
            if (m_sizeExplicit && radio->SizeMode() != m_size) radio->SetButtonSize(m_size);
        }
    }

    bool RadioGroup::UsesButtonPresentation() const noexcept
    {
        return m_block;
    }

    bool RadioGroup::IsFirstRadio(const RadioButton* radio) const noexcept
    {
        if (!radio) return false;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            const RadioButton* current = dynamic_cast<const RadioButton*>(ChildAt(i));
            if (current) return current == radio;
        }
        return false;
    }

    bool RadioGroup::IsLastRadio(const RadioButton* radio) const noexcept
    {
        if (!radio) return false;
        for (LKT::usize i = ChildCount(); i > 0; --i)
        {
            const RadioButton* current = dynamic_cast<const RadioButton*>(ChildAt(i - 1));
            if (current) return current == radio;
        }
        return false;
    }

    void RadioGroup::SelectRadio(RadioButton* radio)
    {
        if (!CheckAccess() || !radio) return;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* current = dynamic_cast<RadioButton*>(ChildAt(i));
            if (current) current->SetChecked(current == radio);
        }
        InvalidateVisual();
    }

    Size RadioGroup::MeasureOverride(const Size& availableSize)
    {
        ApplyChildSettings();
        Size desired{};
        const bool buttonPresentation = UsesButtonPresentation();
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child) continue;
            child->Measure(availableSize);
            const Size childSize = child->DesiredSize();
            if (m_orientation == Orientation::Horizontal)
            {
                desired.width += childSize.width;
                desired.height = LKT::Max(desired.height, childSize.height);
            }
            else
            {
                desired.width = LKT::Max(desired.width, childSize.width);
                desired.height += childSize.height;
            }
        }
        if (m_block) desired.width = availableSize.width;
        if (buttonPresentation && m_orientation == Orientation::Horizontal && RadioCount() == 0) desired.width = 0.0f;
        return { LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height) };
    }

    void RadioGroup::ArrangeOverride(const Size& finalSize)
    {
        ApplyChildSettings();
        const Rect bounds = Bounds();
        const bool buttonPresentation = UsesButtonPresentation();
        if (m_orientation == Orientation::Horizontal)
        {
            float naturalWidth = 0.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (child) naturalWidth += child->DesiredSize().width;
            }
            const bool stretch = m_block || Width() >= 0.0f;
            const float contentWidth = stretch ? finalSize.width : LKT::Min(finalSize.width, naturalWidth);
            m_contentBounds = { bounds.x, bounds.y, contentWidth, finalSize.height };

            const LKT::usize radioCount = RadioCount();
            const float equalWidth = (m_block && buttonPresentation && radioCount > 0) ? contentWidth / static_cast<float>(radioCount) : 0.0f;
            float x = bounds.x;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (!child) continue;
                const bool isRadio = dynamic_cast<RadioButton*>(child) != nullptr;
                const float width = equalWidth > 0.0f && isRadio ? equalWidth : child->DesiredSize().width;
                child->Arrange({ x, bounds.y, LKT::Max(0.0f, LKT::Min(width, bounds.x + contentWidth - x)), finalSize.height });
                x += width;
            }
        }
        else
        {
            float naturalWidth = 0.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (child) naturalWidth = LKT::Max(naturalWidth, child->DesiredSize().width);
            }
            const bool stretch = m_block || Width() >= 0.0f;
            const float contentWidth = stretch ? finalSize.width : LKT::Min(finalSize.width, naturalWidth);
            m_contentBounds = { bounds.x, bounds.y, contentWidth, finalSize.height };
            float y = bounds.y;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                UIElement* child = ChildAt(i);
                if (!child) continue;
                const float height = child->DesiredSize().height;
                child->Arrange({ bounds.x, y, contentWidth, LKT::Max(0.0f, LKT::Min(height, bounds.y + finalSize.height - y)) });
                y += height;
            }
        }
    }

    void RadioGroup::OnRender(RenderContext& context)
    {
        ApplyChildSettings();
        if (!UsesButtonPresentation())
        {
            Panel::OnRender(context);
            return;
        }

        const Rect b = m_contentBounds.width > 0.0f && m_contentBounds.height > 0.0f ? m_contentBounds : Bounds();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30,41,59));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100,116,139));
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237));
        context.FillRoundedRectangle(b, m_cornerRadius, surface);
        Panel::OnRender(context);
        context.DrawRoundedRectangle(b, m_cornerRadius, border, 1.0f);

        RadioButton* previous = nullptr;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            RadioButton* current = dynamic_cast<RadioButton*>(ChildAt(i));
            if (!current) continue;
            if (previous)
            {
                const Color separator = (previous->IsChecked() || current->IsChecked()) ? accent : border;
                if (m_orientation == Orientation::Horizontal)
                    context.DrawLine({ current->Bounds().x, b.y }, { current->Bounds().x, b.y + b.height }, separator, 1.0f);
                else
                    context.DrawLine({ b.x, current->Bounds().y }, { b.x + b.width, current->Bounds().y }, separator, 1.0f);
            }
            previous = current;
        }
    }

    ToggleSwitch::ToggleSwitch()
    {
        SetText(L"Toggle");
        SetBackColor(Color::Transparent());
        SetPadding(Thickness(0.0f));
        m_visualState = IsChecked() ? 1.0f : 0.0f;
    }

    ToggleSwitch::~ToggleSwitch()
    {
        if (OwningWindow()) OwningWindow()->UnregisterAnimationClient(this);
    }

    void ToggleSwitch::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window) previous->UnregisterAnimationClient(this);
        ToggleButton::AttachToWindow(window);
        if (window && m_animating) window->RegisterAnimationClient(this);
    }

    void ToggleSwitch::StartToggleAnimation()
    {
        m_animationFrom = m_visualState;
        m_animationTo = IsChecked() ? 1.0f : 0.0f;
        m_animationStart = ::GetTickCount64();
        m_animating = true;
        if (OwningWindow()) OwningWindow()->RegisterAnimationClient(this);
        InvalidateVisual();
    }

    void ToggleSwitch::OnClick()
    {
        ToggleButton::OnClick();
        StartToggleAnimation();
    }

    void ToggleSwitch::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_animating) return;
        if (m_animationStart == 0) m_animationStart = now;
        const unsigned long long elapsed = now - m_animationStart;
        float t = m_animationDuration == 0 ? 1.0f : static_cast<float>(elapsed) / static_cast<float>(m_animationDuration);
        if (t >= 1.0f) t = 1.0f;
        // smoothstep
        const float e = t * t * (3.0f - 2.0f * t);
        m_visualState = m_animationFrom + (m_animationTo - m_animationFrom) * e;
        InvalidateAnimationVisual();
        if (t >= 1.0f)
        {
            m_animating = false;
            m_visualState = m_animationTo;
            if (OwningWindow()) OwningWindow()->UnregisterAnimationClient(this);
        }
    }

    bool ToggleSwitch::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        const Rect b = Bounds();
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() || !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        rect = { b.x, b.y + (b.height - 24.0f) * 0.5f, trackWidth, 24.0f };
        cornerRadius = 12.0f;
        return Focusable() && rect.width > 0.0f && rect.height > 0.0f;
    }

    Size ToggleSwitch::MeasureOverride(const Size& availableSize)
    {
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() || !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        const float labelWidth = Text().IsEmpty() ? 0.0f : 10.0f + static_cast<float>(Text().Length()) * FontSize() * 0.58f;
        return { LKT::Min(availableSize.width, trackWidth + labelWidth), LKT::Min(availableSize.height, 30.0f) };
    }

    void ToggleSwitch::OnRender(RenderContext& context)
    {
        if (!m_animating) m_visualState = IsChecked() ? 1.0f : 0.0f;
        const Rect b = Bounds();
        const bool hasInner = !m_checkedText.IsEmpty() || !m_uncheckedText.IsEmpty() || !m_checkedIcon.IsEmpty() || !m_uncheckedIcon.IsEmpty();
        const float trackWidth = hasInner ? 58.0f : 44.0f;
        Rect track{ b.x, b.y + (b.height - 24.0f) * 0.5f, trackWidth, 24.0f };
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237));
        const Color offTrack = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(51,65,85));
        const Color handle = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color label = EffectiveForeground();
        const Color innerText = ResolveThemeColor(ThemeColorRole::WindowBack, Color::White());
        Color trackColor{
            offTrack.r + (accent.r - offTrack.r) * m_visualState,
            offTrack.g + (accent.g - offTrack.g) * m_visualState,
            offTrack.b + (accent.b - offTrack.b) * m_visualState,
            offTrack.a + (accent.a - offTrack.a) * m_visualState
        };
        context.FillRoundedRectangle(track, 12.0f, trackColor);

        const float handleSize = 20.0f;
        const float leftX = track.x + 2.0f;
        const float rightX = track.x + track.width - handleSize - 2.0f;
        const float handleX = leftX + (rightX - leftX) * m_visualState;
        Rect knob{ handleX, track.y + 2.0f, handleSize, handleSize };
        context.FillRoundedRectangle(knob, 10.0f, handle);

        const bool checkedSide = m_visualState >= 0.5f;
        const LKT::String& inner = checkedSide ? m_checkedText : m_uncheckedText;
        const LKT::String& icon = checkedSide ? m_checkedIcon : m_uncheckedIcon;
        Rect content = track;
        if (checkedSide) { content.x += 5.0f; content.width = LKT::Max(0.0f, knob.x - content.x - 3.0f); }
        else { content.x = knob.x + knob.width + 3.0f; content.width = LKT::Max(0.0f, track.x + track.width - content.x - 5.0f); }
        if (!icon.IsEmpty())
        {
            const float iconSize = 12.0f;
            const float rotation = m_rotateIcon ? m_visualState * 180.0f : 0.0f;
            Icon::DrawNamed(context, icon, { content.x + (content.width-iconSize)*0.5f, content.y + (content.height-iconSize)*0.5f, iconSize, iconSize }, innerText, rotation);
        }
        else if (!inner.IsEmpty())
        {
            context.DrawText(inner, content, LKT::Max(10.0f, FontSize()*0.72f), innerText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        if (!Text().IsEmpty())
            context.DrawText(Text(), { track.x + track.width + 10.0f, b.y, LKT::Max(0.0f,b.width-track.width-10.0f), b.height }, FontSize(), label, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    Slider::Slider()
    {
        SetFocusable(true);
        m_values.Add(0.0f);
        m_disabledHandles.Add(0.0f);
    }

    bool Slider::Blur()
    {
        Window* window = OwningWindow();
        if (!window) return false;
        if (window->FocusedElement() != this) return true;
        return window->FocusElement(nullptr);
    }

    bool Slider::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    { (void)rect; (void)cornerRadius; return false; }

    void Slider::EnsurePrimaryHandle()
    {
        if (!m_values.IsEmpty()) return;
        m_values.Add(static_cast<float>(m_minimum));
        m_disabledHandles.Add(0.0f);
        m_activeHandle = 0;
    }

    bool Slider::AnyHandleDisabled() const noexcept
    {
        for (LKT::usize i = 0; i < m_disabledHandles.Count(); ++i)
            if (m_disabledHandles[i] > 0.5f) return true;
        return false;
    }

    void Slider::SetMinimum(double value) noexcept
    {
        if (!CheckAccess()) return;
        m_minimum = value;
        if (m_maximum < m_minimum) m_maximum = m_minimum;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetMaximum(double value) noexcept
    {
        if (!CheckAccess()) return;
        m_maximum = value < m_minimum ? m_minimum : value;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetStep(double value) noexcept
    {
        if (!CheckAccess()) return;
        m_step = value <= 0.0 ? 1.0 : value;
        m_stepToMarksOnly = false;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetValue(double value) noexcept
    {
        if (!CheckAccess()) return;
        EnsurePrimaryHandle();
        if (m_range && m_values.Count() > 1)
        {
            SetHandleValue(m_activeHandle >= 0 && m_activeHandle < static_cast<int>(m_values.Count()) ? m_activeHandle : 0, value);
            return;
        }
        const double oldPrimary = Value();
        m_values[0] = static_cast<float>(SnapValue(value));
        m_activeHandle = 0;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetRange(bool value) noexcept
    {
        if (!CheckAccess() || m_range == value) return;
        const double oldPrimary = Value();
        m_range = value;
        EnsurePrimaryHandle();
        if (m_range && m_values.Count() == 1)
        {
            const float current = m_values[0];
            m_values.Add(current);
            m_disabledHandles.Add(0.0f);
            m_values[0] = static_cast<float>(m_minimum);
            SortHandles();
            m_activeHandle = static_cast<int>(m_values.Count()) - 1;
        }
        else if (!m_range && m_values.Count() > 1)
        {
            const float keep = m_values[static_cast<LKT::usize>(LKT::Clamp(m_activeHandle, 0, static_cast<int>(m_values.Count()) - 1))];
            m_values.Clear(); m_disabledHandles.Clear();
            m_values.Add(keep); m_disabledHandles.Add(0.0f);
            m_activeHandle = 0;
        }
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::ClearMarks()
    {
        if (!CheckAccess()) return;
        m_markValues.Clear();
        m_markLabels.Clear();
        InvalidateVisual();
    }

    bool Slider::AddMark(double value, const LKT::String& label)
    {
        if (!CheckAccess() || value < m_minimum || value > m_maximum) return false;
        if (!m_markValues.Add(static_cast<float>(value))) return false;
        if (!m_markLabels.Add(label)) return false;
        for (LKT::usize i = 0; i + 1 < m_markValues.Count(); ++i)
        {
            for (LKT::usize j = i + 1; j < m_markValues.Count(); ++j)
            {
                if (m_markValues[j] < m_markValues[i])
                {
                    const float v = m_markValues[i]; m_markValues[i] = m_markValues[j]; m_markValues[j] = v;
                    const LKT::String t = m_markLabels[i]; m_markLabels[i] = m_markLabels[j]; m_markLabels[j] = t;
                }
            }
        }
        InvalidateVisual();
        return true;
    }

    bool Slider::SetMarks(const LKT::String& specification)
    {
        if (!CheckAccess()) return false;
        ClearMarks();
        if (specification.IsEmpty()) return true;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            const LKT::String token = LKT::StringUtil::Trim(parts[i]);
            if (token.IsEmpty()) continue;
            const wchar_t* raw = token.CStr();
            LKT::usize colon = token.Length();
            for (LKT::usize c = 0; c < token.Length(); ++c) if (raw[c] == L':') { colon = c; break; }
            const LKT::String valueText = LKT::StringUtil::Trim(token.SubString(0, colon));
            float parsed = 0.0f;
            if (!LKT::StringUtil::TryParseFloat(valueText, parsed)) return false;
            LKT::String label = colon < token.Length() ? LKT::StringUtil::Trim(token.SubString(colon + 1, token.Length() - colon - 1)) : valueText;
            if (!AddMark(parsed, label)) return false;
        }
        return true;
    }

    void Slider::ClearHandles()
    {
        if (!CheckAccess()) return;
        const double oldPrimary = Value();
        m_values.Clear(); m_disabledHandles.Clear();
        m_activeHandle = -1; m_hoverHandle = -1;
        m_editable = m_editableRequested && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    bool Slider::AddHandle(double value, bool disabled)
    {
        if (!CheckAccess() || static_cast<int>(m_values.Count()) >= m_maximumHandleCount) return false;
        const double oldPrimary = Value();
        if (!m_values.Add(static_cast<float>(SnapValue(value)))) return false;
        if (!m_disabledHandles.Add(disabled ? 1.0f : 0.0f)) return false;
        SortHandles();
        m_range = m_values.Count() > 1 || m_range;
        m_activeHandle = NearestHandle(value, true);
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::RemoveHandle(int index)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_values.Count())) return false;
        if (HandleDisabled(index)) return false;
        const int floorCount = m_range ? m_minimumHandleCount : 1;
        if (static_cast<int>(m_values.Count()) <= floorCount) return false;
        const double oldPrimary = Value();
        LKT::FloatArray nextValues;
        LKT::FloatArray nextDisabled;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (i == index) continue;
            nextValues.Add(m_values[static_cast<LKT::usize>(i)]);
            nextDisabled.Add(m_disabledHandles[static_cast<LKT::usize>(i)]);
        }
        m_values.Swap(nextValues); m_disabledHandles.Swap(nextDisabled);
        if (m_values.IsEmpty()) m_activeHandle = -1;
        else m_activeHandle = LKT::Clamp(index, 0, static_cast<int>(m_values.Count()) - 1);
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    void Slider::SetHandleDisabled(int index, bool disabled) noexcept
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_disabledHandles.Count())) return;
        m_disabledHandles[static_cast<LKT::usize>(index)] = disabled ? 1.0f : 0.0f;
        if (disabled && m_activeHandle == index) m_dragMode = DragMode::None;
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        InvalidateVisual();
    }

    bool Slider::HandleDisabled(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(m_disabledHandles.Count()) && m_disabledHandles[static_cast<LKT::usize>(index)] > 0.5f;
    }

    double Slider::HandleValue(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(m_values.Count()) ? static_cast<double>(m_values[static_cast<LKT::usize>(index)]) : m_minimum;
    }

    bool Slider::SetHandleValue(int index, double value)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_values.Count()) || HandleDisabled(index)) return false;
        const double oldPrimary = Value();
        double next = SnapValue(value);
        const double current = m_values[static_cast<LKT::usize>(index)];
        for (int i = index - 1; i >= 0; --i)
        {
            if (HandleDisabled(i)) { if (next < m_values[static_cast<LKT::usize>(i)]) next = m_values[static_cast<LKT::usize>(i)]; break; }
        }
        for (int i = index + 1; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (HandleDisabled(i)) { if (next > m_values[static_cast<LKT::usize>(i)]) next = m_values[static_cast<LKT::usize>(i)]; break; }
        }
        m_values[static_cast<LKT::usize>(index)] = static_cast<float>(next);
        m_activeHandle = index;
        SortHandles();
        m_activeHandle = NearestHandle(next, true);
        if (current == next) return true;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::SetValues(const LKT::String& specification)
    {
        if (!CheckAccess()) return false;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        if (parts.IsEmpty()) return false;
        LKT::FloatArray values;
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            float parsed = 0.0f;
            if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[i]), parsed)) return false;
            values.Add(static_cast<float>(SnapValue(parsed)));
        }
        if (static_cast<int>(values.Count()) > m_maximumHandleCount) return false;
        const double oldPrimary = Value();
        m_values = values;
        m_disabledHandles.Resize(m_values.Count());
        for (LKT::usize i = 0; i < m_disabledHandles.Count(); ++i) m_disabledHandles[i] = 0.0f;
        m_range = m_values.Count() > 1;
        m_editable = m_editableRequested && !m_draggableTrack;
        SortHandles();
        m_activeHandle = m_values.IsEmpty() ? -1 : 0;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::SetDisabledHandles(const LKT::String& specification)
    {
        if (!CheckAccess()) return false;
        if (m_values.IsEmpty()) return true;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        m_disabledHandles.Resize(m_values.Count());
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
        {
            bool disabled = false;
            if (i < parts.Count())
            {
                const LKT::String token = LKT::StringUtil::Trim(parts[i]);
                disabled = LKT::StringUtil::EqualsIgnoreCase(token,L"True") || LKT::StringUtil::EqualsIgnoreCase(token,L"1") || LKT::StringUtil::EqualsIgnoreCase(token,L"Yes");
            }
            m_disabledHandles[i] = disabled ? 1.0f : 0.0f;
        }
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        InvalidateVisual();
        return true;
    }

    void Slider::SortHandles()
    {
        while (m_disabledHandles.Count() < m_values.Count()) m_disabledHandles.Add(0.0f);
        for (LKT::usize i = 0; i + 1 < m_values.Count(); ++i)
        {
            for (LKT::usize j = i + 1; j < m_values.Count(); ++j)
            {
                if (m_values[j] < m_values[i])
                {
                    const float value = m_values[i]; m_values[i] = m_values[j]; m_values[j] = value;
                    const float disabled = m_disabledHandles[i]; m_disabledHandles[i] = m_disabledHandles[j]; m_disabledHandles[j] = disabled;
                }
            }
        }
    }

    void Slider::NotifyValuesChanged(double oldPrimary)
    {
        const double primary = Value();
        NotifyPropertyChanged(L"Value");
        NotifyPropertyChanged(L"Values");
        if (m_changed && oldPrimary != primary) m_changed(*this, oldPrimary, primary, m_context);
        if (m_valuesChanged) m_valuesChanged(*this, m_activeHandle, m_valuesContext);
    }

    void Slider::NotifyChangeComplete()
    {
        if (m_changeComplete) m_changeComplete(*this, m_activeHandle, m_changeCompleteContext);
    }

    double Slider::SnapValue(double value) const noexcept
    {
        double next = LKT::Clamp(value, m_minimum, m_maximum);
        if (m_stepToMarksOnly && !m_markValues.IsEmpty())
        {
            double best = m_minimum;
            double bestDistance = next >= m_minimum ? next - m_minimum : m_minimum - next;
            const double maxDistance = next >= m_maximum ? next - m_maximum : m_maximum - next;
            if (maxDistance < bestDistance) { best = m_maximum; bestDistance = maxDistance; }
            for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
            {
                const double mark = m_markValues[i];
                const double distance = next >= mark ? next - mark : mark - next;
                if (distance < bestDistance) { best = mark; bestDistance = distance; }
            }
            return best;
        }
        if (m_step > 0.0)
        {
            const double scaled = (next - m_minimum) / m_step;
            const long steps = static_cast<long>(scaled + 0.5);
            next = m_minimum + static_cast<double>(steps) * m_step;
        }
        return LKT::Clamp(next, m_minimum, m_maximum);
    }

    Rect Slider::RailRect() const noexcept
    {
        const Rect b = Bounds();
        if (m_orientation == Orientation::Horizontal)
            return { b.x + 10.0f, b.y + b.height * 0.5f - 2.0f, LKT::Max(1.0f, b.width - 20.0f), 4.0f };
        return { b.x + b.width * 0.5f - 2.0f, b.y + 10.0f, 4.0f, LKT::Max(1.0f, b.height - 20.0f) };
    }

    Point Slider::PointForValue(double value) const noexcept
    {
        const Rect rail = RailRect();
        const double span = m_maximum - m_minimum;
        double ratio = span <= 0.0 ? 0.0 : (LKT::Clamp(value, m_minimum, m_maximum) - m_minimum) / span;
        if (m_reverse) ratio = 1.0 - ratio;
        if (m_orientation == Orientation::Horizontal)
            return { rail.x + rail.width * static_cast<float>(ratio), rail.y + rail.height * 0.5f };
        return { rail.x + rail.width * 0.5f, rail.y + rail.height * static_cast<float>(1.0 - ratio) };
    }

    double Slider::ValueFromPoint(Point point) const noexcept
    {
        const Rect rail = RailRect();
        double ratio = 0.0;
        if (m_orientation == Orientation::Horizontal)
            ratio = (point.x - rail.x) / LKT::Max(1.0f, rail.width);
        else
            ratio = 1.0 - (point.y - rail.y) / LKT::Max(1.0f, rail.height);
        ratio = LKT::Clamp(ratio, 0.0, 1.0);
        if (m_reverse) ratio = 1.0 - ratio;
        return SnapValue(m_minimum + (m_maximum - m_minimum) * ratio);
    }

    int Slider::HandleAt(Point point, bool includeDisabled) const noexcept
    {
        int best = -1;
        float bestDistance = 1000000.0f;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (!includeDisabled && HandleDisabled(i)) continue;
            const Point p = PointForValue(m_values[static_cast<LKT::usize>(i)]);
            const float dx = point.x - p.x;
            const float dy = point.y - p.y;
            const float distance = dx * dx + dy * dy;
            if (distance <= 14.0f * 14.0f && distance < bestDistance) { best = i; bestDistance = distance; }
        }
        return best;
    }

    int Slider::NearestHandle(double value, bool includeDisabled) const noexcept
    {
        int best = -1;
        double bestDistance = 1.0e100;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (!includeDisabled && HandleDisabled(i)) continue;
            const double v = m_values[static_cast<LKT::usize>(i)];
            const double distance = value >= v ? value - v : v - value;
            if (distance < bestDistance) { best = i; bestDistance = distance; }
        }
        return best;
    }

    bool Slider::IsPointOnActiveTrack(Point point) const noexcept
    {
        if (!m_range || m_values.Count() < 2) return false;
        const Point first = PointForValue(m_values[0]);
        const Point last = PointForValue(m_values[m_values.Count()-1]);
        if (m_orientation == Orientation::Horizontal)
        {
            const float left = LKT::Min(first.x,last.x), right = LKT::Max(first.x,last.x);
            return point.x >= left && point.x <= right && point.y >= first.y - 10.0f && point.y <= first.y + 10.0f;
        }
        const float top = LKT::Min(first.y,last.y), bottom = LKT::Max(first.y,last.y);
        return point.y >= top && point.y <= bottom && point.x >= first.x - 10.0f && point.x <= first.x + 10.0f;
    }

    void Slider::BeginHandleDrag(int index, Point point)
    {
        if (index < 0 || HandleDisabled(index)) return;
        m_activeHandle = index;
        m_dragMode = DragMode::Handle;
        m_dragStart = point;
        m_dragStartValue = HandleValue(index);
    }

    void Slider::BeginTrackDrag(Point point)
    {
        if (!m_draggableTrack || AnyHandleDisabled() || m_values.Count() < 2) return;
        m_dragMode = DragMode::Track;
        m_dragStart = point;
        m_dragStartValue = ValueFromPoint(point);
        m_dragStartValues = m_values;
    }

    void Slider::MoveTrack(Point point)
    {
        if (m_dragMode != DragMode::Track || m_dragStartValues.IsEmpty()) return;
        double delta = ValueFromPoint(point) - m_dragStartValue;
        const double low = m_dragStartValues[0];
        const double high = m_dragStartValues[m_dragStartValues.Count()-1];
        if (low + delta < m_minimum) delta = m_minimum - low;
        if (high + delta > m_maximum) delta = m_maximum - high;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count() && i < m_dragStartValues.Count(); ++i)
            m_values[i] = static_cast<float>(LKT::Clamp(static_cast<double>(m_dragStartValues[i]) + delta, m_minimum, m_maximum));
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_enabled) { args.handled = true; return; }
        Focus();
        EnsurePrimaryHandle();
        const int direct = HandleAt(args.position, true);
        if (direct >= 0)
        {
            m_activeHandle = direct;
            if (!HandleDisabled(direct)) BeginHandleDrag(direct, args.position);
            args.handled = true; InvalidateVisual(); return;
        }
        // A disabled handle is a hard movement boundary. Do not translate the
        // whole active track through it; individual enabled handles can still move.
        if (m_draggableTrack && !AnyHandleDisabled() && IsPointOnActiveTrack(args.position))
        {
            BeginTrackDrag(args.position);
            args.handled = true; InvalidateVisual(); return;
        }
        const double value = ValueFromPoint(args.position);
        if (IsEditableActive() && static_cast<int>(m_values.Count()) < m_maximumHandleCount)
        {
            AddHandle(value, false);
            BeginHandleDrag(m_activeHandle, args.position);
            args.handled = true; return;
        }
        const int nearest = NearestHandle(value, false);
        if (nearest >= 0)
        {
            BeginHandleDrag(nearest, args.position);
            SetHandleValue(nearest, value);
        }
        args.handled = true;
    }

    void Slider::OnMouseMove(MouseEventArgs& args)
    {
        if (!m_enabled) return;
        const int hover = HandleAt(args.position, true);
        if (hover != m_hoverHandle) { m_hoverHandle = hover; InvalidateVisual(); }
        if (!args.leftButtonDown || m_dragMode == DragMode::None) return;
        if (m_dragMode == DragMode::Handle && m_activeHandle >= 0)
            SetHandleValue(m_activeHandle, ValueFromPoint(args.position));
        else if (m_dragMode == DragMode::Track)
            MoveTrack(args.position);
        args.handled = true;
    }

    void Slider::OnMouseLeave(MouseEventArgs&)
    {
        if (m_hoverHandle != -1) { m_hoverHandle = -1; InvalidateVisual(); }
    }

    void Slider::OnMouseUp(MouseEventArgs& args)
    {
        if (!m_enabled) { m_dragMode = DragMode::None; return; }
        if (m_dragMode == DragMode::None) return;
        if (m_dragMode == DragMode::Handle && IsEditableActive() && m_activeHandle >= 0)
        {
            const Rect rail = RailRect();
            bool remove = false;
            if (m_orientation == Orientation::Horizontal)
                remove = args.position.y < rail.y - 28.0f || args.position.y > rail.y + rail.height + 28.0f;
            else
                remove = args.position.x < rail.x - 28.0f || args.position.x > rail.x + rail.width + 28.0f;
            if (remove) RemoveHandle(m_activeHandle);
        }
        m_dragMode = DragMode::None;
        NotifyChangeComplete();
        args.handled = true;
        InvalidateVisual();
    }

    void Slider::OnKeyDown(KeyEventArgs& args)
    {
        if (!m_enabled || !m_keyboardEnabled) return;
        EnsurePrimaryHandle();
        if (m_activeHandle < 0 || m_activeHandle >= static_cast<int>(m_values.Count())) m_activeHandle = 0;
        if (HandleDisabled(m_activeHandle)) return;
        const double ordinaryStep = m_step > 0.0 ? m_step : 1.0;
        bool handled = false;
        const bool backwardKey = args.virtualKey == VK_LEFT || args.virtualKey == VK_DOWN;
        const bool forwardKey = args.virtualKey == VK_RIGHT || args.virtualKey == VK_UP;
        if (backwardKey || forwardKey)
        {
            bool increase = forwardKey;
            if (m_reverse) increase = !increase;
            const double current = HandleValue(m_activeHandle);
            double target = current;
            if (m_stepToMarksOnly)
            {
                bool found = false;
                const double boundary = increase ? m_maximum : m_minimum;
                if ((increase && boundary > current) || (!increase && boundary < current))
                { target = boundary; found = true; }
                for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
                {
                    const double mark = m_markValues[i];
                    if (increase && mark > current && (!found || mark < target)) { target = mark; found = true; }
                    else if (!increase && mark < current && (!found || mark > target)) { target = mark; found = true; }
                }
                if (found) SetHandleValue(m_activeHandle, target);
            }
            else SetHandleValue(m_activeHandle, current + (increase ? ordinaryStep : -ordinaryStep));
            handled = true;
        }
        else if (args.virtualKey == VK_HOME) { SetHandleValue(m_activeHandle, m_minimum); handled = true; }
        else if (args.virtualKey == VK_END) { SetHandleValue(m_activeHandle, m_maximum); handled = true; }
        else if ((args.virtualKey == VK_DELETE || args.virtualKey == VK_BACK) && IsEditableActive())
        { handled = RemoveHandle(m_activeHandle); }
        else if (args.virtualKey == VK_TAB && m_values.Count() > 1)
        {
            int next = m_activeHandle;
            for (int step = 0; step < static_cast<int>(m_values.Count()); ++step)
            {
                next = args.shift ? (next <= 0 ? static_cast<int>(m_values.Count()) - 1 : next - 1) : (next + 1) % static_cast<int>(m_values.Count());
                if (!HandleDisabled(next)) { m_activeHandle = next; handled = true; InvalidateVisual(); break; }
            }
        }
        if (handled) { NotifyChangeComplete(); args.handled = true; }
    }

    Size Slider::MeasureOverride(const Size& availableSize)
    {
        return m_orientation == Orientation::Horizontal
            ? Size{ LKT::Min(availableSize.width, 220.0f), LKT::Min(availableSize.height, m_markValues.IsEmpty() ? 32.0f : 54.0f) }
            : Size{ LKT::Min(availableSize.width, m_markValues.IsEmpty() ? 32.0f : 72.0f), LKT::Min(availableSize.height, 220.0f) };
    }

    void Slider::FormatTooltip(int handleIndex, LKT::String& text)
    {
        text.Clear();
        if (handleIndex < 0 || handleIndex >= static_cast<int>(m_values.Count())) return;
        if (m_tooltipFormatter)
        {
            m_tooltipFormatter(*this, handleIndex, HandleValue(handleIndex), text, m_tooltipContext);
            return;
        }
        wchar_t buffer[64]{};
        swprintf_s(buffer, 64, L"%.8g", HandleValue(handleIndex));
        text = buffer;
    }

    void Slider::DrawTooltip(RenderContext& context, int handleIndex, const Point& point, const Color& background, const Color& textColor)
    {
        LKT::String text;
        FormatTooltip(handleIndex, text);
        if (text.IsEmpty()) return;
        const float width = LKT::Max(40.0f, 14.0f + static_cast<float>(text.Length()) * 7.6f);
        const float height = 28.0f;
        Rect bubble{};
        const bool right = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"Right");
        const bool rightTop = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"RightTop");
        const bool rightBottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"RightBottom");
        const bool left = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"Left");
        const bool leftTop = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"LeftTop");
        const bool leftBottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"LeftBottom");
        const bool bottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"Bottom");
        const bool bottomLeft = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"BottomLeft");
        const bool bottomRight = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"BottomRight");
        const bool topLeft = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"TopLeft");
        const bool topRight = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement,L"TopRight");
        if (right || rightTop || rightBottom)
        {
            float y = point.y - height * 0.5f;
            if (rightTop) y = point.y - height + 7.0f;
            else if (rightBottom) y = point.y - 7.0f;
            bubble = { point.x + 14.0f, y, width, height };
        }
        else if (left || leftTop || leftBottom)
        {
            float y = point.y - height * 0.5f;
            if (leftTop) y = point.y - height + 7.0f;
            else if (leftBottom) y = point.y - 7.0f;
            bubble = { point.x - width - 14.0f, y, width, height };
        }
        else if (bottom || bottomLeft || bottomRight)
        {
            float x = point.x - width * 0.5f;
            if (bottomLeft) x = point.x - width + 7.0f;
            else if (bottomRight) x = point.x - 7.0f;
            bubble = { x, point.y + 14.0f, width, height };
        }
        else
        {
            float x = point.x - width * 0.5f;
            if (topLeft) x = point.x - width + 7.0f;
            else if (topRight) x = point.x - 7.0f;
            bubble = { x, point.y - height - 14.0f, width, height };
        }
        if (m_tooltipAutoAdjustOverflow && OwningWindow() && OwningWindow()->Handle())
        {
            RECT nativeClient{};
            if (::GetClientRect(OwningWindow()->Handle(), &nativeClient))
            {
                const float scale = LKT::Max(0.01f, OwningWindow()->DpiScale());
                const float clientWidth = static_cast<float>(nativeClient.right - nativeClient.left) / scale;
                const float clientHeight = static_cast<float>(nativeClient.bottom - nativeClient.top) / scale;
                if (bubble.x < 2.0f) bubble.x = 2.0f;
                if (bubble.y < 2.0f) bubble.y = 2.0f;
                if (bubble.x + bubble.width > clientWidth - 2.0f) bubble.x = LKT::Max(2.0f, clientWidth - bubble.width - 2.0f);
                if (bubble.y + bubble.height > clientHeight - 2.0f) bubble.y = LKT::Max(2.0f, clientHeight - bubble.height - 2.0f);
            }
        }
        context.FillRoundedRectangle(bubble, 6.0f, background);
        context.DrawText(text, bubble, 12.0f, textColor, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void Slider::OnRender(RenderContext& context)
    {
        const Rect rail = RailRect();
        const Color railColor = ResolveThemeColor(ThemeColorRole::Border,Color::FromRgb(71,85,105));
        const Color activeColor = m_foregroundExplicit ? m_foreground : ResolveThemeColor(ThemeColorRole::Accent,Color::FromRgb(124,58,237));
        const Color surfaceColor = ResolveThemeColor(ThemeColorRole::Surface,Color::White());
        const Color hoverColor = ResolveThemeColor(ThemeColorRole::SurfaceHover,Color::FromRgb(30,41,59));
        Color mutedColor = ResolveThemeColor(ThemeColorRole::MutedText,Color::FromRgb(148,163,184));
        Color textColor = ResolveThemeColor(ThemeColorRole::Text,Color::White());
        Color effectiveRail = railColor;
        Color effectiveActive = activeColor;
        Color effectiveSurface = surfaceColor;
        if (!m_enabled)
        {
            effectiveRail.a *= 0.55f;
            effectiveActive.a *= 0.42f;
            effectiveSurface.a *= 0.72f;
            mutedColor.a *= 0.62f;
            textColor.a *= 0.55f;
        }
        if (m_backBrush) context.FillRoundedRectangle(rail,2.0f,*m_backBrush); else context.FillRoundedRectangle(rail,2.0f,effectiveRail);

        if (m_dots && !m_stepToMarksOnly && m_step > 0.0 && m_maximum > m_minimum)
        {
            const int count = static_cast<int>((m_maximum - m_minimum) / m_step + 0.5);
            if (count <= 1000)
            {
                for (int i = 0; i <= count; ++i)
                {
                    const Point p = PointForValue(m_minimum + static_cast<double>(i) * m_step);
                    context.FillRoundedRectangle({p.x-3.0f,p.y-3.0f,6.0f,6.0f},3.0f,effectiveSurface);
                    context.DrawRoundedRectangle({p.x-3.0f,p.y-3.0f,6.0f,6.0f},3.0f,effectiveRail,1.0f);
                }
            }
        }

        if (!m_values.IsEmpty() && m_included)
        {
            Point start = PointForValue(m_range && m_values.Count() > 1 ? m_values[0] : m_minimum);
            Point end = PointForValue(m_range && m_values.Count() > 1 ? m_values[m_values.Count()-1] : m_values[0]);
            if (m_orientation == Orientation::Horizontal)
            {
                const float x = LKT::Min(start.x,end.x);
                context.FillRoundedRectangle({x,rail.y,LKT::Max(0.0f,(start.x>end.x?start.x-end.x:end.x-start.x)),rail.height},2.0f,effectiveActive);
            }
            else
            {
                const float y = LKT::Min(start.y,end.y);
                context.FillRoundedRectangle({rail.x,y,rail.width,LKT::Max(0.0f,(start.y>end.y?start.y-end.y:end.y-start.y))},2.0f,effectiveActive);
            }
        }

        for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
        {
            const double markValue = m_markValues[i];
            const Point p = PointForValue(markValue);
            bool active = false;
            if (m_included && !m_values.IsEmpty())
            {
                if (m_range && m_values.Count() > 1) active = markValue >= m_values[0] && markValue <= m_values[m_values.Count()-1];
                else active = markValue >= m_minimum && markValue <= m_values[0];
            }
            const Color dotColor = active ? effectiveActive : effectiveRail;
            context.FillRoundedRectangle({p.x-4.0f,p.y-4.0f,8.0f,8.0f},4.0f,effectiveSurface);
            context.DrawRoundedRectangle({p.x-4.0f,p.y-4.0f,8.0f,8.0f},4.0f,dotColor,1.5f);
            if (i < m_markLabels.Count() && !m_markLabels[i].IsEmpty())
            {
                if (m_orientation == Orientation::Horizontal)
                    context.DrawText(m_markLabels[i],{p.x-42.0f,p.y+10.0f,84.0f,24.0f},11.0f,mutedColor,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                else
                    context.DrawText(m_markLabels[i],{p.x+12.0f,p.y-12.0f,70.0f,24.0f},11.0f,mutedColor,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }

        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            const Point p = PointForValue(m_values[static_cast<LKT::usize>(i)]);
            const bool disabled = HandleDisabled(i);
            const bool hot = i == m_hoverHandle || (IsFocused() && i == m_activeHandle) || (m_dragMode == DragMode::Handle && i == m_activeHandle);
            const float size = hot ? 12.0f : 10.0f;
            const Rect handle{p.x-size*0.5f,p.y-size*0.5f,size,size};
            const Color outline = disabled ? mutedColor : effectiveActive;
            context.FillRoundedRectangle(handle,size*0.5f,effectiveSurface);
            context.DrawRoundedRectangle(handle,size*0.5f,outline,hot?2.5f:2.0f);
            if (hot && !disabled)
            {
                Color halo = effectiveActive; halo.a *= 0.18f;
                context.DrawRoundedRectangle({handle.x-4.0f,handle.y-4.0f,handle.width+8.0f,handle.height+8.0f},(size+8.0f)*0.5f,halo,4.0f);
            }
        }

        int tooltipHandle = -1;
        if (!m_enabled) return;
        if (m_tooltipMode == SliderTooltipMode::Always) tooltipHandle = m_activeHandle >= 0 ? m_activeHandle : (m_values.IsEmpty() ? -1 : 0);
        else if (m_tooltipMode == SliderTooltipMode::Auto) tooltipHandle = m_dragMode != DragMode::None ? m_activeHandle : m_hoverHandle;
        if (tooltipHandle >= 0 && tooltipHandle < static_cast<int>(m_values.Count()))
            DrawTooltip(context, tooltipHandle, PointForValue(m_values[static_cast<LKT::usize>(tooltipHandle)]), hoverColor, textColor);
    }

    ProgressBar::ProgressBar(){SetCornerRadius(6.0f);}
    void ProgressBar::SetMinimum(double v) noexcept{if(!CheckAccess())return;m_minimum=v;if(m_maximum<m_minimum)m_maximum=m_minimum;SetValue(m_value);}
    void ProgressBar::SetMaximum(double v) noexcept{if(!CheckAccess())return;m_maximum=v<m_minimum?m_minimum:v;SetValue(m_value);}
    void ProgressBar::SetValue(double v) noexcept{if(!CheckAccess())return;m_value=v<m_minimum?m_minimum:(v>m_maximum?m_maximum:v);NotifyPropertyChanged(L"Value");InvalidateVisual();}
    Size ProgressBar::MeasureOverride(const Size& a){return{LKT::Min(a.width,260.0f),LKT::Min(a.height,24.0f)};}
    void ProgressBar::OnRender(RenderContext& c)
    {
        const Color trackColor=ResolveThemeColor(ThemeColorRole::SurfaceHover,Color::FromRgb(30,41,59));
        const Color activeColor=m_foregroundExplicit?m_foreground:ResolveThemeColor(ThemeColorRole::Accent,Color::FromRgb(124,58,237));
        if(m_backBrush)c.FillRoundedRectangle(Bounds(),m_cornerRadius,*m_backBrush);
        else c.FillRoundedRectangle(Bounds(),m_cornerRadius,trackColor);
        const double span=m_maximum-m_minimum;
        const float ratio=span<=0.0?0.0f:(float)((m_value-m_minimum)/span);
        Rect fill=Bounds();fill.width*=ratio;
        if(fill.width>0.0f)c.FillRoundedRectangle(fill,m_cornerRadius,activeColor);
        if(m_showValue)
        {
            wchar_t text[32]{};swprintf_s(text,32,L"%.0f%%",ratio*100.0f);
            c.DrawText(LKT::String(text),Bounds(),12.0f,ResolveThemeColor(ThemeColorRole::Text,Color::White()),DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    Size GroupBox::MeasureOverride(const Size& a)
    {
        Size d{120.0f,m_headerFontSize+28.0f}; for(LKT::usize i=0;i<ChildCount();++i){UIElement* child=ChildAt(i);if(!child)continue;child->Measure({LKT::Max(0.0f,a.width-24.0f),LKT::Max(0.0f,a.height-m_headerFontSize-30.0f)});d.width=LKT::Max(d.width,child->DesiredSize().width+24.0f);d.height=LKT::Max(d.height,child->DesiredSize().height+m_headerFontSize+30.0f);}return{LKT::Min(a.width,d.width),LKT::Min(a.height,d.height)};
    }
    void GroupBox::ArrangeOverride(const Size&){Rect r=Bounds();r.x+=12.0f;r.y+=m_headerFontSize+14.0f;r.width=LKT::Max(0.0f,r.width-24.0f);r.height=LKT::Max(0.0f,r.height-m_headerFontSize-26.0f);for(LKT::usize i=0;i<ChildCount();++i){UIElement* child=ChildAt(i);if(child)child->Arrange(r);}}
    void GroupBox::OnRender(RenderContext& c)
    {
        Rect frame = Bounds();
        frame.y += m_headerFontSize * 0.5f;
        frame.height -= m_headerFontSize * 0.5f;
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));

        // The title interrupts the top border. Draw the same rounded frame through
        // three non-overlapping clip regions instead of drawing a line behind text.
        const float headerLeft = Bounds().x + 14.0f;
        const float maxHeaderWidth = LKT::Max(0.0f, Bounds().width - 28.0f);
        const Size measured = c.MeasureText(m_header, m_headerFontSize, maxHeaderWidth, m_headerFontSize + 10.0f, false);
        const float textWidth = LKT::Min(maxHeaderWidth, measured.width);
        const float gapLeft = LKT::Max(frame.x + 8.0f, headerLeft - 5.0f);
        const float gapRight = LKT::Min(frame.x + frame.width - 8.0f, headerLeft + textWidth + 5.0f);

        if (!m_header.IsEmpty() && gapRight > gapLeft)
        {
            Rect leftClip{ frame.x - 2.0f, frame.y - 2.0f,
                LKT::Max(0.0f, gapLeft - frame.x + 2.0f), frame.height + 4.0f };
            c.PushClip(leftClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();

            Rect rightClip{ gapRight, frame.y - 2.0f,
                LKT::Max(0.0f, frame.x + frame.width - gapRight + 2.0f), frame.height + 4.0f };
            c.PushClip(rightClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();

            // Restore the center part of the side/bottom frame while keeping the
            // top-border row excluded from the title gap.
            Rect lowerClip{ gapLeft, frame.y + 1.5f, gapRight - gapLeft,
                LKT::Max(0.0f, frame.height + 0.5f) };
            c.PushClip(lowerClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();
        }
        else
        {
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
        }

        // DirectWrite's glyph box sits slightly lower than the geometric top edge.
        // Lift the title a little so its visual center aligns with the interrupted
        // top border instead of looking sunken inside the GroupBox.
        const float headerOffsetY = -2.0f;
        Rect header{ headerLeft, Bounds().y + headerOffsetY, maxHeaderWidth, m_headerFontSize + 10.0f };
        c.DrawText(m_header, header, m_headerFontSize, ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226,232,240)),
            DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i)) child->Render(c);
        }
    }

    void TabItem::SetHeaderMenu(const LKT::String& value)
    {
        if (!CheckAccess()) return;
        m_headerMenuItems.Clear();
        const LKT::StringArray parts=LKT::StringUtil::Split(value,L'|');
        for(LKT::usize i=0;i<parts.Count();++i){LKT::String item=LKT::StringUtil::Trim(parts[i]);if(!item.IsEmpty())m_headerMenuItems.Add(item);}
        InvalidateLayout(); InvalidateVisual();
    }

    TabHeaderAppearance TabControl::ResolveHeaderAppearance(int index) const noexcept
    {
        TabHeaderAppearance result = m_headerAppearance;
        const TabItem* item = index >= 0 && index < static_cast<int>(ChildCount())
            ? dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index))) : nullptr;
        if (!item) return result;
        const TabHeaderAppearance& own = item->HeaderAppearance();
        if (own.hasHoverBack) { result.hoverBack = own.hoverBack; result.hasHoverBack = true; }
        if (own.hasHoverText) { result.hoverText = own.hoverText; result.hasHoverText = true; }
        if (own.hasHoverBorder) { result.hoverBorder = own.hoverBorder; result.hasHoverBorder = true; }
        if (own.hasPressedBack) { result.pressedBack = own.pressedBack; result.hasPressedBack = true; }
        if (own.hasPressedText) { result.pressedText = own.pressedText; result.hasPressedText = true; }
        if (own.hasPressedBorder) { result.pressedBorder = own.pressedBorder; result.hasPressedBorder = true; }
        return result;
    }

    float TabControl::HeaderBackAlpha() const noexcept
    {
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(BackBrush()))
            return solid->GetColor().a;
        if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(BackBrush()))
            return LKT::Max(gradient->StartColor().a, gradient->EndColor().a);
        return 1.0f;
    }

    void TabControl::PaintHeaderBack(RenderContext& c, const Rect& rect, int index,
        bool selected, bool hot, bool pressed, bool auxiliary) const
    {
        if (rect.width <= 0.0f || rect.height <= 0.0f) return;
        const TabHeaderAppearance appearance = ResolveHeaderAppearance(index);
        const bool state = hot || pressed;
        const bool explicitState = pressed ? appearance.hasPressedBack : appearance.hasHoverBack;
        Color color = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15,23,42));
        if (m_type != TabType::Card) color = Color::Transparent();
        else if (!selected || auxiliary) color = ResolveThemeColor(ThemeColorRole::SurfaceHover, color);
        Color stateColor = ResolveThemeColor(pressed ? ThemeColorRole::Selection : ThemeColorRole::SurfaceHover, color);
        if (!BackBrush() && m_type == TabType::Line && !explicitState)
            stateColor.a = pressed ? 0.72f : 0.50f;
        if (explicitState) stateColor = pressed ? appearance.pressedBack : appearance.hoverBack;

        // Paint each header region exactly once. In particular, never lay a second
        // semitransparent Back over the same Tab Back. Gradient coordinates remain
        // relative to the entire TabControl rather than restarting in each button.
        const Brush* brush = BackBrush();
        c.PushClip(rect);
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(brush))
        {
            color = solid->GetColor();
            if (state)
            {
                const float alpha = color.a;
                color = stateColor;
                color.a = LKT::Min(alpha, explicitState ? stateColor.a : alpha);
            }
            c.FillRectangle(rect, color);
        }
        else if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(brush))
        {
            Color start = gradient->StartColor();
            Color end = gradient->EndColor();
            if (state)
            {
                const float t = explicitState ? 1.0f : (pressed ? 0.44f : 0.26f);
                start.r += (stateColor.r-start.r)*t; start.g += (stateColor.g-start.g)*t; start.b += (stateColor.b-start.b)*t;
                end.r += (stateColor.r-end.r)*t; end.g += (stateColor.g-end.g)*t; end.b += (stateColor.b-end.b)*t;
                if (explicitState) { start.a=LKT::Min(start.a,stateColor.a); end.a=LKT::Min(end.a,stateColor.a); }
            }
            LinearGradientBrush tinted(start, end, gradient->StartPoint(), gradient->EndPoint());
            c.FillRectangle(Bounds(), tinted);
        }
        else if (brush)
        {
            // Unknown/custom brushes keep their original alpha/geometry; glyph and
            // border feedback is still available without guessing coverage/opacity.
            c.FillRectangle(Bounds(), *brush);
        }
        else
        {
            if (state) color = stateColor;
            if (color.a > 0.0f) c.FillRectangle(rect, color);
        }
        c.PopClip();
    }

    void TabControl::PaintHeaderGap(RenderContext& c, const Rect& area, const Rect& cut) const
    {
        const float left=LKT::Max(area.x,cut.x), top=LKT::Max(area.y,cut.y);
        const float right=LKT::Min(area.x+area.width,cut.x+cut.width), bottom=LKT::Min(area.y+area.height,cut.y+cut.height);
        if (right<=left || bottom<=top) { PaintHeaderBack(c,area,-1,false,false,false,true); return; }
        PaintHeaderBack(c,{area.x,area.y,area.width,top-area.y},-1,false,false,false,true);
        PaintHeaderBack(c,{area.x,bottom,area.width,area.y+area.height-bottom},-1,false,false,false,true);
        PaintHeaderBack(c,{area.x,top,left-area.x,bottom-top},-1,false,false,false,true);
        PaintHeaderBack(c,{right,top,area.x+area.width-right,bottom-top},-1,false,false,false,true);
    }

    Color TabControl::HeaderStateText(int index, bool selected, bool hot, bool pressed, bool enabled) const noexcept
    {
        const Color text=ResolveThemeColor(ThemeColorRole::Text,Color::White());
        const Color muted=ResolveThemeColor(ThemeColorRole::MutedText,text);
        if (!enabled) { Color disabled=muted; disabled.a*=0.38f; return disabled; }
        const TabHeaderAppearance a=ResolveHeaderAppearance(index);
        if (pressed) return a.hasPressedText ? a.pressedText : ResolveThemeColor(ThemeColorRole::Focus,text);
        if (hot) return a.hasHoverText ? a.hoverText : ResolveThemeColor(ThemeColorRole::AccentHover,text);
        return selected ? text : muted;
    }

    Color TabControl::HeaderStateBorder(int index, bool hot, bool pressed) const noexcept
    {
        const TabHeaderAppearance a=ResolveHeaderAppearance(index);
        Color color=ResolveThemeColor(ThemeColorRole::Border,Color::FromRgb(71,85,105));
        if (pressed) color=a.hasPressedBorder ? a.pressedBorder : ResolveThemeColor(ThemeColorRole::Focus,color);
        else if (hot) color=a.hasHoverBorder ? a.hoverBorder : ResolveThemeColor(ThemeColorRole::Accent,color);
        // A header Border is independent of Back alpha. Only the auxiliary
        // overflow/+ chrome keeps the legacy transparent-border contract.
        if (index < 0 && BackBrush()) color.a*=HeaderBackAlpha();
        return color;
    }

    bool TabControl::HeaderHitPressed(const TabHeaderHit& hit) const noexcept
    {
        return hit.part!=TabHeaderPart::None && m_pressedHeader==hit && m_hoverHeader==hit;
    }

    void TabControl::PaintHeaderButton(RenderContext& c, const Rect& rect, const wchar_t* icon,
        const TabHeaderHit& hit, bool enabled, bool selected, bool menuOpen) const
    {
        const bool hot=enabled && m_hoverHeader==hit;
        const bool pressed=enabled && (HeaderHitPressed(hit) || menuOpen);
        const bool auxiliary=hit.index<0;
        // Embedded icon buttons share their header Back. They add only their own
        // outline/glyph feedback, avoiding a second ARGB blend over the header.
        if (auxiliary) PaintHeaderBack(c,rect,-1,false,hot,pressed,true);
        Color fg=HeaderStateText(hit.index,selected,hot,pressed,enabled);
        const TabHeaderAppearance a=ResolveHeaderAppearance(hit.index);
        if (hit.part==TabHeaderPart::Close && (hot||pressed) && !(pressed?a.hasPressedText:a.hasHoverText))
            fg=ResolveThemeColor(ThemeColorRole::Danger,fg);
        if (hot || pressed)
        {
            const Rect borderRect{rect.x+1.0f,rect.y+1.0f,LKT::Max(0.0f,rect.width-2.0f),LKT::Max(0.0f,rect.height-2.0f)};
            c.DrawRoundedRectangle(borderRect,3.0f,HeaderStateBorder(hit.index,hot,pressed),pressed?1.5f:1.0f);
        }
        const float size=LKT::Min(16.0f,LKT::Min(rect.width,rect.height)-2.0f);
        if (size<=0.0f) return;
        const float offset=pressed?1.0f:0.0f;
        Icon::DrawNamed(c,icon,{rect.x+(rect.width-size)*0.5f+offset,rect.y+(rect.height-size)*0.5f+offset,size,size},fg);
    }

    Rect TabControl::HeaderIconRect(int index) const noexcept
    {
        const TabItem* item=index>=0&&index<static_cast<int>(ChildCount())?dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index))):nullptr;
        if (!item || item->IconName().IsEmpty()) return {};
        const Rect h=HeaderRect(index);
        const float size=LKT::Min(22.0f,LKT::Max(0.0f,h.height-8.0f));
        return {h.x+8.0f,h.y+(h.height-size)*0.5f,size,size};
    }

    TabHeaderHit TabControl::HeaderHitAt(Point point) const noexcept
    {
        if (!IsPointInsideVisualClip(point) || !HeaderStripRect().Contains(point)) return {};
        if (AddButtonRect().Contains(point)) return {TabHeaderPart::Add,-1};
        if (HeaderScrollBackwardRect().Contains(point)) return {TabHeaderPart::ScrollBackward,-1};
        if (HeaderScrollForwardRect().Contains(point)) return {TabHeaderPart::ScrollForward,-1};
        const int index=HeaderIndexAt(point);
        if (index<0) return {};
        const TabItem* item=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (item)
        {
            if (m_editable && item->Closable() && HeaderCloseRect(index).Contains(point)) return {TabHeaderPart::Close,index};
            if (item->HasHeaderMenu() && HeaderMenuButtonRect(index).Contains(point)) return {TabHeaderPart::Menu,index};
            if (HeaderIconRect(index).Contains(point)) return {TabHeaderPart::Icon,index};
        }
        return {TabHeaderPart::Header,index};
    }

    bool TabControl::HeaderHitEnabled(const TabHeaderHit& hit) const noexcept
    {
        if (hit.part==TabHeaderPart::None || hit.part==TabHeaderPart::Icon || hit.part==TabHeaderPart::MenuIcon) return false;
        if (hit.part==TabHeaderPart::Add) return m_editable&&m_showAddButton;
        if (hit.part==TabHeaderPart::ScrollBackward) return HeaderOverflow()&&AdjacentEnabledTabIndex(m_selectedIndex,-1)>=0;
        if (hit.part==TabHeaderPart::ScrollForward) return HeaderOverflow()&&AdjacentEnabledTabIndex(m_selectedIndex,1)>=0;
        if (hit.index<0||hit.index>=static_cast<int>(ChildCount())) return false;
        const TabItem* item=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(hit.index)));
        if (item&&!item->TabEnabled()) return false;
        if (hit.part==TabHeaderPart::Close) return m_editable&&item&&item->Closable();
        if (hit.part==TabHeaderPart::Menu) return item&&item->HasHeaderMenu();
        return true;
    }

    CursorKind TabControl::QueryCursor(Point point) const noexcept
    {
        return HeaderHitEnabled(HeaderHitAt(point)) ? CursorKind::Hand : CursorKind::Arrow;
    }

    bool TabControl::AcceptsPointerAction(Point point) const noexcept
    {
        const TabHeaderPart part = HeaderHitAt(point).part;
        return part != TabHeaderPart::Icon && part != TabHeaderPart::MenuIcon;
    }

    void TabControl::QueueHeaderPointerRefresh() noexcept
    {
        if (OwningWindow()) OwningWindow()->RequestPointerRefresh();
    }

    void TabControl::SetHeaderHover(const TabHeaderHit& requested)
    {
        const TabHeaderHit hit = (requested.part==TabHeaderPart::Icon || requested.part==TabHeaderPart::MenuIcon)
            ? TabHeaderHit{} : requested;
        if (hit==m_hoverHeader) return;
        const int old=m_hoverHeader.index;
        m_hoverHeader=hit;
        InvalidateVisual();
        // Notification is outside rendering/layout; callers may add/remove tabs.
        if (old!=hit.index && m_headerHoverChanged)
            m_headerHoverChanged(*this,old,hit.index,m_headerHoverContext);
    }

    void TabControl::OnMouseEnter(MouseEventArgs& args) { SetHeaderHover(HeaderHitAt(args.position)); }
    void TabControl::OnMouseMove(MouseEventArgs& args) { SetHeaderHover(HeaderHitAt(args.position)); }
    void TabControl::OnMouseLeave(MouseEventArgs&) { SetHeaderHover({}); }
    void TabControl::OnMouseCaptureLost()
    {
        m_pressedHeader={}; m_pressedHeaderItem=nullptr;
        InvalidateVisual(); QueueHeaderPointerRefresh();
    }
    void TabControl::OnOwnedPopupClosed()
    {
        m_openHeaderMenu=-1;
        OnMouseCaptureLost();
    }

    TabControl::TabControl()
    {
        // No explicit brush: Line is transparent; Card can resolve its theme Surface.
        SetFocusable(true);
        SetClipToBounds(true);
    }

    int TabControl::HeaderColumnCount() const noexcept
    {
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right) return 1;
        return LKT::Max(1, static_cast<int>(ChildCount()));
    }

    int TabControl::HeaderRowCount() const noexcept
    {
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
            return LKT::Max(1, static_cast<int>(ChildCount()));
        return 1;
    }

    float TabControl::HeaderAreaExtent() const noexcept
    {
        return (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
            ? m_headerMinWidth : m_headerHeight;
    }

    Rect TabControl::HeaderStripRect() const noexcept
    {
        Rect r = Bounds();
        if (m_placement == TabPlacement::Top) r.height = m_headerHeight;
        else if (m_placement == TabPlacement::Bottom)
        {
            r.y = Bounds().y + Bounds().height - m_headerHeight;
            r.height = m_headerHeight;
        }
        else if (m_placement == TabPlacement::Left) r.width = m_headerMinWidth;
        else
        {
            r.x = Bounds().x + Bounds().width - m_headerMinWidth;
            r.width = m_headerMinWidth;
        }
        return r;
    }

    Rect TabControl::HeaderRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(ChildCount())) return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const Rect viewport = HeaderViewportRect();
        if (side)
        {
            const float x = m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return { x, viewport.y + m_headerHeight * static_cast<float>(index) - m_headerScrollOffset,
                m_headerMinWidth, m_headerHeight };
        }
        const float total = HeaderContentLength();
        float startX = viewport.x;
        if (m_centered && total < viewport.width) startX += (viewport.width - total) * 0.5f;
        const float baseY = m_placement == TabPlacement::Bottom
            ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        const float extent=HeaderItemExtent(index);
        return { startX + HeaderItemStart(index) - m_headerScrollOffset, baseY, extent, m_headerHeight };
    }

    Rect TabControl::HeaderViewportRect() const noexcept
    {
        Rect r = Bounds();
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const float addReserved = (m_editable && m_showAddButton) ? 42.0f : 0.0f;
        const float rawVisible = side ? LKT::Max(0.0f, Bounds().height - addReserved) : LKT::Max(0.0f, Bounds().width - addReserved);
        const bool overflow = HeaderContentLength() > rawVisible + 0.5f;
        const float scrollReserved = overflow ? 64.0f : 0.0f;
        if (side)
        {
            r.x = m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            r.width = m_headerMinWidth;
            r.y += overflow ? 32.0f : 0.0f;
            r.height = LKT::Max(0.0f, Bounds().height - addReserved - scrollReserved);
        }
        else
        {
            r.y = m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
            r.height = m_headerHeight;
            r.x += overflow ? 32.0f : 0.0f;
            r.width = LKT::Max(0.0f, Bounds().width - addReserved - scrollReserved);
        }
        return r;
    }

    float TabControl::HeaderItemExtent(int index) const noexcept
    {
        const bool side=m_placement==TabPlacement::Left||m_placement==TabPlacement::Right;
        if(side)return m_headerHeight;
        if(m_fixedHeaderWidth>0.0f)return m_fixedHeaderWidth;
        TabItem* item=index>=0&&index<static_cast<int>(ChildCount())?dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index))):nullptr;
        if(item&&item->HeaderWidth()>0.0f)return item->HeaderWidth();
        const LKT::String label=item?item->Header():LKT::String(L"Tab");
        float text=0.0f;for(LKT::usize i=0;i<label.Length();++i)text+=(label[i]>=0x2E80?14.0f:7.8f);
        float extra=28.0f;if(item&&!item->IconName().IsEmpty())extra+=22.0f;if(m_editable&&item&&item->Closable())extra+=22.0f;if(item&&item->HasHeaderMenu())extra+=22.0f;
        return LKT::Max(m_headerMinWidth,text+extra);
    }
    float TabControl::HeaderItemStart(int index) const noexcept
    { float x=0.0f;for(int i=0;i<index;++i)x+=HeaderItemExtent(i);return x; }
    float TabControl::HeaderContentLength() const noexcept
    { float total=0.0f;for(int i=0;i<static_cast<int>(ChildCount());++i)total+=HeaderItemExtent(i);return total; }

    float TabControl::MaximumHeaderScroll() const noexcept
    {
        const Rect viewport = HeaderViewportRect();
        const float visible = (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right) ? viewport.height : viewport.width;
        return LKT::Max(0.0f, HeaderContentLength() - visible);
    }

    void TabControl::ClampHeaderScroll() noexcept
    {
        m_headerScrollOffset = LKT::Clamp(m_headerScrollOffset, 0.0f, MaximumHeaderScroll());
    }

    void TabControl::EnsureSelectedHeaderVisible() noexcept
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(ChildCount())) return;
        const Rect viewport = HeaderViewportRect();
        Rect header = HeaderRect(m_selectedIndex);
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
        {
            if (header.y < viewport.y) m_headerScrollOffset -= viewport.y - header.y;
            else if (header.y + header.height > viewport.y + viewport.height)
                m_headerScrollOffset += header.y + header.height - (viewport.y + viewport.height);
        }
        else
        {
            if (header.x < viewport.x) m_headerScrollOffset -= viewport.x - header.x;
            else if (header.x + header.width > viewport.x + viewport.width)
                m_headerScrollOffset += header.x + header.width - (viewport.x + viewport.width);
        }
        ClampHeaderScroll();
        QueueHeaderPointerRefresh();
    }

    bool TabControl::HeaderOverflow() const noexcept
    {
        return MaximumHeaderScroll() > 0.5f;
    }

    Rect TabControl::HeaderScrollBackwardRect() const noexcept
    {
        if (!HeaderOverflow()) return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        if (side)
        {
            const float x = m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return { x, Bounds().y, m_headerMinWidth, 32.0f };
        }
        const float y = m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        return { Bounds().x, y, 32.0f, m_headerHeight };
    }

    Rect TabControl::HeaderScrollForwardRect() const noexcept
    {
        if (!HeaderOverflow()) return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const float addReserved = (m_editable && m_showAddButton) ? 42.0f : 0.0f;
        if (side)
        {
            const float x = m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return { x, Bounds().y + Bounds().height - addReserved - 32.0f, m_headerMinWidth, 32.0f };
        }
        const float y = m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        return { Bounds().x + Bounds().width - addReserved - 32.0f, y, 32.0f, m_headerHeight };
    }

    int TabControl::AdjacentEnabledTabIndex(int from, int direction) const noexcept
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0 || direction == 0) return -1;
        const int step = direction < 0 ? -1 : 1;
        int index = from;
        if (index < 0 || index >= count) index = step > 0 ? -1 : count;
        for (index += step; index >= 0 && index < count; index += step)
        {
            TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
            if (!item || item->TabEnabled()) return index;
        }
        return -1;
    }

    int TabControl::PageEnabledTabIndex(int from, int direction) const noexcept
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0 || direction == 0) return -1;
        if (from < 0 || from >= count)
            from = direction > 0 ? 0 : count - 1;

        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const Rect viewport = HeaderViewportRect();
        const float visible = side ? viewport.height : viewport.width;
        if (visible <= 0.5f) return AdjacentEnabledTabIndex(from, direction);

        // A page jump is measured from the tab that was selected when the double
        // click began, not from the current viewport boundary. This guarantees a
        // real multi-tab jump even when the selected header was already near an edge.
        const float origin = HeaderItemStart(from);
        const float target = origin + (direction > 0 ? visible : -visible);
        const int step = direction < 0 ? -1 : 1;
        int fallback = -1;
        for (int index = from + step; index >= 0 && index < count; index += step)
        {
            TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
            if (item && !item->TabEnabled()) continue;
            fallback = index;
            const float start = HeaderItemStart(index);
            if (direction > 0)
            {
                if (start >= target - 0.5f) return index;
            }
            else if (start <= target + 0.5f)
                return index;
        }
        return fallback;
    }

    bool TabControl::MoveSelectedTab(int direction)
    {
        const int next = AdjacentEnabledTabIndex(m_selectedIndex, direction);
        if (next < 0) return false;
        SetSelectedIndex(next);
        return true;
    }

    bool TabControl::MoveSelectedTabPage(int from, int direction)
    {
        const int next = PageEnabledTabIndex(from, direction);
        if (next < 0) return false;
        SetSelectedIndex(next);
        return true;
    }

    void TabControl::ClearHeaderClickState() noexcept
    {
        m_lastHeaderStepDirection = 0;
        m_lastHeaderStepBaseIndex = -1;
        m_lastHeaderStepTick = 0;
    }

    Rect TabControl::HeaderCloseRect(int index) const noexcept
    {
        Rect h = HeaderRect(index);
        if (h.width <= 0.0f || h.height <= 0.0f) return {};
        const float size = LKT::Min(18.0f, LKT::Max(12.0f, h.height - 14.0f));
        return { h.x + h.width - size - 7.0f, h.y + (h.height - size) * 0.5f, size, size };
    }

    Rect TabControl::HeaderMenuButtonRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(ChildCount())) return {};
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->HasHeaderMenu()) return {};

        Rect h = HeaderRect(index);
        if (h.width <= 0.0f || h.height <= 0.0f) return {};
        const float size = LKT::Min(18.0f, LKT::Max(12.0f, h.height - 14.0f));
        float right = h.x + h.width - 7.0f;
        // When a closable tab also has a menu, keep the menu as the right-side
        // accessory immediately before the close button instead of overlapping it.
        if (m_editable && item->Closable())
        {
            const Rect close = HeaderCloseRect(index);
            right = close.x - 4.0f;
        }
        return { right - size, h.y + (h.height - size) * 0.5f, size, size };
    }

    void TabControl::OnHeaderMenuCommand(unsigned int commandId, void* context)
    {
        TabControl* self = static_cast<TabControl*>(context);
        if (!self || commandId == 0) return;
        const int tabIndex = self->m_openHeaderMenu;
        const int menuIndex = static_cast<int>(commandId - 1);
        if (tabIndex < 0 || tabIndex >= static_cast<int>(self->ChildCount())) return;
        TabItem* item = dynamic_cast<TabItem*>(self->ChildAt(static_cast<LKT::usize>(tabIndex)));
        if (!item || menuIndex < 0 || menuIndex >= static_cast<int>(item->HeaderMenuItems().Count())) return;
        // Copy data and clear the visual state before external code can remove tabs.
        const LKT::String label = item->HeaderMenuItems()[static_cast<LKT::usize>(menuIndex)];
        HeaderMenuInvokedHandler handler = self->m_headerMenuInvoked;
        void* handlerContext = self->m_headerMenuContext;
        self->m_openHeaderMenu = -1;
        self->InvalidateVisual();
        if (handler) handler(*self, tabIndex, menuIndex, label, handlerContext);
    }

    void TabControl::ShowHeaderMenu(int index)
    {
        if (!OwningWindow() || index < 0 || index >= static_cast<int>(ChildCount())) return;
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->HasHeaderMenu()) return;

        if (OwningWindow()->IsPopupOpenFor(this) && m_openHeaderMenu == index)
        {
            OwningWindow()->ClosePopup();
            m_openHeaderMenu = -1;
            InvalidateVisual();
            return;
        }

        PopupMenu menu;
        for (LKT::usize i = 0; i < item->HeaderMenuItems().Count(); ++i)
            menu.AddItem(static_cast<unsigned int>(i + 1), item->HeaderMenuItems()[i], true);

        const Rect header = HeaderRect(index);
        const Rect button = HeaderMenuButtonRect(index);
        const float popupWidth = 220.0f;
        const float popupHeight = 8.0f + 32.0f * static_cast<float>(item->HeaderMenuItems().Count());
        Point origin{};
        if (m_placement == TabPlacement::Top)
        {
            origin.x = LKT::Max(Bounds().x, button.x + button.width - popupWidth);
            origin.y = header.y + header.height + 4.0f;
        }
        else if (m_placement == TabPlacement::Bottom)
        {
            origin.x = LKT::Max(Bounds().x, button.x + button.width - popupWidth);
            origin.y = LKT::Max(Bounds().y, header.y - popupHeight - 4.0f);
        }
        else if (m_placement == TabPlacement::Left)
        {
            origin.x = header.x + header.width + 4.0f;
            origin.y = header.y;
        }
        else
        {
            origin.x = LKT::Max(Bounds().x, header.x - popupWidth - 4.0f);
            origin.y = header.y;
        }

        // Show closes the old popup synchronously and calls OnOwnedPopupClosed.
        // Publish the new index afterward, not before that callback clears it.
        m_openHeaderMenu = menu.Show(*OwningWindow(), origin, &TabControl::OnHeaderMenuCommand, this, this)
            ? index : -1;
        InvalidateVisual();
    }

    Rect TabControl::AddButtonRect() const noexcept
    {
        if (!m_editable || !m_showAddButton) return {};
        const float size = LKT::Min(30.0f, LKT::Max(24.0f, m_headerHeight - 8.0f));
        if (m_placement == TabPlacement::Left)
            return { Bounds().x + (m_headerMinWidth-size)*0.5f, Bounds().y + Bounds().height - size - 6.0f, size, size };
        if (m_placement == TabPlacement::Right)
            return { Bounds().x + Bounds().width - m_headerMinWidth + (m_headerMinWidth-size)*0.5f, Bounds().y + Bounds().height - size - 6.0f, size, size };
        const float y = m_placement == TabPlacement::Bottom
            ? Bounds().y + Bounds().height - m_headerHeight + (m_headerHeight-size)*0.5f
            : Bounds().y + (m_headerHeight-size)*0.5f;
        return { Bounds().x + Bounds().width - size - 6.0f, y, size, size };
    }

    Rect TabControl::ContentRect() const noexcept
    {
        Rect r = Bounds();
        const float extent = HeaderAreaExtent();
        if (m_placement == TabPlacement::Top) { r.y += extent; r.height = LKT::Max(0.0f, r.height - extent); }
        else if (m_placement == TabPlacement::Bottom) r.height = LKT::Max(0.0f, r.height - extent);
        else if (m_placement == TabPlacement::Left) { r.x += extent; r.width = LKT::Max(0.0f, r.width - extent); }
        else r.width = LKT::Max(0.0f, r.width - extent);
        return r;
    }

    Rect TabControl::IndicatorTargetRect(int index) const noexcept
    {
        Rect h = HeaderRect(index);
        if (m_type == TabType::Card) return {};
        const float line = 3.0f;
        if (m_placement == TabPlacement::Top) return { h.x + 10.0f, h.y + h.height - line, LKT::Max(4.0f,h.width-20.0f), line };
        if (m_placement == TabPlacement::Bottom) return { h.x + 10.0f, h.y, LKT::Max(4.0f,h.width-20.0f), line };
        if (m_placement == TabPlacement::Left) return { h.x + h.width - line, h.y + 8.0f, line, LKT::Max(4.0f,h.height-16.0f) };
        return { h.x, h.y + 8.0f, line, LKT::Max(4.0f,h.height-16.0f) };
    }

    void TabControl::SyncSelectionIndicator(bool animate)
    {
        if (ChildCount() == 0 || m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(ChildCount()))
        { m_selectionIndicatorValid = false; return; }
        if (m_type != TabType::Line)
        { m_selectionIndicatorValid = false; m_selectionAnimationUntil = 0; return; }
        const Rect target = IndicatorTargetRect(m_selectedIndex);
        if (target.width <= 0.0f || target.height <= 0.0f)
        { m_selectionIndicatorValid = false; m_selectionAnimationUntil = 0; return; }
        if (!m_selectionIndicatorValid || !animate || !OwningWindow())
        {
            m_selectionX=target.x;m_selectionY=target.y;m_selectionWidth=target.width;m_selectionHeight=target.height;
            m_selectionIndicatorValid=true;m_selectionAnimationUntil=0;InvalidateVisual();return;
        }
        m_selectionAnimationUntil=::GetTickCount64()+220;
        OwningWindow()->Animations().Begin(this,L"TabSelectionX",m_selectionX,target.x,190,EasingMode::EaseOut,false);
        OwningWindow()->Animations().Begin(this,L"TabSelectionY",m_selectionY,target.y,190,EasingMode::EaseOut,false);
        OwningWindow()->Animations().Begin(this,L"TabSelectionWidth",m_selectionWidth,target.width,190,EasingMode::EaseOut,false);
        OwningWindow()->Animations().Begin(this,L"TabSelectionHeight",m_selectionHeight,target.height,190,EasingMode::EaseOut,false);
    }

    TabItem* TabControl::AddTab(TabItem* item)
    {
        if (!item || !CheckAccess()) { delete item; return nullptr; }
        ClearHeaderClickState();
        if (!AddChild(item)) return nullptr;
        if (ChildCount() == 1) m_selectedIndex = 0;
        m_selectionIndicatorValid = false;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        InvalidateLayout();
        InvalidateVisual();
        SyncSelectionIndicator(false);
        return item;
    }

    TabItem* TabControl::AddTab(const LKT::String& header)
    {
        TabItem* item = new TabItem();
        if (!item) return nullptr;
        item->SetHeader(header);
        return AddTab(item);
    }

    bool TabControl::CloseTab(int index)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(ChildCount())) return false;
        ClearHeaderClickState();
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->Closable()) return false;
        if (m_closeRequested && !m_closeRequested(*this, index, m_closeContext)) return false;

        UIElement* focused = OwningWindow() ? OwningWindow()->FocusedElement() : nullptr;
        bool focusedInside = false;
        for (UIElement* current = focused; current; current = current->Parent())
            if (current == item) { focusedInside = true; break; }
        if (focusedInside && OwningWindow()) OwningWindow()->FocusElement(this);

        const int oldSelected = m_selectedIndex;
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this)) OwningWindow()->ClosePopup();
        m_openHeaderMenu = -1;
        m_pressedHeader = {}; m_pressedHeaderItem = nullptr;
        if (!RemoveChildAt(static_cast<LKT::usize>(index), true)) return false;
        if (ChildCount() == 0) m_selectedIndex = -1;
        else if (oldSelected > index) m_selectedIndex = oldSelected - 1;
        else if (oldSelected == index) m_selectedIndex = LKT::Min(index, static_cast<int>(ChildCount()) - 1);
        if (m_selectedIndex < 0 && ChildCount() > 0) m_selectedIndex = 0;
        m_selectionIndicatorValid = false;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        SyncSelectionIndicator(false);
        InvalidateLayout();
        InvalidateVisual();
        if (m_changed && oldSelected != m_selectedIndex) m_changed(*this, oldSelected, m_selectedIndex, m_context);
        return true;
    }

    void TabControl::SetSelectedIndex(int value)
    {
        if(!CheckAccess())return;
        if(ChildCount()==0)
        {
            m_selectedIndex=value<0?0:value;
            m_selectionIndicatorValid=false;
            return;
        }
        if(value<0)value=0;if(value>=static_cast<int>(ChildCount()))value=static_cast<int>(ChildCount())-1;
        TabItem* requested=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(value)));
        if(requested&&!requested->TabEnabled())return;
        if(value==m_selectedIndex){EnsureSelectedHeaderVisible();if(!m_selectionIndicatorValid)SyncSelectionIndicator(false);InvalidateVisual();return;}
        const int old=m_selectedIndex;UIElement* oldPage=old>=0&&old<static_cast<int>(ChildCount())?ChildAt(static_cast<LKT::usize>(old)):nullptr;
        UIElement* focused=OwningWindow()?OwningWindow()->FocusedElement():nullptr;bool focusWasInOldPage=false;
        for(UIElement* current=focused;current;current=current->Parent()){if(current==oldPage){focusWasInOldPage=true;break;}}
        m_selectedIndex=value;EnsureSelectedHeaderVisible();SyncSelectionIndicator(old>=0);InvalidateLayout();InvalidateVisual();NotifyPropertyChanged(L"SelectedIndex");
        if(focusWasInOldPage&&OwningWindow()){UIElement* newPage=ChildAt(static_cast<LKT::usize>(m_selectedIndex));LKT::PointerArray focusable;if(newPage)newPage->CollectFocusable(focusable);OwningWindow()->FocusElement(focusable.IsEmpty()?nullptr:static_cast<UIElement*>(focusable.At(0)));}
        if(m_changed)m_changed(*this,old,value,m_context);
    }

    int TabControl::HeaderIndexAt(Point p) const noexcept
    {
        if (!HeaderViewportRect().Contains(p)) return -1;
        for (int i=0;i<static_cast<int>(ChildCount());++i)
            if (HeaderRect(i).Contains(p)) return i;
        return -1;
    }

    UIElement* TabControl::HitTest(Point p)
    {
        if(!IsPointInsideVisualClip(p))return nullptr;
        if (AddButtonRect().Contains(p) || HeaderScrollBackwardRect().Contains(p) || HeaderScrollForwardRect().Contains(p)) return this;
        if(HeaderIndexAt(p)>=0)return this;
        const int selected=(m_selectedIndex>=0&&m_selectedIndex<static_cast<int>(ChildCount()))?m_selectedIndex:-1;
        if(selected>=0){UIElement* child=ChildAt(static_cast<LKT::usize>(selected));if(child){UIElement* hit=child->HitTest(p);if(hit)return hit;}}return this;
    }

    void TabControl::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);const int selected=(m_selectedIndex>=0&&m_selectedIndex<static_cast<int>(ChildCount()))?m_selectedIndex:-1;
        if(selected>=0){UIElement* child=ChildAt(static_cast<LKT::usize>(selected));if(child)child->CollectFocusable(elements);}
    }

    bool TabControl::ProcessAccessKey(wchar_t key)
    {
        if (FrameworkElement::ProcessAccessKey(key)) return true;
        const int selected = (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount())) ? m_selectedIndex : -1;
        if (selected < 0) return false;
        UIElement* child = ChildAt(static_cast<LKT::usize>(selected));
        return child ? child->ProcessAccessKey(key) : false;
    }

    void TabControl::OnMouseDown(MouseEventArgs& a)
    {
        const TabHeaderHit hit=HeaderHitAt(a.position);
        SetHeaderHover(hit);
        m_pressedHeader={}; m_pressedHeaderItem=nullptr;
        if (!HeaderHitEnabled(hit)) { a.handled=hit.part!=TabHeaderPart::None; return; }
        m_pressedHeader=hit;
        if (hit.index>=0) m_pressedHeaderItem=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(hit.index)));
        InvalidateVisual();
        a.handled=true;
        int direction=hit.part==TabHeaderPart::ScrollBackward?-1:(hit.part==TabHeaderPart::ScrollForward?1:0);
        if (direction)
        {
            m_lastHeaderStepDirection=direction;
            m_lastHeaderStepBaseIndex=m_selectedIndex;
            m_lastHeaderStepTick=::GetTickCount64();
            MoveSelectedTab(direction);
            return;
        }
        ClearHeaderClickState();
        if (hit.part==TabHeaderPart::Header) SetSelectedIndex(hit.index);
        // Destructive and popup actions commit on release over the same target.
        // Leaving the hit region or losing mouse capture cancels the action.
    }

    void TabControl::OnMouseUp(MouseEventArgs& a)
    {
        const TabHeaderHit pressed=m_pressedHeader;
        TabItem* identity=m_pressedHeaderItem;
        const TabHeaderHit hit=HeaderHitAt(a.position);
        m_pressedHeader={}; m_pressedHeaderItem=nullptr;
        SetHeaderHover(hit);
        InvalidateVisual();
        a.handled=pressed.part!=TabHeaderPart::None;
        if (hit!=pressed||!HeaderHitEnabled(hit)) return;
        if (hit.index>=0 && ChildAt(static_cast<LKT::usize>(hit.index))!=identity) return;
        if (hit.part==TabHeaderPart::Close) { CloseTab(hit.index); return; }
        if (hit.part==TabHeaderPart::Menu) { ShowHeaderMenu(hit.index); return; }
        if (hit.part==TabHeaderPart::Add)
        {
            TabItem* item=m_addRequested?m_addRequested(*this,m_addContext):nullptr;
            if (!item) { item=new TabItem(); if(item)item->SetHeader(L"New Tab"); }
            if (item && AddTab(item)) SetSelectedIndex(static_cast<int>(ChildCount())-1);
        }
    }

    void TabControl::OnMouseDoubleClick(MouseEventArgs& a)
    {
        const TabHeaderHit hit=HeaderHitAt(a.position);
        const int direction=hit.part==TabHeaderPart::ScrollBackward?-1:(hit.part==TabHeaderPart::ScrollForward?1:0);
        if (!direction) { OnMouseDown(a); return; }
        const unsigned long long now=::GetTickCount64();
        int baseIndex=m_selectedIndex;
        if (m_lastHeaderStepDirection==direction && m_lastHeaderStepBaseIndex>=0 &&
            now>=m_lastHeaderStepTick && now-m_lastHeaderStepTick<=static_cast<unsigned long long>(::GetDoubleClickTime())+50ULL)
            baseIndex=m_lastHeaderStepBaseIndex;
        ClearHeaderClickState();
        SetHeaderHover(hit); m_pressedHeader=hit; m_pressedHeaderItem=nullptr;
        // The first click already moved one tab. A double-click must finish one
        // viewport page away from the original index, never one step plus a page.
        MoveSelectedTabPage(baseIndex,direction);
        InvalidateVisual(); a.handled=true;
    }

    void TabControl::OnMouseWheel(MouseWheelEventArgs& a)
    {
        if (ChildCount() <= 1 || a.delta == 0 || !HeaderStripRect().Contains(a.position)) return;
        ClearHeaderClickState();
        const int magnitude = a.delta < 0 ? -a.delta : a.delta;
        int steps = magnitude / WHEEL_DELTA;
        if (steps < 1) steps = 1;
        const int direction = a.delta > 0 ? -1 : 1;
        for (int i = 0; i < steps; ++i)
            if (!MoveSelectedTab(direction)) break;
        a.handled = true;
    }

    void TabControl::OnKeyDown(KeyEventArgs& a)
    {
        const int count=static_cast<int>(ChildCount());if(count<=0)return;
        ClearHeaderClickState();
        if(a.virtualKey==VK_HOME||a.virtualKey==VK_END)
        {
            const int start=a.virtualKey==VK_HOME?0:count-1;const int step=a.virtualKey==VK_HOME?1:-1;
            for(int i=start;i>=0&&i<count;i+=step){TabItem* item=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));if(!item||item->TabEnabled()){SetSelectedIndex(i);break;}}
            a.handled=true;return;
        }
        if(a.virtualKey!=VK_LEFT&&a.virtualKey!=VK_RIGHT&&a.virtualKey!=VK_UP&&a.virtualKey!=VK_DOWN)return;
        const int step=(a.virtualKey==VK_LEFT||a.virtualKey==VK_UP)?-1:1;
        for(int n=1;n<=count;++n)
        {
            int i=(m_selectedIndex+step*n)%count;if(i<0)i+=count;TabItem* item=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));
            if(!item||item->TabEnabled()){SetSelectedIndex(i);break;}
        }
        a.handled=true;
    }

    bool TabControl::GetFocusVisual(Rect& rect,float& cornerRadius) const noexcept
    { (void)rect; (void)cornerRadius; return false; }

    Size TabControl::MeasureOverride(const Size& a)
    {
        const bool side=m_placement==TabPlacement::Left||m_placement==TabPlacement::Right;
        const float extent=side?m_headerMinWidth:m_headerHeight;
        Size d{side?extent:220.0f,side?220.0f:extent};
        for(LKT::usize i=0;i<ChildCount();++i)
        {
            UIElement* child=ChildAt(i);if(!child)continue;
            child->Measure({LKT::Max(0.0f,a.width-(side?extent:0.0f)),LKT::Max(0.0f,a.height-(side?0.0f:extent))});
            d.width=LKT::Max(d.width,child->DesiredSize().width+(side?extent:0.0f));
            d.height=LKT::Max(d.height,child->DesiredSize().height+(side?0.0f:extent));
        }
        return{LKT::Min(a.width,d.width),LKT::Min(a.height,d.height)};
    }

    void TabControl::ArrangeOverride(const Size&)
    {
        if(ChildCount()>0&&m_selectedIndex>=static_cast<int>(ChildCount()))
            m_selectedIndex=static_cast<int>(ChildCount())-1;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        const Rect r=ContentRect();
        for(LKT::usize i=0;i<ChildCount();++i){UIElement* child=ChildAt(i);if(child)child->Arrange(r);}
        const unsigned long long now=::GetTickCount64();
        if(!m_selectionIndicatorValid||m_selectionAnimationUntil==0||now>=m_selectionAnimationUntil)SyncSelectionIndicator(false);
    }

    void TabControl::OnRender(RenderContext& c)
    {
        const bool side=m_placement==TabPlacement::Left||m_placement==TabPlacement::Right;
        const Rect strip=HeaderStripRect(), viewport=HeaderViewportRect(), body=ContentRect();
        const Color surface=ResolveThemeColor(ThemeColorRole::Surface,Color::FromRgb(15,23,42));
        const Color border=ResolveThemeColor(ThemeColorRole::Border,Color::FromRgb(71,85,105));
        const int count=static_cast<int>(ChildCount());
        const int selected=m_selectedIndex>=0&&m_selectedIndex<count?m_selectedIndex:-1;
        const bool headerPopupOpen=OwningWindow()&&OwningWindow()->IsPopupOpenFor(this);

        if (BackBrush())
        {
            c.PushClip(body); c.FillRectangle(Bounds(),*BackBrush()); c.PopClip();
        }
        else if(m_type==TabType::Card) c.FillRectangle(body,surface);

        // Keep the Card body/header shared edge open; clip the opening to the real
        // viewport so offscreen headers never erase a border below arrow buttons.
        if(m_type==TabType::Card)
        {
            const Rect h=selected>=0?HeaderRect(selected):Rect{};
            const float begin=side?LKT::Max(h.y,viewport.y):LKT::Max(h.x,viewport.x);
            const float end=side?LKT::Min(h.y+h.height,viewport.y+viewport.height):LKT::Min(h.x+h.width,viewport.x+viewport.width);
            const bool joins=selected>=0&&end>begin;
            if(m_placement!=TabPlacement::Top) c.DrawLine({body.x,body.y},{body.x+body.width,body.y},border,1.0f);
            if(m_placement!=TabPlacement::Bottom) c.DrawLine({body.x,body.y+body.height},{body.x+body.width,body.y+body.height},border,1.0f);
            if(m_placement!=TabPlacement::Left) c.DrawLine({body.x,body.y},{body.x,body.y+body.height},border,1.0f);
            if(m_placement!=TabPlacement::Right) c.DrawLine({body.x+body.width,body.y},{body.x+body.width,body.y+body.height},border,1.0f);
            if(side)
            {
                const float x=m_placement==TabPlacement::Left?body.x:body.x+body.width;
                if(joins)
                {
                    c.DrawLine({x,body.y},{x,begin},border,1.0f);
                    c.DrawLine({x,end},{x,body.y+body.height},border,1.0f);
                }
                else c.DrawLine({x,body.y},{x,body.y+body.height},border,1.0f);
            }
            else
            {
                const float y=m_placement==TabPlacement::Top?body.y:body.y+body.height;
                if(joins)
                {
                    c.DrawLine({body.x,y},{begin,y},border,1.0f);
                    c.DrawLine({end,y},{body.x+body.width,y},border,1.0f);
                }
                else c.DrawLine({body.x,y},{body.x+body.width,y},border,1.0f);
            }
        }

        c.PushClip(viewport);
        // Only unoccupied ends need gap fills; each header paints its own single Back.
        if(count==0) PaintHeaderBack(c,viewport,-1,false,false,false,true);
        else
        {
            const Rect first=HeaderRect(0), last=HeaderRect(count-1);
            if(side)
            {
                PaintHeaderBack(c,{viewport.x,viewport.y,viewport.width,LKT::Max(0.0f,first.y-viewport.y)},-1,false,false,false,true);
                const float tail=last.y+last.height;
                PaintHeaderBack(c,{viewport.x,tail,viewport.width,LKT::Max(0.0f,viewport.y+viewport.height-tail)},-1,false,false,false,true);
            }
            else
            {
                PaintHeaderBack(c,{viewport.x,viewport.y,LKT::Max(0.0f,first.x-viewport.x),viewport.height},-1,false,false,false,true);
                const float tail=last.x+last.width;
                PaintHeaderBack(c,{tail,viewport.y,LKT::Max(0.0f,viewport.x+viewport.width-tail),viewport.height},-1,false,false,false,true);
            }
        }
        for(int i=0;i<count;++i)
        {
            const Rect h=HeaderRect(i);
            if(h.x+h.width<=viewport.x||h.x>=viewport.x+viewport.width||h.y+h.height<=viewport.y||h.y>=viewport.y+viewport.height) continue;
            const TabItem* item=dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));
            const bool enabled=!item||item->TabEnabled();
            const bool hot=enabled&&m_hoverHeader.index==i;
            const bool pressed=hot&&m_pressedHeader==m_hoverHeader&&m_pressedHeader.part!=TabHeaderPart::None;
            const bool current=i==selected;
            PaintHeaderBack(c,h,i,current,hot,pressed,false);
            const Color edge=HeaderStateBorder(i,hot,pressed);
            if(m_type==TabType::Card||hot||pressed)
            {
                const float inset=m_type==TabType::Card?0.5f:1.5f;
                const Rect b{h.x+inset,h.y+inset,LKT::Max(0.0f,h.width-2*inset),LKT::Max(0.0f,h.height-2*inset)};
                const bool connected=m_type==TabType::Card&&current;
                if(!connected||m_placement!=TabPlacement::Bottom) c.DrawLine({b.x,b.y},{b.x+b.width,b.y},edge,1.0f);
                if(!connected||m_placement!=TabPlacement::Top) c.DrawLine({b.x,b.y+b.height},{b.x+b.width,b.y+b.height},edge,1.0f);
                if(!connected||m_placement!=TabPlacement::Right) c.DrawLine({b.x,b.y},{b.x,b.y+b.height},edge,1.0f);
                if(!connected||m_placement!=TabPlacement::Left) c.DrawLine({b.x+b.width,b.y},{b.x+b.width,b.y+b.height},edge,1.0f);
            }
            const bool close=m_editable&&item&&item->Closable();
            const bool menu=item&&item->HasHeaderMenu();
            const Rect iconRect=HeaderIconRect(i);
            Rect content{h.x+10.0f,h.y,LKT::Max(0.0f,h.width-20.0f),h.height};
            float right=content.x+content.width;
            if(close) right=LKT::Min(right,HeaderCloseRect(i).x-4.0f);
            if(menu) right=LKT::Min(right,HeaderMenuButtonRect(i).x-4.0f);
            if(iconRect.width>0.0f) content.x=iconRect.x+iconRect.width+4.0f;
            content.width=LKT::Max(0.0f,right-content.x);
            const Color fg=HeaderStateText(i,current,hot,pressed,enabled);
            c.DrawText(item?item->Header():LKT::String(L"Tab"),content,14.0f,fg,
                iconRect.width>0.0f?DWRITE_TEXT_ALIGNMENT_LEADING:DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if(iconRect.width>0.0f && item)
            {
                // Identity artwork only: no button outline, hot/pressed colors,
                // focus, menu-open feedback, or one-pixel pressed displacement.
                const float size=LKT::Min(16.0f,LKT::Min(iconRect.width,iconRect.height)-2.0f);
                if(size>0.0f) Icon::DrawNamed(c,item->IconName(),
                    {iconRect.x+(iconRect.width-size)*0.5f,iconRect.y+(iconRect.height-size)*0.5f,size,size},
                    HeaderStateText(i,current,false,false,enabled));
            }
            if(close) PaintHeaderButton(c,HeaderCloseRect(i),L"Close",{TabHeaderPart::Close,i},enabled,current);
            if(menu) PaintHeaderButton(c,HeaderMenuButtonRect(i),headerPopupOpen&&m_openHeaderMenu==i?L"Up":L"Down",
                {TabHeaderPart::Menu,i},enabled,current,headerPopupOpen&&m_openHeaderMenu==i);
        }
        c.PopClip();

        if(m_type==TabType::Line)
        {
            const float x=m_placement==TabPlacement::Left?strip.x+strip.width-0.5f:strip.x+0.5f;
            const float y=m_placement==TabPlacement::Top?strip.y+strip.height-0.5f:strip.y+0.5f;
            if(side) c.DrawLine({x,strip.y},{x,strip.y+strip.height},border,1.0f);
            else c.DrawLine({strip.x,y},{strip.x+strip.width,y},border,1.0f);
            const unsigned long long now=::GetTickCount64();
            if(!m_selectionIndicatorValid||(m_selectionAnimationUntil!=0&&now>=m_selectionAnimationUntil)) SyncSelectionIndicator(false);
            if(m_selectionIndicatorValid)
            {
                c.PushClip(viewport);
                c.FillRoundedRectangle({m_selectionX,m_selectionY,m_selectionWidth,m_selectionHeight},1.5f,
                    ResolveThemeColor(ThemeColorRole::Accent,Color::FromRgb(124,58,237)));
                c.PopClip();
            }
        }
        if(HeaderOverflow())
        {
            PaintHeaderButton(c,HeaderScrollBackwardRect(),side?L"Up":L"Left",{TabHeaderPart::ScrollBackward,-1},AdjacentEnabledTabIndex(m_selectedIndex,-1)>=0,false);
            PaintHeaderButton(c,HeaderScrollForwardRect(),side?L"Down":L"Right",{TabHeaderPart::ScrollForward,-1},AdjacentEnabledTabIndex(m_selectedIndex,1)>=0,false);
        }
        if(m_editable&&m_showAddButton)
        {
            const Rect area=side?Rect{strip.x,strip.y+strip.height-42.0f,strip.width,42.0f}:Rect{strip.x+strip.width-42.0f,strip.y,42.0f,strip.height};
            PaintHeaderGap(c,area,AddButtonRect());
            PaintHeaderButton(c,AddButtonRect(),L"Plus",{TabHeaderPart::Add,-1},true,true);
        }
        if(selected>=0)
        {
            // Content cannot paint over header buttons even if a child forgets its own clip.
            c.PushClip(body);
            UIElement* child=ChildAt(static_cast<LKT::usize>(selected)); if(child)child->Render(c);
            c.PopClip();
        }
    }

}


// ============================================================================
// v1.12.0 build-robust implementation block
// Advanced navigation/information controls are intentionally compiled from
// CommonControls.cpp so older/stale Visual Studio project source lists cannot
// omit their object code from LumaUI.lib.
// ============================================================================
#include <LumaUI/UI/AdvancedControls.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/Canvas.h>

namespace LUI
{
    // ---------------------------------------------------------------------
    // Anchor
    // ---------------------------------------------------------------------
    AnchorItem::AnchorItem()
    {
        SetFocusable(true);
        SetCornerRadius(6.0f);
    }

    void AnchorItem::OnMouseEnter(MouseEventArgs&) { m_hovered = true; InvalidateVisual(); }
    void AnchorItem::OnMouseLeave(MouseEventArgs&) { m_hovered = false; InvalidateVisual(); }
    void AnchorItem::OnMouseDown(MouseEventArgs& args)
    {
        Anchor* owner = dynamic_cast<Anchor*>(Parent());
        if (owner) owner->NavigateTo(this);
        args.handled = true;
    }

    void AnchorItem::OnKeyDown(KeyEventArgs& args)
    {
        if(args.virtualKey==VK_RETURN||args.virtualKey==VK_SPACE)
        {
            Anchor* owner=dynamic_cast<Anchor*>(Parent());
            if(owner)owner->NavigateTo(this);
            args.handled=true;
        }
    }

    Size AnchorItem::MeasureOverride(const Size& availableSize)
    {
        const float width = 30.0f + static_cast<float>(m_title.Length()) * 7.8f + static_cast<float>(m_level) * 16.0f;
        return { LKT::Min(availableSize.width, LKT::Max(72.0f, width)), LKT::Min(availableSize.height, 34.0f) };
    }

    void AnchorItem::OnRender(RenderContext& context)
    {
        const Rect b = Bounds();
        if (m_hovered || m_active)
            context.FillRoundedRectangle(b, 6.0f, m_active ? ResolveThemeColor(ThemeColorRole::Selection, Color::FromArgb(60,124,58,237)) : ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30,41,59)));
        Rect text{ b.x + 12.0f + static_cast<float>(m_level) * 16.0f, b.y, LKT::Max(0.0f, b.width - 16.0f), b.height };
        context.DrawText(m_title, text, 14.0f,
            m_active ? ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237)) : ResolveThemeColor(ThemeColorRole::Text, Color::White()),
            DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    Anchor::Anchor() { SetFocusable(false); }
    Anchor::~Anchor() { if (OwningWindow()) OwningWindow()->UnregisterAnimationClient(this); }

    void Anchor::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window) previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window) window->RegisterAnimationClient(this);
    }

    ScrollViewer* Anchor::ScrollHostFor(UIElement* element) const noexcept
    {
        UIElement* current = element;
        while (current)
        {
            ScrollViewer* scroll = dynamic_cast<ScrollViewer*>(current);
            if (scroll) return scroll;
            current = current->Parent();
        }
        return nullptr;
    }

    void Anchor::NavigateTo(AnchorItem* item)
    {
        if (!item || !OwningWindow() || item->TargetName().IsEmpty()) return;
        UIElement* target = OwningWindow()->FindName(item->TargetName());
        if (!target) return;
        ScrollViewer* scroll = ScrollHostFor(target);
        if (scroll)
        {
            const float offset = item->TargetOffset() >= 0.0f ? item->TargetOffset() : m_targetOffset;
            const float delta = target->Bounds().y - scroll->Bounds().y - offset;
            scroll->SetVerticalOffset(scroll->VerticalOffset() + delta);

            // Near the end of a document the ScrollViewer may clamp before the
            // requested target can reach TargetOffset. Keep the explicitly chosen
            // item active at that clamped offset; release the lock as soon as the
            // user actually scrolls away. This makes the final AnchorItems fully
            // selectable instead of immediately snapping back to an earlier item.
            m_navigationLockItem = item;
            m_navigationLockOffset = scroll->VerticalOffset();
        }
        else
        {
            m_navigationLockItem = nullptr;
        }
        if (m_active != item)
        {
            if (m_active) m_active->SetActive(false);
            m_active = item;
            m_active->SetActive(true);
            if (m_changed) m_changed(*this, m_active, m_context);
        }
        InvalidateVisual();
    }

    void Anchor::UpdateActiveFromScroll()
    {
        if (m_navigationLockItem && OwningWindow())
        {
            UIElement* lockedTarget = OwningWindow()->FindName(m_navigationLockItem->TargetName());
            ScrollViewer* lockedScroll = lockedTarget ? ScrollHostFor(lockedTarget) : nullptr;
            if (lockedScroll)
            {
                float movement = lockedScroll->VerticalOffset() - m_navigationLockOffset;
                if (movement < 0.0f) movement = -movement;
                if (movement <= 0.5f)
                {
                    if (m_active != m_navigationLockItem)
                    {
                        if (m_active) m_active->SetActive(false);
                        m_active = m_navigationLockItem;
                        m_active->SetActive(true);
                        if (m_changed) m_changed(*this, m_active, m_context);
                        InvalidateVisual();
                    }
                    return;
                }
            }
            m_navigationLockItem = nullptr;
        }

        AnchorItem* best = nullptr;
        float bestTop = -1000000.0f;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            AnchorItem* item = dynamic_cast<AnchorItem*>(ChildAt(i));
            if (!item || item->TargetName().IsEmpty() || !OwningWindow()) continue;
            UIElement* target = OwningWindow()->FindName(item->TargetName());
            if (!target) continue;
            ScrollViewer* scroll = ScrollHostFor(target);
            if (!scroll) continue;
            const float offset = item->TargetOffset() >= 0.0f ? item->TargetOffset() : m_targetOffset;
            const float top = target->Bounds().y - scroll->Bounds().y - offset;
            if (top <= 8.0f && top > bestTop) { bestTop = top; best = item; }
            if (!best && i == 0) best = item;
        }
        if (best && best != m_active)
        {
            if (m_active) m_active->SetActive(false);
            m_active = best;
            m_active->SetActive(true);
            if (m_changed) m_changed(*this, m_active, m_context);
            InvalidateVisual();
        }
    }

    void Anchor::OnMasterAnimationTick(unsigned long long now)
    {
        if (now - m_lastTrackTick < 100) return;
        m_lastTrackTick = now;
        UpdateActiveFromScroll();
    }

    Size Anchor::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i); if (!child) continue;
            child->Measure(availableSize);
            if (m_direction == AnchorDirection::Vertical)
            {
                desired.width = LKT::Max(desired.width, child->DesiredSize().width);
                desired.height += child->DesiredSize().height;
            }
            else
            {
                desired.width += child->DesiredSize().width;
                desired.height = LKT::Max(desired.height, child->DesiredSize().height);
            }
        }
        return { LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height) };
    }

    void Anchor::ArrangeOverride(const Size&)
    {
        float x = Bounds().x;
        float y = Bounds().y;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i); if (!child) continue;
            if (m_direction == AnchorDirection::Vertical)
            {
                child->Arrange({ x + 4.0f, y, LKT::Max(0.0f, Bounds().width - 4.0f), child->DesiredSize().height });
                y += child->DesiredSize().height;
            }
            else
            {
                child->Arrange({ x, y, child->DesiredSize().width, Bounds().height });
                x += child->DesiredSize().width;
            }
        }
    }

    void Anchor::OnRender(RenderContext& context)
    {
        const Color line = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71,85,105));
        if (m_direction == AnchorDirection::Vertical)
            context.DrawLine({Bounds().x + 1.0f, Bounds().y}, {Bounds().x + 1.0f, Bounds().y + Bounds().height}, line, 1.0f);
        else
            context.DrawLine({Bounds().x, Bounds().y + Bounds().height - 1.0f}, {Bounds().x + Bounds().width, Bounds().y + Bounds().height - 1.0f}, line, 1.0f);
        if (m_showIndicator && m_active)
        {
            const Rect a = m_active->Bounds();
            const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124,58,237));
            if (m_direction == AnchorDirection::Vertical)
                context.FillRoundedRectangle({ Bounds().x, a.y + 5.0f, 3.0f, LKT::Max(4.0f, a.height - 10.0f) }, 1.5f, accent);
            else
                context.FillRoundedRectangle({ a.x + 6.0f, Bounds().y + Bounds().height - 3.0f, LKT::Max(4.0f, a.width - 12.0f), 3.0f }, 1.5f, accent);
        }
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i)) child->Render(context);
        }
    }

    // ---------------------------------------------------------------------
    // Breadcrumb
    // ---------------------------------------------------------------------
    namespace
    {
        class BreadcrumbEditor final : public TextBox
        {
        public:
            explicit BreadcrumbEditor(Breadcrumb* owner) : m_owner(owner) {}
            void OnKeyDown(KeyEventArgs& args) override
            {
                if (args.virtualKey == VK_ESCAPE)
                {
                    if (m_owner) { m_owner->CancelEdit(); m_owner->Focus(); }
                    args.handled = true;
                    return;
                }
                if (args.virtualKey == VK_RETURN)
                {
                    if (m_owner) { m_owner->CommitEdit(); m_owner->Focus(); }
                    args.handled = true;
                    return;
                }
                TextBox::OnKeyDown(args);
            }
            void OnLostFocus(FocusEventArgs& args) override
            {
                TextBox::OnLostFocus(args);
                if (m_owner && m_owner->IsEditing()) m_owner->CommitEdit();
            }
        private:
            Breadcrumb* m_owner = nullptr;
        };
    }

    Breadcrumb::Breadcrumb()
    {
        SetFocusable(true);
        BreadcrumbEditor* editor = new BreadcrumbEditor(this);
        if (editor)
        {
            editor->SetVariant(InputVariant::Borderless);
            editor->SetAllowClear(true);
            editor->SetPlaceholder(L"Enter a path");
            editor->SetFocusable(false);
            m_editor = editor;
            AddChild(editor);
        }
    }

    void Breadcrumb::SetPath(const LKT::String& value)
    {
        if (!CheckAccess()) return;
        m_path = value;
        ParsePath();
        InvalidateLayout(); InvalidateVisual();
    }

    void Breadcrumb::BeginEdit()
    {
        if (!CheckAccess() || !m_editable || !m_editor || m_editing) return;
        m_editing = true;
        m_editor->SetText(m_path);
        m_editor->SetFocusable(true);
        m_editor->Arrange(Bounds());
        m_editor->Focus();
        m_editor->SelectAll();
        InvalidateVisual();
    }

    void Breadcrumb::CommitEdit()
    {
        if (!CheckAccess() || !m_editing || !m_editor) return;
        const LKT::String value = m_editor->Text();
        m_editing = false;
        m_editor->SetFocusable(false);
        SetPath(value);
        if (m_committed) m_committed(*this, m_path, m_committedContext);
    }

    void Breadcrumb::CancelEdit()
    {
        if (!CheckAccess() || !m_editing) return;
        m_editing = false;
        if (m_editor) m_editor->SetFocusable(false);
        InvalidateVisual();
    }

    void Breadcrumb::ParsePath()
    {
        m_segments.Clear();
        LKT::String current;
        const wchar_t* text = m_path.CStr();
        for (LKT::usize i = 0; i < m_path.Length(); ++i)
        {
            wchar_t ch = text[i];
            if (ch == L'/' || ch == L'\\')
            {
                if (!current.IsEmpty()) { m_segments.Add(current); current.Clear(); }
            }
            else current.Append(ch);
        }
        if (!current.IsEmpty()) m_segments.Add(current);
    }

    float Breadcrumb::SegmentWidth(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count())) return 0.0f;
        return LKT::Max(42.0f, 22.0f + static_cast<float>(m_segments[static_cast<LKT::usize>(index)].Length()) * 7.7f + (index == 0 && m_showRootIcon ? 22.0f : 0.0f));
    }

    int Breadcrumb::FirstVisibleIndex() const noexcept
    {
        const int count = static_cast<int>(m_segments.Count());
        if (count <= 3) return 0;
        float total = 0.0f;
        for (int i = 0; i < count; ++i) total += SegmentWidth(i) + 20.0f;
        if (total <= Bounds().width - 16.0f) return 0;
        return LKT::Max(1, count - 2);
    }

    LKT::String Breadcrumb::PathThrough(int index) const
    {
        LKT::String result;
        if (index < 0) return result;
        const int max = LKT::Min(index, static_cast<int>(m_segments.Count()) - 1);
        bool windowsPath = false;
        const wchar_t* rawPath = m_path.CStr();
        for (LKT::usize i = 0; i < m_path.Length(); ++i)
            if (rawPath[i] == L'\\') { windowsPath = true; break; }
        if (!windowsPath && !m_segments.IsEmpty())
        {
            const LKT::String& root = m_segments[0];
            windowsPath = root.Length() >= 2 && root.CStr()[1] == L':';
        }
        const wchar_t separator[2] = { windowsPath ? L'\\' : L'/', 0 };
        for (int i = 0; i <= max; ++i)
        {
            if (i) result.Append(separator);
            result.Append(m_segments[static_cast<LKT::usize>(i)]);
        }
        if (windowsPath && !result.IsEmpty()) result.Append(L"\\");
        return result;
    }

    Rect Breadcrumb::SegmentBodyRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count()) || m_editing) return {};
        const int first = FirstVisibleIndex();
        float x = Bounds().x + 8.0f;
        const float y = Bounds().y + 4.0f;
        const float h = LKT::Max(0.0f, Bounds().height - 8.0f);
        if (first > 0)
        {
            if (index == 0) return { x, y, SegmentWidth(0), h };
            x += SegmentWidth(0) + 20.0f;
            if (index > 0 && index < first) return { x, y, 38.0f, h };
            x += 38.0f + 20.0f;
        }
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
        {
            if (i == index) return { x, y, SegmentWidth(i), h };
            x += SegmentWidth(i) + 20.0f;
        }
        return {};
    }

    Rect Breadcrumb::ChevronRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count()) || m_editing) return {};
        // The chevron is an attached sub-button inside the same breadcrumb item,
        // comparable to the spin-button area on a numeric TextBox.
        const Rect body = SegmentBodyRect(index);
        if (body.width <= 0.0f) return {};
        return { body.x + body.width, body.y, 20.0f, body.height };
    }

    Rect Breadcrumb::SegmentItemRect(int index) const noexcept
    {
        const Rect body = SegmentBodyRect(index);
        const Rect chevron = ChevronRect(index);
        if (body.width <= 0.0f) return {};
        return { body.x, body.y, body.width + chevron.width, body.height };
    }

    int Breadcrumb::SegmentAt(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || m_segments.IsEmpty() || m_editing) return -1;
        const int first = FirstVisibleIndex();
        if (first > 0)
        {
            if (SegmentBodyRect(0).Contains(point)) return 0;
            Rect more = SegmentBodyRect(first - 1);
            if (more.Contains(point)) return first - 1;
        }
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
            if (SegmentBodyRect(i).Contains(point)) return i;
        return -1;
    }

    int Breadcrumb::ChevronAt(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || m_segments.IsEmpty() || m_editing) return -1;
        const int first = FirstVisibleIndex();
        if (first > 0 && ChevronRect(0).Contains(point)) return 0;
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
            if (ChevronRect(i).Contains(point)) return i;
        return -1;
    }

    void Breadcrumb::CloseFolderMenu()
    {
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this)) OwningWindow()->ClosePopup();
        m_openChevronIndex = -1;
        InvalidateVisual();
    }

    void Breadcrumb::FolderInvoked(ListView&, int, const LKT::String& value, void* context)
    {
        Breadcrumb* owner = static_cast<Breadcrumb*>(context);
        if (!owner || owner->m_openChevronIndex < 0) return;
        LKT::String next = owner->PathThrough(owner->m_openChevronIndex);
        if (!next.IsEmpty())
        {
            const wchar_t* raw = next.CStr();
            const LKT::usize len = next.Length();
            if (len > 0 && raw[len - 1] != L'\\' && raw[len - 1] != L'/') next.Append(L"\\");
        }
        next.Append(value);
        owner->CloseFolderMenu();
        owner->SetPath(next);
        if (owner->m_committed) owner->m_committed(*owner, owner->m_path, owner->m_committedContext);
    }

    void Breadcrumb::OpenFolderMenu(int index)
    {
        if (!CheckAccess() || !OwningWindow() || index < 0 || index >= static_cast<int>(m_segments.Count())) return;
        if (m_openChevronIndex == index && OwningWindow()->IsPopupOpenFor(this))
        {
            CloseFolderMenu();
            return;
        }
        if (OwningWindow()->IsPopupOpenFor(this)) OwningWindow()->ClosePopup();

        LKT::String base = PathThrough(index);
        if (base.IsEmpty()) return;
        const wchar_t* raw = base.CStr();
        if (base.Length() > 0 && raw[base.Length() - 1] != L'\\' && raw[base.Length() - 1] != L'/') base.Append(L"\\");
        LKT::String mask = base;
        mask.Append(L"*");

        ListView* list = new ListView();
        if (!list) return;
        list->SetViewMode(ListViewMode::List);
        list->SetListLayout(ListViewListLayout::SingleColumn);
        list->SetPadding({4.0f, 4.0f, 4.0f, 4.0f});
        list->SetAlternatingRows(false);
        list->SetGridLinesVisible(false);
        WIN32_FIND_DATAW data{};
        HANDLE find = ::FindFirstFileW(mask.CStr(), &data);
        if (find != INVALID_HANDLE_VALUE)
        {
            do
            {
                if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
                if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0) continue;
                list->AddItem(data.cFileName);
            } while (::FindNextFileW(find, &data));
            ::FindClose(find);
        }
        if (list->ItemCount() == 0)
        {
            delete list;
            return;
        }
        list->SetRowHeight(30.0f);
        list->SetItemInvokedHandler(&Breadcrumb::FolderInvoked, this);
        const Rect chevron = ChevronRect(index);
        const float popupWidth = LKT::Max(220.0f, SegmentWidth(index) + 80.0f);
        const float popupHeight = LKT::Min(300.0f, 8.0f + static_cast<float>(list->ItemCount()) * 30.0f);
        const Rect popupRect{ chevron.x, Bounds().y + Bounds().height + 2.0f, popupWidth, popupHeight };
        if (!OwningWindow()->ShowPopup(list, popupRect, this)) return;
        m_openChevronIndex = index;
        InvalidateVisual();
    }

    UIElement* Breadcrumb::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point)) return nullptr;
        if (m_editing && m_editor)
        {
            UIElement* hit = m_editor->HitTest(point);
            if (hit) return hit;
        }
        return this;
    }

    void Breadcrumb::CollectFocusable(LKT::PointerArray& elements)
    {
        if (m_editing && m_editor) m_editor->CollectFocusable(elements);
        else FrameworkElement::CollectFocusable(elements);
    }

    void Breadcrumb::OnMouseMove(MouseEventArgs& args)
    {
        if (m_editing) return;
        const int hit = SegmentAt(args.position);
        const int chevron = ChevronAt(args.position);
        if (hit != m_hoverIndex || chevron != m_hoverChevronIndex)
        {
            m_hoverIndex = hit;
            m_hoverChevronIndex = chevron;
            InvalidateVisual();
        }
    }
    void Breadcrumb::OnMouseLeave(MouseEventArgs&)
    {
        if (!m_editing && (m_hoverIndex != -1 || m_hoverChevronIndex != -1))
        {
            m_hoverIndex = -1;
            m_hoverChevronIndex = -1;
            InvalidateVisual();
        }
    }
    void Breadcrumb::OnMouseDown(MouseEventArgs& args)
    {
        if (m_editing) return;
        const int chevron = ChevronAt(args.position);
        if (chevron >= 0)
        {
            m_keyboardIndex = chevron;
            OpenFolderMenu(chevron);
            args.handled = true;
            return;
        }
        const int hit = SegmentAt(args.position);
        if (hit >= 0)
        {
            m_keyboardIndex = hit;
            const LKT::String path = PathThrough(hit);
            SetPath(path);
            if (m_click) m_click(*this, hit, path, m_context);
            args.handled = true;
            return;
        }
        if (m_editable)
        {
            BeginEdit();
            args.handled = true;
        }
    }

    void Breadcrumb::OnMouseDoubleClick(MouseEventArgs& args)
    {
        if (m_editable) { BeginEdit(); args.handled = true; }
    }

    void Breadcrumb::OnKeyDown(KeyEventArgs& args)
    {
        if (m_editable && ((args.control && args.virtualKey == 'L') || args.virtualKey == VK_F4))
        {
            BeginEdit(); args.handled = true; return;
        }
        const int count=static_cast<int>(m_segments.Count());
        if(count<=0)return;
        if(m_keyboardIndex<0||m_keyboardIndex>=count)m_keyboardIndex=count-1;
        if(args.virtualKey==VK_LEFT){m_keyboardIndex=LKT::Max(0,m_keyboardIndex-1);InvalidateVisual();args.handled=true;}
        else if(args.virtualKey==VK_RIGHT){m_keyboardIndex=LKT::Min(count-1,m_keyboardIndex+1);InvalidateVisual();args.handled=true;}
        else if(args.virtualKey==VK_HOME){m_keyboardIndex=0;InvalidateVisual();args.handled=true;}
        else if(args.virtualKey==VK_END){m_keyboardIndex=count-1;InvalidateVisual();args.handled=true;}
        else if((args.virtualKey==VK_RETURN||args.virtualKey==VK_SPACE)&&m_click)
        {
            const LKT::String path=PathThrough(m_keyboardIndex);m_click(*this,m_keyboardIndex,path,m_context);args.handled=true;
        }
    }

    bool Breadcrumb::GetFocusVisual(Rect& rect,float& cornerRadius) const noexcept
    { (void)rect; (void)cornerRadius; return false; }

    Size Breadcrumb::MeasureOverride(const Size& availableSize)
    {
        float width = 16.0f;
        for (int i = 0; i < static_cast<int>(m_segments.Count()); ++i) width += SegmentWidth(i) + 20.0f;
        return { LKT::Min(availableSize.width, LKT::Max(160.0f, width)), LKT::Min(availableSize.height, 40.0f) };
    }

    void Breadcrumb::ArrangeOverride(const Size&)
    {
        if (m_editor) m_editor->Arrange(Bounds());
    }

    void Breadcrumb::OnRender(RenderContext& context)
    {
        const Color bg = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15,23,42));
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30,41,59));
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148,163,184));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71,85,105));
        context.FillRoundedRectangle(Bounds(), 8.0f, bg);
        context.DrawRoundedRectangle(Bounds(), 8.0f, border, 1.0f);
        if (m_editing && m_editor)
        {
            m_editor->Render(context);
            return;
        }
        if (m_segments.IsEmpty()) return;

        const int first = FirstVisibleIndex();
        const int count = static_cast<int>(m_segments.Count());
        for (int index = 0; index < count; ++index)
        {
            const bool visible = first == 0 || index == 0 || index >= first || (first > 1 && index == first - 1);
            if (!visible) continue;

            const Rect body = SegmentBodyRect(index);
            const Rect chevron = ChevronRect(index);
            const Rect item = SegmentItemRect(index);
            if (item.width <= 0.0f) continue;

            const bool bodyHot = m_hoverIndex == index || (IsFocused() && m_keyboardIndex == index);
            const bool chevronHot = m_hoverChevronIndex == index;
            const bool opened = m_openChevronIndex == index;

            // One composite breadcrumb item. The right chevron area is an attached
            // sub-button rather than a separate sibling control.
            if (bodyHot || chevronHot || opened)
            {
                Color itemFill = hover;
                if (!bodyHot && (chevronHot || opened)) itemFill.a *= 0.72f;
                context.FillRoundedRectangle(item, 6.0f, itemFill);
            }
            if (chevronHot || opened)
            {
                Color buttonFill = hover;
                if (opened) buttonFill.a = LKT::Min(1.0f, buttonFill.a + 0.14f);
                // Keep the chevron visually attached to the segment body: only the
                // composite item owns the outer rounded shape.
                context.FillRectangle(chevron, buttonFill);
            }
            Color innerBorder = border; innerBorder.a *= 0.72f;
            context.DrawLine({chevron.x, chevron.y + 6.0f}, {chevron.x, chevron.y + chevron.height - 6.0f}, innerBorder, 1.0f);

            if (first > 0 && index == first - 1 && index != 0)
            {
                Icon::DrawNamed(context, L"More", {body.x + (body.width - 18.0f) * 0.5f, body.y + (body.height - 18.0f) * 0.5f, 18.0f, 18.0f}, muted);
            }
            else
            {
                float tx = body.x + 10.0f;
                if (index == 0 && m_showRootIcon)
                {
                    Icon::DrawNamed(context, m_rootIcon, {tx, body.y + (body.height - 16.0f) * 0.5f, 16.0f, 16.0f}, muted);
                    tx += 22.0f;
                }
                const Color segmentText = index == count - 1 ? text : muted;
                context.DrawText(m_segments[static_cast<LKT::usize>(index)],
                    {tx, body.y, LKT::Max(0.0f, body.x + body.width - tx - 6.0f), body.height},
                    14.0f, segmentText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }

            const float iconSize = 14.0f;
            Icon::DrawNamed(context, opened ? L"Down" : m_separatorIcon,
                {chevron.x + (chevron.width - iconSize) * 0.5f, chevron.y + (chevron.height - iconSize) * 0.5f, iconSize, iconSize}, muted);
        }
    }

    // ---------------------------------------------------------------------
    // Carousel
    // ---------------------------------------------------------------------
    Carousel::Carousel() { SetFocusable(true); SetClipToBounds(true); }
    Carousel::~Carousel() { if (OwningWindow()) OwningWindow()->UnregisterAnimationClient(this); }

    void Carousel::EnsureAnimationRegistration()
    {
        if (OwningWindow()) OwningWindow()->RegisterAnimationClient(this);
    }

    void Carousel::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window) previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window) window->RegisterAnimationClient(this);
        m_lastAutoTick = ::GetTickCount64();
    }

    void Carousel::SetAutoPlay(bool value) noexcept
    {
        if (!CheckAccess()) return;
        m_autoPlay = value; m_lastAutoTick = ::GetTickCount64(); EnsureAnimationRegistration();
    }

    void Carousel::SetSelectedIndexCore(int value, bool invalidateVisual)
    {
        if (!CheckAccess()) return;
        if (ChildCount() == 0)
        {
            m_selectedIndex = value < 0 ? 0 : value;
            return;
        }
        const int count = static_cast<int>(ChildCount());
        if (value < 0) value = m_loop ? count - 1 : 0;
        if (value >= count) value = m_loop ? 0 : count - 1;
        if (value == m_selectedIndex) return;
        const int old = m_selectedIndex;
        m_previousIndex = old;
        m_selectedIndex = value;
        m_transitionStart = m_effect == CarouselEffect::Fade ? ::GetTickCount64() : 0;
        m_lastAutoTick = ::GetTickCount64();
        EnsureAnimationRegistration();
        if (invalidateVisual) InvalidateVisual();
        NotifyPropertyChanged(L"SelectedIndex");
        if (m_changed) m_changed(*this, old, value, m_context);
    }

    void Carousel::SetSelectedIndex(int value)
    {
        SetSelectedIndexCore(value, true);
    }

    void Carousel::Next() { SetSelectedIndexCore(m_selectedIndex + 1, true); }
    void Carousel::Previous() { SetSelectedIndexCore(m_selectedIndex - 1, true); }

    void Carousel::OnMasterAnimationTick(unsigned long long now)
    {
        const bool renderActive = WasRenderedInCurrentWindowPass();
        bool redraw = false;
        if (m_transitionStart)
        {
            if (now - m_transitionStart >= m_transitionDuration) { m_transitionStart = 0; m_previousIndex = -1; }
            redraw = true;
        }
        if (m_autoPlay && ChildCount() > 1 && now - m_lastAutoTick >= m_autoPlayInterval)
        {
            m_lastAutoTick = now;
            SetSelectedIndexCore(m_selectedIndex + 1, renderActive);
            redraw = true;
        }
        if (redraw && renderActive) InvalidateAnimationVisual();
    }

    Rect Carousel::ContentRect() const noexcept
    {
        Rect r = Bounds();
        if (m_showDots)
        {
            if (m_dotPosition == CarouselDotPosition::Bottom) r.height = LKT::Max(0.0f, r.height - 28.0f);
            else if (m_dotPosition == CarouselDotPosition::Top) { r.y += 28.0f; r.height = LKT::Max(0.0f, r.height - 28.0f); }
            else if (m_dotPosition == CarouselDotPosition::Left) { r.x += 28.0f; r.width = LKT::Max(0.0f, r.width - 28.0f); }
            else r.width = LKT::Max(0.0f, r.width - 28.0f);
        }
        return r;
    }

    Size Carousel::MeasureOverride(const Size& availableSize)
    {
        Size desired{240.0f,160.0f};
        const float dotReserve = m_showDots ? 28.0f : 0.0f;
        const bool verticalDots = m_dotPosition == CarouselDotPosition::Top || m_dotPosition == CarouselDotPosition::Bottom;
        for (LKT::usize i=0;i<ChildCount();++i)
        {
            UIElement* child=ChildAt(i); if(!child) continue;
            child->Measure({LKT::Max(0.0f,availableSize.width-(verticalDots?0.0f:dotReserve)),LKT::Max(0.0f,availableSize.height-(verticalDots?dotReserve:0.0f))});
            desired.width=LKT::Max(desired.width,child->DesiredSize().width+(verticalDots?0.0f:dotReserve));
            desired.height=LKT::Max(desired.height,child->DesiredSize().height+(verticalDots?dotReserve:0.0f));
        }
        return {LKT::Min(availableSize.width,desired.width),LKT::Min(availableSize.height,desired.height)};
    }

    void Carousel::ArrangeOverride(const Size&)
    {
        if (ChildCount() > 0 && m_selectedIndex >= static_cast<int>(ChildCount()))
            m_selectedIndex = static_cast<int>(ChildCount()) - 1;
        const Rect r=ContentRect();
        for(LKT::usize i=0;i<ChildCount();++i){UIElement* child=ChildAt(i);if(child)child->Arrange(r);}
    }

    Rect Carousel::PreviousArrowRect() const noexcept
    {
        const Rect c=ContentRect(); return {c.x+10.0f,c.y+c.height*0.5f-18.0f,36.0f,36.0f};
    }
    Rect Carousel::NextArrowRect() const noexcept
    {
        const Rect c=ContentRect(); return {c.x+c.width-46.0f,c.y+c.height*0.5f-18.0f,36.0f,36.0f};
    }

    int Carousel::DotIndexAt(Point point) const noexcept
    {
        if (!m_showDots || ChildCount()==0) return -1;
        const float step=18.0f; const float total=step*static_cast<float>(ChildCount());
        if (m_dotPosition==CarouselDotPosition::Bottom || m_dotPosition==CarouselDotPosition::Top)
        {
            const float start=Bounds().x+(Bounds().width-total)*0.5f;
            const float y=m_dotPosition==CarouselDotPosition::Bottom?Bounds().y+Bounds().height-23.0f:Bounds().y+5.0f;
            if(point.y<y||point.y>=y+18.0f||point.x<start||point.x>=start+total)return -1;
            return static_cast<int>((point.x-start)/step);
        }
        const float start=Bounds().y+(Bounds().height-total)*0.5f;
        const float x=m_dotPosition==CarouselDotPosition::Left?Bounds().x+5.0f:Bounds().x+Bounds().width-23.0f;
        if(point.x<x||point.x>=x+18.0f||point.y<start||point.y>=start+total)return -1;
        return static_cast<int>((point.y-start)/step);
    }

    UIElement* Carousel::HitTest(Point point)
    {
        if(!IsPointInsideVisualClip(point))return nullptr;
        if(m_showArrows&&(PreviousArrowRect().Contains(point)||NextArrowRect().Contains(point)))return this;
        if(DotIndexAt(point)>=0)return this;
        if(m_selectedIndex>=0&&m_selectedIndex<static_cast<int>(ChildCount()))
        {
            UIElement* child=ChildAt(static_cast<LKT::usize>(m_selectedIndex)); if(child){UIElement* hit=child->HitTest(point);if(hit)return hit;}
        }
        return this;
    }

    void Carousel::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);
        if(m_selectedIndex>=0&&m_selectedIndex<static_cast<int>(ChildCount())){UIElement* child=ChildAt(static_cast<LKT::usize>(m_selectedIndex));if(child)child->CollectFocusable(elements);}
    }

    void Carousel::OnMouseDown(MouseEventArgs& args)
    {
        if(m_showArrows&&PreviousArrowRect().Contains(args.position)){Previous();args.handled=true;return;}
        if(m_showArrows&&NextArrowRect().Contains(args.position)){Next();args.handled=true;return;}
        const int dot=DotIndexAt(args.position);if(dot>=0){SetSelectedIndex(dot);args.handled=true;}
    }
    void Carousel::OnKeyDown(KeyEventArgs& args)
    {
        if(args.virtualKey==VK_LEFT||args.virtualKey==VK_UP){Previous();args.handled=true;}
        else if(args.virtualKey==VK_RIGHT||args.virtualKey==VK_DOWN){Next();args.handled=true;}
    }

    void Carousel::OnRender(RenderContext& context)
    {
        if(BackBrush())context.FillRectangle(Bounds(),*BackBrush());
        if(ChildCount()==0)return;
        const Rect content=ContentRect();
        float t=1.0f;
        if(m_transitionStart&&m_effect==CarouselEffect::Fade)
        {
            const unsigned long long elapsed=::GetTickCount64()-m_transitionStart;
            t=LKT::Clamp(static_cast<float>(elapsed)/static_cast<float>(m_transitionDuration),0.0f,1.0f);
            if(m_previousIndex>=0&&m_previousIndex<static_cast<int>(ChildCount()))
            {
                UIElement* previous=ChildAt(static_cast<LKT::usize>(m_previousIndex));
                if(previous){context.PushOpacity(content,1.0f-t);previous->Render(context);context.PopOpacity();}
            }
        }
        if(m_selectedIndex>=0&&m_selectedIndex<static_cast<int>(ChildCount()))
        {
            UIElement* selected=ChildAt(static_cast<LKT::usize>(m_selectedIndex));
            if(selected){if(t<1.0f){context.PushOpacity(content,t);selected->Render(context);context.PopOpacity();}else selected->Render(context);}
        }
        const Color accent=ResolveThemeColor(ThemeColorRole::Accent,Color::FromRgb(124,58,237));
        const Color muted=ResolveThemeColor(ThemeColorRole::MutedText,Color::FromRgb(148,163,184));
        if(m_showArrows)
        {
            Rect p=PreviousArrowRect(),n=NextArrowRect();
            context.FillRoundedRectangle(p,18.0f,Color::FromArgb(150,15,23,42));context.FillRoundedRectangle(n,18.0f,Color::FromArgb(150,15,23,42));
            Icon::DrawNamed(context,L"Left",{p.x+8,p.y+8,20,20},Color::White());Icon::DrawNamed(context,L"Right",{n.x+8,n.y+8,20,20},Color::White());
        }
        if(m_showDots)
        {
            const float step=18.0f,total=step*static_cast<float>(ChildCount());
            for(int i=0;i<static_cast<int>(ChildCount());++i)
            {
                Rect d{};
                if(m_dotPosition==CarouselDotPosition::Bottom||m_dotPosition==CarouselDotPosition::Top)
                {const float start=Bounds().x+(Bounds().width-total)*0.5f;const float y=m_dotPosition==CarouselDotPosition::Bottom?Bounds().y+Bounds().height-18.0f:Bounds().y+10.0f;d={start+i*step,y,10,4};}
                else
                {const float start=Bounds().y+(Bounds().height-total)*0.5f;const float x=m_dotPosition==CarouselDotPosition::Left?Bounds().x+10.0f:Bounds().x+Bounds().width-14.0f;d={x,start+i*step,4,10};}
                context.FillRoundedRectangle(d,2.0f,i==m_selectedIndex?accent:muted);
            }
        }
    }

    // ---------------------------------------------------------------------
    // Rate
    // ---------------------------------------------------------------------
    Rate::Rate() { SetFocusable(true); }

    void Rate::SetValue(double value) noexcept
    {
        if(!CheckAccess())return;
        if(value<0.0)value=0.0;if(value>static_cast<double>(m_count))value=static_cast<double>(m_count);
        if(m_allowHalf){const int half=static_cast<int>(value*2.0+0.5);value=static_cast<double>(half)*0.5;}
        else value=static_cast<double>(static_cast<int>(value+0.5));
        if(value==m_value)return;m_value=value;NotifyPropertyChanged(L"Value");InvalidateVisual();if(m_changed)m_changed(*this,m_value,m_context);
    }

    double Rate::ValueAt(Point point) const noexcept
    {
        const float x=point.x-Bounds().x; const float step=m_iconSize+m_gap;
        int index=static_cast<int>(x/step);if(index<0)return 0.0;if(index>=m_count)return static_cast<double>(m_count);
        const float within=x-static_cast<float>(index)*step;
        if(m_allowHalf&&within<m_iconSize*0.5f)return static_cast<double>(index)+0.5;
        return static_cast<double>(index+1);
    }
    void Rate::OnMouseMove(MouseEventArgs& args){if(!m_enabled)return;const double v=ValueAt(args.position);if(v!=m_hoverValue){m_hoverValue=v;InvalidateVisual();}}
    void Rate::OnMouseLeave(MouseEventArgs&){if(m_hoverValue>=0.0){m_hoverValue=-1.0;InvalidateVisual();}}
    void Rate::OnMouseDown(MouseEventArgs& args){if(!m_enabled)return;double v=ValueAt(args.position);if(m_allowClear&&v==m_value)v=0.0;SetValue(v);args.handled=true;}
    void Rate::OnKeyDown(KeyEventArgs& args)
    {
        if(!m_enabled)return;const double step=m_allowHalf?0.5:1.0;
        if(args.virtualKey==VK_LEFT||args.virtualKey==VK_DOWN){SetValue(m_value-step);args.handled=true;}
        else if(args.virtualKey==VK_RIGHT||args.virtualKey==VK_UP){SetValue(m_value+step);args.handled=true;}
    }
    Size Rate::MeasureOverride(const Size& availableSize)
    {return{LKT::Min(availableSize.width,static_cast<float>(m_count)*m_iconSize+static_cast<float>(m_count-1)*m_gap),LKT::Min(availableSize.height,m_iconSize+4.0f)};}
    void Rate::OnRender(RenderContext& context)
    {
        const double display=m_hoverValue>=0.0?m_hoverValue:m_value;
        Color active=ResolveThemeColor(ThemeColorRole::Warning,Color::FromRgb(250,173,20));
        Color empty=ResolveThemeColor(ThemeColorRole::MutedText,Color::FromRgb(100,116,139));empty.a=0.45f;if(!m_enabled){active.a*=0.45f;empty.a*=0.45f;}
        float x=Bounds().x;
        for(int i=0;i<m_count;++i)
        {
            Rect r{x,Bounds().y+(Bounds().height-m_iconSize)*0.5f,m_iconSize,m_iconSize};Icon::DrawNamed(context,m_icon,r,empty);
            const double fill=display-static_cast<double>(i);
            if(fill>=1.0)Icon::DrawNamed(context,m_icon,r,active);
            else if(fill>0.0){Rect clip=r;clip.width*=static_cast<float>(fill);context.PushClip(clip);Icon::DrawNamed(context,m_icon,r,active);context.PopClip();}
            x+=m_iconSize+m_gap;
        }
    }

    // ---------------------------------------------------------------------
    // Popover
    // ---------------------------------------------------------------------
    Popover::Popover(){SetFocusable(false);}
    Popover::~Popover()
    {
        // Window owns and destroys popup content. Do not post an asynchronous
        // popup-close message from an owner destructor; Window tears down the
        // popup independently and clears the owner pointer during shutdown.
    }
    bool Popover::IsOpen() const noexcept{return OwningWindow()&&OwningWindow()->IsPopupOpenFor(this);}

    UIElement* Popover::BuildDefaultContent()
    {
        const Color surface=ResolveThemeColor(ThemeColorRole::Surface,Color::FromRgb(30,41,59));
        const Color border=ResolveThemeColor(ThemeColorRole::Border,Color::FromRgb(71,85,105));
        const float arrowSpace=m_arrow?8.0f:0.0f;
        const bool onTop=m_placement==PopoverPlacement::Top||m_placement==PopoverPlacement::TopLeft||m_placement==PopoverPlacement::TopRight;
        const bool onBottom=m_placement==PopoverPlacement::Bottom||m_placement==PopoverPlacement::BottomLeft||m_placement==PopoverPlacement::BottomRight;
        const bool onLeft=m_placement==PopoverPlacement::Left||m_placement==PopoverPlacement::LeftTop||m_placement==PopoverPlacement::LeftBottom;

        Canvas* root=new Canvas();root->SetWidth(m_popupWidth);root->SetHeight(m_popupHeight);
        Border* card=new Border();card->SetBackColor(surface);card->SetBorderColor(border);card->SetBorderThickness(1.0f);card->SetCornerRadius(10.0f);card->SetPadding(Thickness(14.0f));
        float bodyX=0.0f,bodyY=0.0f,bodyW=m_popupWidth,bodyH=m_popupHeight;
        if(m_arrow)
        {
            if(onTop)bodyH-=arrowSpace;
            else if(onBottom){bodyY+=arrowSpace;bodyH-=arrowSpace;}
            else if(onLeft)bodyW-=arrowSpace;
            else{bodyX+=arrowSpace;bodyW-=arrowSpace;}
        }
        card->SetCanvasLeft(bodyX);card->SetCanvasTop(bodyY);card->SetWidth(bodyW);card->SetHeight(bodyH);
        StackPanel* stack=new StackPanel();stack->SetSpacing(8.0f);card->AddChild(stack);
        if(!m_title.IsEmpty()){TextBlock* title=new TextBlock();title->SetText(m_title);title->SetFontSize(15.0f);title->SetForeground(ResolveThemeColor(ThemeColorRole::Text,Color::White()));title->SetHeight(24.0f);stack->AddChild(title);}
        TextBlock* body=new TextBlock();body->SetText(m_content);body->SetFontSize(13.0f);body->SetForeground(ResolveThemeColor(ThemeColorRole::MutedText,Color::FromRgb(148,163,184)));body->SetHeight(LKT::Max(28.0f,bodyH-54.0f));stack->AddChild(body);
        root->AddChild(card);

        if(m_arrow)
        {
            const wchar_t* arrowName = onTop ? L"TriangleDown" : (onBottom ? L"TriangleUp" : (onLeft ? L"TriangleRight" : L"TriangleLeft"));
            float ax=(m_popupWidth-12.0f)*0.5f,ay=(m_popupHeight-12.0f)*0.5f;
            if(onTop)ay=m_popupHeight-12.0f;else if(onBottom)ay=0.0f;else if(onLeft)ax=m_popupWidth-12.0f;else ax=0.0f;

            // The outline is a second shared SVG Icon layer. It deliberately uses
            // Theme.Border so the balloon arrow visually continues the card border.
            Icon* outline=new Icon();outline->SetIcon(arrowName);outline->SetIconSize(12.0f);outline->SetWidth(12.0f);outline->SetHeight(12.0f);outline->SetColor(border);outline->SetFilled(false);outline->SetStrokeWidth(2.0f);
            outline->SetCanvasLeft(ax);outline->SetCanvasTop(ay);root->AddChild(outline);
            Icon* arrow=new Icon();arrow->SetIcon(arrowName);arrow->SetIconSize(12.0f);arrow->SetWidth(12.0f);arrow->SetHeight(12.0f);arrow->SetColor(surface);arrow->SetFilled(true);arrow->SetStrokeWidth(0.0f);
            arrow->SetCanvasLeft(ax);arrow->SetCanvasTop(ay);root->AddChild(arrow);
        }
        return root;
    }

    Rect Popover::PopupRect() const noexcept
    {
        const Rect b=Bounds();const float gap=m_arrow?2.0f:6.0f;float x=b.x+(b.width-m_popupWidth)*0.5f,y=b.y-m_popupHeight-gap;
        switch(m_placement)
        {
        case PopoverPlacement::TopLeft:x=b.x;y=b.y-m_popupHeight-gap;break;case PopoverPlacement::TopRight:x=b.x+b.width-m_popupWidth;y=b.y-m_popupHeight-gap;break;
        case PopoverPlacement::Bottom:x=b.x+(b.width-m_popupWidth)*0.5f;y=b.y+b.height+gap;break;case PopoverPlacement::BottomLeft:x=b.x;y=b.y+b.height+gap;break;case PopoverPlacement::BottomRight:x=b.x+b.width-m_popupWidth;y=b.y+b.height+gap;break;
        case PopoverPlacement::Left:x=b.x-m_popupWidth-gap;y=b.y+(b.height-m_popupHeight)*0.5f;break;case PopoverPlacement::LeftTop:x=b.x-m_popupWidth-gap;y=b.y;break;case PopoverPlacement::LeftBottom:x=b.x-m_popupWidth-gap;y=b.y+b.height-m_popupHeight;break;
        case PopoverPlacement::Right:x=b.x+b.width+gap;y=b.y+(b.height-m_popupHeight)*0.5f;break;case PopoverPlacement::RightTop:x=b.x+b.width+gap;y=b.y;break;case PopoverPlacement::RightBottom:x=b.x+b.width+gap;y=b.y+b.height-m_popupHeight;break;
        default:break;
        }
        return{x,y,m_popupWidth,m_popupHeight};
    }

    void Popover::Open()
    {
        if(!CheckAccess()||!OwningWindow()||IsOpen())return;UIElement* popup=m_factory?m_factory(*this,m_factoryContext):BuildDefaultContent();if(!popup)return;
        if(OwningWindow()->ShowPopup(popup,PopupRect(),this,m_trigger==PopoverTrigger::Focus)){if(m_openChanged)m_openChanged(*this,true,m_openContext);}
    }
    void Popover::Close(){if(CheckAccess()&&IsOpen()&&OwningWindow()){OwningWindow()->ClosePopup();if(m_openChanged)m_openChanged(*this,false,m_openContext);}}
    UIElement* Popover::HitTest(Point point){return IsPointInsideVisualClip(point)?this:nullptr;}
    void Popover::OnMouseEnter(MouseEventArgs&){m_hovered=true;if(m_trigger==PopoverTrigger::Hover)Open();}
    void Popover::OnMouseLeave(MouseEventArgs&){m_hovered=false;InvalidateVisual();}
    void Popover::OnMouseDown(MouseEventArgs& args){if(m_trigger==PopoverTrigger::Click){if(IsOpen())Close();else Open();args.handled=true;}}
    void Popover::OnGotFocus(FocusEventArgs&){if(m_trigger==PopoverTrigger::Focus)Open();}
    void Popover::OnLostFocus(FocusEventArgs&){if(m_trigger==PopoverTrigger::Focus)Close();}
    void Popover::OnKeyDown(KeyEventArgs& args){if(args.virtualKey==VK_ESCAPE&&IsOpen()){Close();args.handled=true;}else if(args.virtualKey==VK_RETURN||args.virtualKey==VK_SPACE){if(IsOpen())Close();else Open();args.handled=true;}}
    Size Popover::MeasureOverride(const Size& availableSize)
    {
        if(ChildCount()==0)return{LKT::Min(availableSize.width,120.0f),LKT::Min(availableSize.height,40.0f)};UIElement* child=ChildAt(0);child->Measure(availableSize);return child->DesiredSize();
    }
    void Popover::ArrangeOverride(const Size&){if(ChildCount()>0&&ChildAt(0))ChildAt(0)->Arrange(Bounds());}
    void Popover::OnRender(RenderContext& context)
    {
        if(ChildCount()>0&&ChildAt(0))ChildAt(0)->Render(context);else{context.FillRoundedRectangle(Bounds(),8.0f,ResolveThemeColor(ThemeColorRole::Surface,Color::FromRgb(30,41,59)));context.DrawText(LKT::String(L"Popover"),Bounds(),14.0f,ResolveThemeColor(ThemeColorRole::Text,Color::White()),DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);}
    }

    // ---------------------------------------------------------------------
    // Timeline
    // ---------------------------------------------------------------------
    TimelineItem::TimelineItem(){SetFocusable(false);}
    Color TimelineItem::EffectiveDotColor() const noexcept{return m_dotColorExplicit?m_dotColor:ResolveThemeColor(ThemeColorRole::Accent,m_dotColor);}
    Size TimelineItem::MeasureOverride(const Size& availableSize)
    {
        float height=m_title.IsEmpty()?50.0f:66.0f;return{LKT::Min(availableSize.width,420.0f),LKT::Min(availableSize.height,height)};
    }
    void TimelineItem::OnRender(RenderContext& context)
    {
        const Rect b=Bounds();const Color text=ResolveThemeColor(ThemeColorRole::Text,Color::White());const Color muted=ResolveThemeColor(ThemeColorRole::MutedText,Color::FromRgb(148,163,184));
        if(!m_title.IsEmpty())context.DrawText(m_title,{b.x,b.y,b.width,22.0f},12.0f,muted,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        context.DrawText(m_text,{b.x,b.y+(m_title.IsEmpty()?0.0f:22.0f),b.width,LKT::Max(0.0f,b.height-(m_title.IsEmpty()?0.0f:22.0f))},14.0f,text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        if(m_loading)Icon::DrawNamed(context,L"Loading",{b.x+b.width-20.0f,b.y+2.0f,16,16},EffectiveDotColor(),static_cast<float>((::GetTickCount64()/10)%360));
    }

    Timeline::Timeline(){SetFocusable(false);}
    Timeline::~Timeline(){if(OwningWindow())OwningWindow()->UnregisterAnimationClient(this);}
    void Timeline::AttachToWindow(Window* window)
    {
        Window* previous=OwningWindow();
        if(previous&&previous!=window)previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if(window)window->RegisterAnimationClient(this);
    }
    void Timeline::OnMasterAnimationTick(unsigned long long)
    {
        // Timeline loading uses absolute clock rotation, so an occluded Timeline has no
        // per-frame logical work to perform. It resumes at the current phase when drawn.
        if (!WasRenderedInCurrentWindowPass()) return;
        for(LKT::usize i=0;i<ChildCount();++i)
        {
            TimelineItem* item=dynamic_cast<TimelineItem*>(ChildAt(i));
            if(item&&item->Loading()){InvalidateAnimationVisual();return;}
        }
    }
    TimelineItem* Timeline::ItemAtVisualIndex(LKT::usize visualIndex) const noexcept
    {
        if(visualIndex>=ChildCount())return nullptr;const LKT::usize source=m_reverse?ChildCount()-1-visualIndex:visualIndex;return dynamic_cast<TimelineItem*>(ChildAt(source));
    }
    Size Timeline::MeasureOverride(const Size& availableSize)
    {
        if(m_orientation==TimelineOrientation::Horizontal)
        {
            float width=0.0f,height=100.0f;for(LKT::usize i=0;i<ChildCount();++i){TimelineItem* item=ItemAtVisualIndex(i);if(!item)continue;item->Measure({260.0f,LKT::Max(0.0f,availableSize.height-34.0f)});width+=LKT::Max(140.0f,item->DesiredSize().width);height=LKT::Max(height,item->DesiredSize().height+34.0f);}return{LKT::Min(availableSize.width,width),LKT::Min(availableSize.height,height)};
        }
        float height=0.0f,width=240.0f;for(LKT::usize i=0;i<ChildCount();++i){TimelineItem* item=ItemAtVisualIndex(i);if(!item)continue;item->Measure({m_mode==TimelineMode::Alternate?availableSize.width*0.5f-34.0f:LKT::Max(0.0f,availableSize.width-44.0f),availableSize.height});height+=item->DesiredSize().height+(i?m_itemSpacing:0.0f);width=LKT::Max(width,item->DesiredSize().width+44.0f);}return{LKT::Min(availableSize.width,width),LKT::Min(availableSize.height,height)};
    }
    void Timeline::ArrangeOverride(const Size&)
    {
        if(ChildCount()==0)return;
        if(m_orientation==TimelineOrientation::Horizontal)
        {
            const float cell=Bounds().width/static_cast<float>(ChildCount());for(LKT::usize i=0;i<ChildCount();++i){TimelineItem* item=ItemAtVisualIndex(i);if(item)item->Arrange({Bounds().x+cell*static_cast<float>(i)+10.0f,Bounds().y+36.0f,LKT::Max(0.0f,cell-20.0f),LKT::Max(0.0f,Bounds().height-36.0f)});}return;
        }
        float y=Bounds().y;const float center=Bounds().x+Bounds().width*0.5f;
        for(LKT::usize i=0;i<ChildCount();++i)
        {
            TimelineItem* item=ItemAtVisualIndex(i);if(!item)continue;const float h=item->DesiredSize().height;
            if(m_mode==TimelineMode::Alternate)
            {const bool left=(i%2)==0;if(left)item->Arrange({Bounds().x,y,LKT::Max(0.0f,center-Bounds().x-28.0f),h});else item->Arrange({center+28.0f,y,LKT::Max(0.0f,Bounds().x+Bounds().width-center-28.0f),h});}
            else if(m_mode==TimelineMode::End)item->Arrange({Bounds().x,y,LKT::Max(0.0f,Bounds().width-44.0f),h});
            else item->Arrange({Bounds().x+44.0f,y,LKT::Max(0.0f,Bounds().width-44.0f),h});
            y+=h+m_itemSpacing;
        }
    }
    void Timeline::OnRender(RenderContext& context)
    {
        if(BackBrush())context.FillRectangle(Bounds(),*BackBrush());if(ChildCount()==0)return;const Color line=ResolveThemeColor(ThemeColorRole::Border,Color::FromRgb(71,85,105));
        if(m_orientation==TimelineOrientation::Horizontal)
        {
            const float y=Bounds().y+16.0f;context.DrawLine({Bounds().x+20.0f,y},{Bounds().x+Bounds().width-20.0f,y},line,2.0f);const float cell=Bounds().width/static_cast<float>(ChildCount());for(LKT::usize i=0;i<ChildCount();++i){TimelineItem* item=ItemAtVisualIndex(i);if(!item)continue;const float x=Bounds().x+cell*(static_cast<float>(i)+0.5f);context.FillRoundedRectangle({x-6,y-6,12,12},6,item->EffectiveDotColor());if(!item->IconName().IsEmpty())Icon::DrawNamed(context,item->IconName(),{x-7,y-7,14,14},Color::White());item->Render(context);}return;
        }
        float lineX=m_mode==TimelineMode::Alternate?Bounds().x+Bounds().width*0.5f:(m_mode==TimelineMode::End?Bounds().x+Bounds().width-20.0f:Bounds().x+20.0f);context.DrawLine({lineX,Bounds().y+8.0f},{lineX,Bounds().y+Bounds().height-8.0f},line,2.0f);
        for(LKT::usize i=0;i<ChildCount();++i){TimelineItem* item=ItemAtVisualIndex(i);if(!item)continue;const Rect r=item->Bounds();const float cy=r.y+14.0f;context.FillRoundedRectangle({lineX-6,cy-6,12,12},6,item->EffectiveDotColor());if(!item->IconName().IsEmpty())Icon::DrawNamed(context,item->IconName(),{lineX-7,cy-7,14,14},Color::White());item->Render(context);}
    }
}
