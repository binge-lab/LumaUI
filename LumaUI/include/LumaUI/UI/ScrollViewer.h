#pragma once

#include <LumaUI/UI/FrameworkElement.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class RenderContext;

    class ScrollState final
    {
    public:
        void SetMetrics(float viewport, float extent) noexcept;
        bool SetOffset(float value) noexcept;

        bool ScrollBy(float delta) noexcept
        {
            return SetOffset(m_offset + delta);
        }

        float Offset() const noexcept
        {
            return m_offset;
        }

        float Viewport() const noexcept
        {
            return m_viewport;
        }

        float Extent() const noexcept
        {
            return m_extent;
        }

        float MaxOffset() const noexcept;
        float ThumbSize(float trackSize) const noexcept;
        float ThumbOffset(float trackSize) const noexcept;

    private:
        float m_viewport = 0.0f;
        float m_extent = 0.0f;
        float m_offset = 0.0f;
    };

    // Shared non-template overlay scrollbar controller used by all scrolling controls.
    // Scrollbars are painted over content, appear while the pointer is within the host,
    // and support direct thumb dragging without reserving layout space.
    class OverlayScrollBars final
    {
    public:
        void SetBounds(const Rect& bounds) noexcept
        {
            m_bounds = bounds;
        }

        void SetStates(ScrollState* horizontal, ScrollState* vertical) noexcept
        {
            m_horizontal = horizontal;
            m_vertical = vertical;
        }

        void SetPointerWithin(bool value) noexcept
        {
            m_pointerWithin = value;
        }

        bool PointerWithin() const noexcept
        {
            return m_pointerWithin;
        }

        bool IsDragging() const noexcept
        {
            return m_dragHorizontal || m_dragVertical;
        }

        bool IsInteractiveAt(Point point) const noexcept;
        bool OnMouseDown(Point point) noexcept;
        bool OnMouseMove(Point point) noexcept;
        bool OnMouseUp() noexcept;
        void Draw(RenderContext& context) const;
        void Draw(RenderContext& context, const Color& trackColor, const Color& thumbColor) const;

        void SetThickness(float value) noexcept
        {
            m_thickness = value < 3.0f ? 3.0f : value;
        }

        float Thickness() const noexcept
        {
            return m_thickness;
        }

    private:
        Rect VerticalThumbRect() const noexcept;
        Rect HorizontalThumbRect() const noexcept;

        bool Visible() const noexcept
        {
            return m_pointerWithin || IsDragging();
        }

        Rect m_bounds{};
        ScrollState* m_horizontal = nullptr;
        ScrollState* m_vertical = nullptr;
        bool m_pointerWithin = false;
        bool m_dragHorizontal = false;
        bool m_dragVertical = false;
        Point m_dragStart{};
        float m_dragStartOffset = 0.0f;
        float m_thickness = 8.0f;
        float m_inset = 3.0f;
    };

    class ScrollViewer final : public FrameworkElement
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        ScrollViewer();
        ~ScrollViewer() override;

        // Takes ownership of content.
        UIElement* SetContent(UIElement* content);

        UIElement* Content() const noexcept
        {
            return m_content;
        }

        void SetVerticalOffset(float value);
        void SetHorizontalOffset(float value);

        float VerticalOffset() const noexcept
        {
            return m_vertical.Offset();
        }

        float HorizontalOffset() const noexcept
        {
            return m_horizontal.Offset();
        }

        void SetShowScrollBars(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showScrollBars = value;
                InvalidateVisual();
            }
        }

        bool ShowScrollBars() const noexcept
        {
            return m_showScrollBars;
        }

        void SetHorizontalScrollEnabled(bool value) noexcept;

        bool HorizontalScrollEnabled() const noexcept
        {
            return m_horizontalScrollEnabled;
        }

        UIElement* HitTest(Point point) override;
        UIElement* FindName(const LKT::String& name) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        void AttachToWindow(Window* window) override;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;

        LKT::usize AutomationChildCount() const noexcept override
        {
            return m_content ? 1 : 0;
        }

        UIElement* AutomationChildAt(LKT::usize index) const noexcept override
        {
            return index == 0 ? m_content : nullptr;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void UpdateMetrics();
        void SyncOverlay() noexcept;

        UIElement* m_content = nullptr;
        ScrollState m_vertical;
        ScrollState m_horizontal;
        OverlayScrollBars m_overlay;
        bool m_showScrollBars = true;
        bool m_horizontalScrollEnabled = true;
        float m_wheelStep = 48.0f;
    };
}
