#include <LumaUI/UI/Timeline.h>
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
    Timeline::Timeline()
    {
        SetFocusable(false);
    }

    Timeline::~Timeline()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Timeline::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window)
            window->RegisterAnimationClient(this);
    }

    void Timeline::OnMasterAnimationTick(unsigned long long)
    {
        // Timeline loading uses absolute clock rotation, so an occluded Timeline has no
        // per-frame logical work to perform. It resumes at the current phase when drawn.
        if (!WasRenderedInCurrentWindowPass())
            return;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            TimelineItem* item = dynamic_cast<TimelineItem*>(ChildAt(i));
            if (item && item->Loading())
            {
                InvalidateAnimationVisual();
                return;
            }
        }
    }

    TimelineItem* Timeline::ItemAtVisualIndex(LKT::usize visualIndex) const noexcept
    {
        if (visualIndex >= ChildCount())
            return nullptr;
        const LKT::usize source = m_reverse ? ChildCount() - 1 - visualIndex : visualIndex;
        return dynamic_cast<TimelineItem*>(ChildAt(source));
    }

    Size Timeline::MeasureOverride(const Size& availableSize)
    {
        if (m_orientation == TimelineOrientation::Horizontal)
        {
            float width = 0.0f, height = 100.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                TimelineItem* item = ItemAtVisualIndex(i);
                if (!item)
                    continue;
                item->Measure({260.0f, LKT::Max(0.0f, availableSize.height - 34.0f)});
                width += LKT::Max(140.0f, item->DesiredSize().width);
                height = LKT::Max(height, item->DesiredSize().height + 34.0f);
            }
            return {LKT::Min(availableSize.width, width), LKT::Min(availableSize.height, height)};
        }
        float height = 0.0f, width = 240.0f;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            TimelineItem* item = ItemAtVisualIndex(i);
            if (!item)
                continue;
            item->Measure({m_mode == TimelineMode::Alternate ? availableSize.width * 0.5f - 34.0f
                                                             : LKT::Max(0.0f, availableSize.width - 44.0f),
                           availableSize.height});
            height += item->DesiredSize().height + (i ? m_itemSpacing : 0.0f);
            width = LKT::Max(width, item->DesiredSize().width + 44.0f);
        }
        return {LKT::Min(availableSize.width, width), LKT::Min(availableSize.height, height)};
    }

    void Timeline::ArrangeOverride(const Size&)
    {
        if (ChildCount() == 0)
            return;
        if (m_orientation == TimelineOrientation::Horizontal)
        {
            const float cell = Bounds().width / static_cast<float>(ChildCount());
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                TimelineItem* item = ItemAtVisualIndex(i);
                if (item)
                    item->Arrange({Bounds().x + cell * static_cast<float>(i) + 10.0f,
                                   Bounds().y + 36.0f,
                                   LKT::Max(0.0f, cell - 20.0f),
                                   LKT::Max(0.0f, Bounds().height - 36.0f)});
            }
            return;
        }
        float y = Bounds().y;
        const float center = Bounds().x + Bounds().width * 0.5f;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            TimelineItem* item = ItemAtVisualIndex(i);
            if (!item)
                continue;
            const float h = item->DesiredSize().height;
            if (m_mode == TimelineMode::Alternate)
            {
                const bool left = (i % 2) == 0;
                if (left)
                    item->Arrange({Bounds().x, y, LKT::Max(0.0f, center - Bounds().x - 28.0f), h});
                else
                    item->Arrange({center + 28.0f, y, LKT::Max(0.0f, Bounds().x + Bounds().width - center - 28.0f), h});
            }
            else if (m_mode == TimelineMode::End)
                item->Arrange({Bounds().x, y, LKT::Max(0.0f, Bounds().width - 44.0f), h});
            else
                item->Arrange({Bounds().x + 44.0f, y, LKT::Max(0.0f, Bounds().width - 44.0f), h});
            y += h + m_itemSpacing;
        }
    }

    void Timeline::OnRender(RenderContext& context)
    {
        if (BackBrush())
            context.FillRectangle(Bounds(), *BackBrush());
        if (ChildCount() == 0)
            return;
        const Color line = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        if (m_orientation == TimelineOrientation::Horizontal)
        {
            const float y = Bounds().y + 16.0f;
            context.DrawLine({Bounds().x + 20.0f, y}, {Bounds().x + Bounds().width - 20.0f, y}, line, 2.0f);
            const float cell = Bounds().width / static_cast<float>(ChildCount());
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                TimelineItem* item = ItemAtVisualIndex(i);
                if (!item)
                    continue;
                const float x = Bounds().x + cell * (static_cast<float>(i) + 0.5f);
                context.FillRoundedRectangle({x - 6, y - 6, 12, 12}, 6, item->EffectiveDotColor());
                if (!item->IconName().IsEmpty())
                    Icon::DrawNamed(context, item->IconName(), {x - 7, y - 7, 14, 14}, Color::White());
                item->Render(context);
            }
            return;
        }
        float lineX = m_mode == TimelineMode::Alternate
                          ? Bounds().x + Bounds().width * 0.5f
                          : (m_mode == TimelineMode::End ? Bounds().x + Bounds().width - 20.0f : Bounds().x + 20.0f);
        context.DrawLine({lineX, Bounds().y + 8.0f}, {lineX, Bounds().y + Bounds().height - 8.0f}, line, 2.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            TimelineItem* item = ItemAtVisualIndex(i);
            if (!item)
                continue;
            const Rect r = item->Bounds();
            const float cy = r.y + 14.0f;
            context.FillRoundedRectangle({lineX - 6, cy - 6, 12, 12}, 6, item->EffectiveDotColor());
            if (!item->IconName().IsEmpty())
                Icon::DrawNamed(context, item->IconName(), {lineX - 7, cy - 7, 14, 14}, Color::White());
            item->Render(context);
        }
    }
}
