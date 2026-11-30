#pragma once

#include <LumaUI/UI/FrameworkElement.h>
#include <LumaUI/UI/StackPanel.h>

namespace LUI
{
    class Separator final : public FrameworkElement
    {
    public:
        void SetOrientation(Orientation value) noexcept
        {
            if (CheckAccess())
            {
                m_orientation = value;
                InvalidateLayout();
            }
        }

        void SetColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_color = value;
                m_colorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetLineThickness(float value) noexcept
        {
            if (CheckAccess())
            {
                m_lineThickness = value < 1.0f ? 1.0f : value;
                InvalidateLayout();
            }
        }

        // Deprecated compatibility setters. Separator is visual-only from v1.16.2;
        // interactive pane resizing belongs exclusively to Splitter.
        void SetResizable(bool value) noexcept
        {
            (void)value;
        }

        void SetMinimumPaneSize(float value) noexcept
        {
            (void)value;
        }

        bool Resizable() const noexcept
        {
            return false;
        }

        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        bool FindResizeSiblings(UIElement*& before, UIElement*& after) const noexcept;
        Orientation m_orientation = Orientation::Horizontal;
        Color m_color = Color::FromRgb(71, 85, 105);
        bool m_colorExplicit = false;
        float m_lineThickness = 1.0f;
        float m_minimumPaneSize = 48.0f;
        bool m_resizable = false;
        bool m_dragging = false;
        bool m_hovered = false;
        Point m_dragStart{};
        UIElement* m_before = nullptr;
        UIElement* m_after = nullptr;
        float m_beforeStart = 0.0f;
        float m_afterStart = 0.0f;
    };
}
