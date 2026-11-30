#include <LumaUI/UI/Anchor.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Anchor::Anchor()
    {
        SetFocusable(false);
    }

    Anchor::~Anchor()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Anchor::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window)
            window->RegisterAnimationClient(this);
    }

    ScrollViewer* Anchor::ScrollHostFor(UIElement* element) const noexcept
    {
        UIElement* current = element;
        while (current)
        {
            ScrollViewer* scroll = dynamic_cast<ScrollViewer*>(current);
            if (scroll)
                return scroll;
            current = current->Parent();
        }
        return nullptr;
    }

    void Anchor::NavigateTo(AnchorItem* item)
    {
        if (!item || !OwningWindow() || item->TargetName().IsEmpty())
            return;
        UIElement* target = OwningWindow()->FindName(item->TargetName());
        if (!target)
            return;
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
            if (m_active)
                m_active->SetActive(false);
            m_active = item;
            m_active->SetActive(true);
            if (m_changed)
                m_changed(*this, m_active, m_context);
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
                if (movement < 0.0f)
                    movement = -movement;
                if (movement <= 0.5f)
                {
                    if (m_active != m_navigationLockItem)
                    {
                        if (m_active)
                            m_active->SetActive(false);
                        m_active = m_navigationLockItem;
                        m_active->SetActive(true);
                        if (m_changed)
                            m_changed(*this, m_active, m_context);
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
            if (!item || item->TargetName().IsEmpty() || !OwningWindow())
                continue;
            UIElement* target = OwningWindow()->FindName(item->TargetName());
            if (!target)
                continue;
            ScrollViewer* scroll = ScrollHostFor(target);
            if (!scroll)
                continue;
            const float offset = item->TargetOffset() >= 0.0f ? item->TargetOffset() : m_targetOffset;
            const float top = target->Bounds().y - scroll->Bounds().y - offset;
            if (top <= 8.0f && top > bestTop)
            {
                bestTop = top;
                best = item;
            }
            if (!best && i == 0)
                best = item;
        }
        if (best && best != m_active)
        {
            if (m_active)
                m_active->SetActive(false);
            m_active = best;
            m_active->SetActive(true);
            if (m_changed)
                m_changed(*this, m_active, m_context);
            InvalidateVisual();
        }
    }

    void Anchor::OnMasterAnimationTick(unsigned long long now)
    {
        if (now - m_lastTrackTick < 100)
            return;
        m_lastTrackTick = now;
        UpdateActiveFromScroll();
    }

    Size Anchor::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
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
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void Anchor::ArrangeOverride(const Size&)
    {
        float x = Bounds().x;
        float y = Bounds().y;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            if (m_direction == AnchorDirection::Vertical)
            {
                child->Arrange({x + 4.0f, y, LKT::Max(0.0f, Bounds().width - 4.0f), child->DesiredSize().height});
                y += child->DesiredSize().height;
            }
            else
            {
                child->Arrange({x, y, child->DesiredSize().width, Bounds().height});
                x += child->DesiredSize().width;
            }
        }
    }

    void Anchor::OnRender(RenderContext& context)
    {
        const Color line = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        if (m_direction == AnchorDirection::Vertical)
            context.DrawLine(
                {Bounds().x + 1.0f, Bounds().y}, {Bounds().x + 1.0f, Bounds().y + Bounds().height}, line, 1.0f);
        else
            context.DrawLine({Bounds().x, Bounds().y + Bounds().height - 1.0f},
                             {Bounds().x + Bounds().width, Bounds().y + Bounds().height - 1.0f},
                             line,
                             1.0f);
        if (m_showIndicator && m_active)
        {
            const Rect a = m_active->Bounds();
            const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
            if (m_direction == AnchorDirection::Vertical)
                context.FillRoundedRectangle(
                    {Bounds().x, a.y + 5.0f, 3.0f, LKT::Max(4.0f, a.height - 10.0f)}, 1.5f, accent);
            else
                context.FillRoundedRectangle(
                    {a.x + 6.0f, Bounds().y + Bounds().height - 3.0f, LKT::Max(4.0f, a.width - 12.0f), 3.0f},
                    1.5f,
                    accent);
        }
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(context);
        }
    }
}
