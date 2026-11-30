#include <LumaUI/UI/Collapse.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaKit/Core/Utility.h>
#include <math.h>

namespace LUI
{
    Collapse::Collapse()
    {
        SetFocusable(false);
        SetClipToBounds(true);
    }

    CollapseItem* Collapse::AddItem(CollapseItem* item)
    {
        if (!CheckAccess() || !item || item->Parent() || item->OwningWindow() ||
            item->Key().IsEmpty() || FindItem(item->Key()))
        {
            return nullptr;
        }
        // AddChild deletes its argument on allocation failure. Reserve first to
        // maintain the public caller-owns-on-failure contract.
        item->SetParent(this);
        if (!Children().Add(item))
        {
            item->SetParent(nullptr);
            return nullptr;
        }
        if (m_accordion && item->IsExpanded())
        {
            for (LKT::usize i = 0; i + 1 < ChildCount(); ++i)
            {
                CollapseItem* other = dynamic_cast<CollapseItem*>(ChildAt(i));
                if (other && other->IsExpanded())
                {
                    item->m_expanded = false;
                    item->m_progress = 0.0f;
                    break;
                }
            }
        }
        item->AttachToWindow(OwningWindow());
        InvalidateLayout();
        InvalidateVisual();
        return item;
    }

    CollapseItem* Collapse::FindItem(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(i));
            if (item && item->Key() == key)
            {
                return item;
            }
        }
        return nullptr;
    }

    void Collapse::NotifyChange()
    {
        NotifyPropertyChanged(L"ActiveKeys");
        const LKT::String keys = ActiveKeys();
        if (m_change)
        {
            m_change(*this, keys, m_context);
        }
    }

    void Collapse::RequestExpanded(CollapseItem* item, bool expanded)
    {
        if (!CheckAccess() || m_updating || !item || item->Parent() != this || item->IsExpanded() == expanded)
        {
            return;
        }
        m_updating = true;
        if (expanded && m_accordion)
        {
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                CollapseItem* other = dynamic_cast<CollapseItem*>(ChildAt(i));
                if (other && other != item)
                {
                    other->ChangeExpanded(false);
                }
            }
        }
        item->ChangeExpanded(expanded);
        m_updating = false;
        NotifyChange();
    }

    bool Collapse::SetItemExpanded(const LKT::String& key, bool value)
    {
        CollapseItem* item = FindItem(key);
        if (!item || !CheckAccess() || m_updating)
        {
            return false;
        }
        RequestExpanded(item, value);
        return true;
    }

    LKT::String Collapse::ActiveKeys() const
    {
        LKT::String keys;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            const CollapseItem* item = dynamic_cast<const CollapseItem*>(ChildAt(i));
            if (item && item->IsExpanded())
            {
                if (!keys.IsEmpty())
                {
                    keys.Append(L"|");
                }
                keys.Append(item->Key());
            }
        }
        return keys;
    }

    bool Collapse::SetActiveKeys(const LKT::String& keys)
    {
        if (!CheckAccess() || m_updating)
        {
            return false;
        }
        const LKT::StringArray parts = LKT::StringUtil::Split(keys, L'|');
        LKT::usize requested = 0;
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            if (parts[i].IsEmpty())
            {
                continue;
            }
            if (!FindItem(parts[i]))
            {
                return false;
            }
            for (LKT::usize j = 0; j < i; ++j)
            {
                if (parts[i] == parts[j])
                {
                    return false;
                }
            }
            ++requested;
        }
        if (m_accordion && requested > 1)
        {
            return false;
        }
        m_updating = true;
        bool changed = false;
        // Close first so even item callbacks observe at most one active key.
        for (int pass = 0; pass < 2; ++pass)
        {
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(i));
                if (!item)
                {
                    continue;
                }
                bool wanted = false;
                for (LKT::usize j = 0; j < parts.Count(); ++j)
                {
                    wanted = wanted || item->Key() == parts[j];
                }
                if (wanted != (pass == 1) || wanted == item->IsExpanded())
                {
                    continue;
                }
                changed = true;
                item->ChangeExpanded(wanted);
            }
        }
        m_updating = false;
        if (changed)
        {
            NotifyChange();
        }
        return true;
    }

    void Collapse::SetAccordion(bool value)
    {
        if (!CheckAccess() || m_updating || m_accordion == value)
        {
            return;
        }
        m_accordion = value;
        if (value)
        {
            bool found = false;
            m_updating = true;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(i));
                if (item && item->IsExpanded())
                {
                    if (found)
                    {
                        item->ChangeExpanded(false);
                    }
                    found = true;
                }
            }
            m_updating = false;
        }
        NotifyChange();
    }

    bool Collapse::Accordion() const noexcept
    {
        return m_accordion;
    }

    void Collapse::SetChangeHandler(ChangeHandler handler, void* context) noexcept
    {
        m_change = handler;
        m_context = context;
    }

    void Collapse::AttachToWindow(Window* window)
    {
        Panel::AttachToWindow(window);
    }

    Size Collapse::MeasureOverride(const Size& available)
    {
        Size result{available.width, 0.0f};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            ChildAt(i)->Measure({available.width, 100000.0f});
            result.height += ChildAt(i)->DesiredSize().height;
            if (i)
            {
                result.height += m_spacing;
            }
        }
        return result;
    }

    void Collapse::ArrangeOverride(const Size& size)
    {
        float y = Bounds().y;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* item = ChildAt(i);
            const float remaining = LKT::Max(0.0f, Bounds().y + size.height - y);
            item->Arrange({Bounds().x, y, size.width, LKT::Min(remaining, item->DesiredSize().height)});
            y += item->DesiredSize().height + m_spacing;
        }
    }

    bool Collapse::FocusHeader(CollapseItem* from, int direction, bool endpoint)
    {
        const int count = static_cast<int>(ChildCount());
        int start = -1;
        for (int i = 0; i < count; ++i)
        {
            if (ChildAt(i) == from)
            {
                start = i;
                break;
            }
        }
        for (int step = 0; step < count; ++step)
        {
            const int index = endpoint ? (direction > 0 ? step : count - 1 - step)
                                       : (start + direction * (step + 1) + count * 2) % count;
            CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(index));
            if (item && item->CanToggle())
            {
                return item->Focus();
            }
        }
        return false;
    }

    void Collapse::SetGhost(bool value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_ghost = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    bool Collapse::Ghost() const noexcept
    {
        return m_ghost;
    }

    void Collapse::SetBordered(bool value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_bordered = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    bool Collapse::Bordered() const noexcept
    {
        return m_bordered;
    }

    void Collapse::SetCollapsible(CollapseTrigger value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_collapsible = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    CollapseTrigger Collapse::Collapsible() const noexcept
    {
        return m_collapsible;
    }

    void Collapse::SetExpandIconPlacement(CollapseArrowPlacement value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_arrowPlacement = value;
        InvalidateLayout();
        InvalidateVisual();
    }

    CollapseArrowPlacement Collapse::ExpandIconPlacement() const noexcept
    {
        return m_arrowPlacement;
    }

    void Collapse::SetHeaderHeight(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
        {
            return;
        }
        m_headerHeight = LKT::Clamp(value, 24.0f, 160.0f);
        InvalidateLayout();
        InvalidateVisual();
    }

    float Collapse::HeaderHeight() const noexcept
    {
        return m_headerHeight;
    }

    void Collapse::SetItemSpacing(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
        {
            return;
        }
        m_spacing = LKT::Clamp(value, 0.0f, 100.0f);
        InvalidateLayout();
        InvalidateVisual();
    }

    float Collapse::ItemSpacing() const noexcept
    {
        return m_spacing;
    }

    void Collapse::SetAnimationEnabled(bool value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_animationEnabled = value;
        if (!m_animationEnabled || !m_animationDuration)
        {
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                if (CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(i)))
                {
                    item->FinishAnimation();
                }
            }
        }

        InvalidateLayout();
        InvalidateVisual();
    }

    bool Collapse::AnimationEnabled() const noexcept
    {
        return m_animationEnabled;
    }

    void Collapse::SetAnimationDuration(unsigned int value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_animationDuration = value > 5000u ? 5000u : value;
        if (!m_animationEnabled || !m_animationDuration)
        {
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                if (CollapseItem* item = dynamic_cast<CollapseItem*>(ChildAt(i)))
                {
                    item->FinishAnimation();
                }
            }
        }

        InvalidateLayout();
        InvalidateVisual();
    }

    unsigned int Collapse::AnimationDuration() const noexcept
    {
        return m_animationDuration;
    }

    void Collapse::SetContentPadding(const Thickness& value) noexcept
    {
        if (!CheckAccess() || !isfinite(value.left) || !isfinite(value.top) ||
            !isfinite(value.right) || !isfinite(value.bottom))
        {
            return;
        }
        m_contentPadding = {LKT::Max(0.0f, value.left), LKT::Max(0.0f, value.top),
                            LKT::Max(0.0f, value.right), LKT::Max(0.0f, value.bottom)};
        InvalidateLayout();
        InvalidateVisual();
    }

    const Thickness& Collapse::ContentPadding() const noexcept
    {
        return m_contentPadding;
    }
}
