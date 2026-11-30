#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/TimelineItem.h>

namespace LUI
{
    enum class TimelineMode
    {
        Start,
        Alternate,
        End
    };
    enum class TimelineOrientation
    {
        Vertical,
        Horizontal
    };

    class Timeline final : public Panel
    {
    public:
        Timeline();
        ~Timeline() override;
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

        void SetMode(TimelineMode value) noexcept
        {
            if (CheckAccess())
            {
                m_mode = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetOrientation(TimelineOrientation value) noexcept
        {
            if (CheckAccess())
            {
                m_orientation = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetReverse(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_reverse = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetItemSpacing(float value) noexcept
        {
            if (CheckAccess())
            {
                m_itemSpacing = value < 8.0f ? 8.0f : value;
                InvalidateLayout();
            }
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        TimelineItem* ItemAtVisualIndex(LKT::usize visualIndex) const noexcept;
        TimelineMode m_mode = TimelineMode::Start;
        TimelineOrientation m_orientation = TimelineOrientation::Vertical;
        bool m_reverse = false;
        float m_itemSpacing = 16.0f;
    };
}
