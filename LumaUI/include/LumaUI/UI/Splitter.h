#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/SplitterPanel.h>

namespace LUI
{
    enum class SplitterCollapsibleIconMode
    {
        Auto,
        Always,
        Never
    };

    class Splitter final : public Panel
    {
    public:
        void OnMouseCaptureLost() override;
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ResizeHandler)(
            Splitter& sender, int dividerIndex, float beforeSize, float afterSize, void* context);
        Splitter();
        ~Splitter() override;
        void AttachToWindow(Window* window) override;

        void SetOrientation(Orientation value) noexcept
        {
            if (CheckAccess() && m_orientation != value)
            {
                OnMouseCaptureLost();
                m_orientation = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetLazy(bool value) noexcept
        {
            if (CheckAccess() && m_lazy != value)
            {
                OnMouseCaptureLost();
                m_lazy = value;
            }
        }

        // DividerSize is the visual/layout seam thickness. Pointer hit-testing uses
        // a larger invisible target so a 1 DIP Ant-style divider stays easy to drag.
        void SetDividerSize(float value) noexcept
        {
            if (CheckAccess())
            {
                const float size = value < 1.0f ? 1.0f : value;
                if (m_dividerSize == size)
                    return;
                OnMouseCaptureLost();
                m_dividerSize = size;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetShowCollapsibleIcon(SplitterCollapsibleIconMode value) noexcept
        {
            if (CheckAccess())
            {
                m_collapsibleIconMode = value;
                InvalidateVisual();
            }
        }

        Orientation GetOrientation() const noexcept
        {
            return m_orientation;
        }

        bool Lazy() const noexcept
        {
            return m_lazy;
        }

        float DividerSize() const noexcept
        {
            return m_dividerSize;
        }

        SplitterCollapsibleIconMode ShowCollapsibleIcon() const noexcept
        {
            return m_collapsibleIconMode;
        }

        void SetResizeStartHandler(ResizeHandler handler, void* context = nullptr) noexcept
        {
            m_resizeStart = handler;
            m_resizeStartContext = context;
        }

        void SetResizeHandler(ResizeHandler handler, void* context = nullptr) noexcept
        {
            m_resize = handler;
            m_resizeContext = context;
        }

        void SetResizeEndHandler(ResizeHandler handler, void* context = nullptr) noexcept
        {
            m_resizeEnd = handler;
            m_resizeEndContext = context;
        }

        void ResetDivider(int dividerIndex);
        UIElement* HitTest(Point point) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        SplitterPanel* PaneAt(int index) const noexcept;
        int DividerAt(Point point) const noexcept;
        Rect DividerRect(int dividerIndex) const noexcept;
        Rect DividerHitRect(int dividerIndex) const noexcept;
        Rect CollapseButtonRect(int dividerIndex, bool beforePane) const noexcept;
        bool CollapseButtonAt(Point point, int& dividerIndex, bool& beforePane) const noexcept;
        bool ShouldShowCollapseButtons(int dividerIndex) const noexcept;
        bool DividerResizable(int dividerIndex) const noexcept;
        float ClampDividerDelta(int dividerIndex, float delta) const noexcept;
        void ApplyDividerDelta(int dividerIndex, float delta, bool raiseEvent);
        bool IsDragCurrent() const noexcept;
        bool DragGeometryMatches() const noexcept;
        void StopDrag() noexcept;
        Orientation m_orientation = Orientation::Horizontal;
        // Lazy drag previews immediately and commits only on left-button release.
        // False preserves explicit live resizing.
        bool m_lazy = true;
        float m_dividerSize = 1.0f;
        float m_dividerHitSize = 8.0f;
        SplitterCollapsibleIconMode m_collapsibleIconMode = SplitterCollapsibleIconMode::Auto;
        int m_hoverDivider = -1;
        int m_hoverCollapseDivider = -1;
        bool m_hoverCollapseBefore = false;
        int m_dragDivider = -1;
        Point m_dragStart{};
        float m_dragBeforeStart = 0.0f;
        float m_dragAfterStart = 0.0f;
        float m_previewDelta = 0.0f;
        float m_committedDelta = 0.0f;
        float m_expectedBeforeSize = -1.0f;
        float m_expectedAfterSize = -1.0f;
        Rect m_dragBounds{};
        Rect m_dragDividerBounds{};
        SplitterPanel* m_dragBeforePane = nullptr; // Borrowed for gesture identity.
        SplitterPanel* m_dragAfterPane = nullptr;
        LKT::usize m_dragChildCount = 0;
        ResizeHandler m_resizeStart = nullptr;
        void* m_resizeStartContext = nullptr;
        ResizeHandler m_resize = nullptr;
        void* m_resizeContext = nullptr;
        ResizeHandler m_resizeEnd = nullptr;
        void* m_resizeEndContext = nullptr;
    };
}
