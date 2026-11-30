#pragma once

#include <LumaUI/UI/Grid.h>

namespace LUI
{
    class SplitterPanel final : public Grid
    {
    public:
        void SetPaneSize(float value) noexcept
        {
            const float size = value < 0.0f ? -1.0f : value;
            if (CheckAccess() && m_size != size)
            {
                m_size = size;
                InvalidateLayout();
            }
        }

        void SetDefaultSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_defaultSize = value < 0.0f ? -1.0f : value;
                if (m_size < 0.0f)
                    m_size = m_defaultSize;
                InvalidateLayout();
            }
        }

        void SetMinimumSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_min = value < 0.0f ? 0.0f : value;
                InvalidateLayout();
            }
        }

        void SetMaximumSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_max = value <= 0.0f ? 1000000.0f : value;
                InvalidateLayout();
            }
        }

        void SetResizable(bool value) noexcept
        {
            if (CheckAccess())
                m_resizable = value;
        }

        void SetCollapsible(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_collapsible = value;
                InvalidateVisual();
            }
        }

        void SetCollapsed(bool value) noexcept
        {
            if (CheckAccess() && m_collapsible && m_collapsed != value)
            {
                m_collapsed = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        float PaneSize() const noexcept
        {
            return m_size;
        }

        float DefaultSize() const noexcept
        {
            return m_defaultSize;
        }

        float MinimumSize() const noexcept
        {
            return m_min;
        }

        float MaximumSize() const noexcept
        {
            return m_max;
        }

        bool Resizable() const noexcept
        {
            return m_resizable;
        }

        bool Collapsible() const noexcept
        {
            return m_collapsible;
        }

        bool Collapsed() const noexcept
        {
            return m_collapsed;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;

    private:
        friend class Splitter; // Atomic pair-size commit before requesting layout.
        float m_size = -1.0f;
        float m_defaultSize = -1.0f;
        float m_min = 0.0f;
        float m_max = 1000000.0f;
        bool m_resizable = true;
        bool m_collapsible = false;
        bool m_collapsed = false;
    };
}
