#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    bool Window::IsInFloatingScope(const UIElement* element, const FloatPanel* root) const noexcept
    {
        // Follow ordinary ancestors, then a Popover's logical anchor. The limit
        // rejects circular anchor chains rather than recursing forever.
        for (unsigned int depth = 0; element && depth < 64; ++depth)
        {
            if (element == root)
            {
                return true;
            }
            if (element->Parent())
            {
                element = element->Parent();
            }
            else
            {
                const FloatPanel* floating = dynamic_cast<const FloatPanel*>(element);
                element = floating && floating->Mode() == FloatPanelMode::Popover ? floating->AnchorTarget() : nullptr;
            }
        }
        return false;
    }

    FloatPanel* Window::TopInteractivePopover() const noexcept
    {
        FloatPanel* modal = TopModalPanel();
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (panel && panel->Mode() == FloatPanelMode::Popover && panel->IsInputEnabled() &&
                (!modal || IsInFloatingScope(panel, modal)) &&
                (panel->Confirmation() || IsInFloatingScope(m_focused, panel)))
            {
                return panel;
            }
        }
        return nullptr;
    }

    FloatPanel* Window::FindFloatPanelTrigger(UIElement* target) const noexcept
    {
        FloatPanel* modal = TopModalPanel();
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (panel && panel->Mode() == FloatPanelMode::Popover && panel->Trigger() == FloatPanelTrigger::Click &&
                !panel->Disabled() && panel->AnchorContains(target) && (!modal || IsInFloatingScope(target, modal)))
            {
                panel->SyncAnchorTarget();
                if (panel->m_anchorAvailable)
                {
                    return panel;
                }
            }
        }
        return nullptr;
    }

    bool Window::InvokeFloatPanelKey(WPARAM key, bool repeat, bool control, bool alt)
    {
        if (control || alt || (key != VK_RETURN && key != VK_SPACE))
        {
            return false;
        }
        if (FloatPanel* panel = FindFloatPanelTrigger(m_focused))
        {
            if (!repeat)
            {
                panel->Toggle();
            }
            return true;
        }
        return false;
    }

    void Window::DismissOutsideFloatPopovers(Point point)
    {
        // Reverse walk tolerates closing panels without deleting their objects.
        // Related nested popovers and menus are treated as the same interaction.
        UIElement* hit = HitTestInput(point);
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (!panel || panel->Mode() != FloatPanelMode::Popover || !panel->IsOpen() || !panel->CloseOnOutsideClick())
            {
                continue;
            }
            if (!IsInFloatingScope(hit, panel) && !panel->AnchorContains(hit) &&
                !(m_popup && IsInFloatingScope(m_popupOwner, panel)))
            {
                panel->Close();
            }
        }
    }

    void Window::UpdateFloatPanelPresentations(ULONGLONG now)
    {
        const LKT::usize count = m_floatPanels.Count();
        if (!count)
        {
            return;
        }
        // Opening/closing callbacks can reorder/add panels. Snapshot pointers so
        // each existing panel ticks once; hosted panels are never deleted by Close.
        // Avoid the Windows RPC macro name "small" (#define small char).
        FloatPanel* stackSnapshot[64]{};
        FloatPanel** snapshot = count <= 64 ? stackSnapshot : new FloatPanel*[count];
        for (LKT::usize i = 0; i < count; ++i)
        {
            snapshot[i] = FloatPanelAt(i);
        }
        POINT screen{};
        const bool valid = ::GetCursorPos(&screen) != FALSE;
        const bool overHost = valid && ::WindowFromPoint(screen) == m_hwnd;
        const Point point = valid ? ScreenPixelToClientDip(screen) : Point{};
        const bool paused = !IsVisible() || ::IsIconic(m_hwnd) || m_inSizeMove || m_frostedOutlineRegionApplied;
        for (LKT::usize i = 0; i < count; ++i)
        {
            FloatPanel* panel = snapshot[i];
            if (!panel)
            {
                continue;
            }
            if (panel->Mode() == FloatPanelMode::Popover)
            {
                panel->SyncAnchorTarget();
                if (!panel->IsOpen() && panel->Trigger() != FloatPanelTrigger::Hover &&
                    panel->Trigger() != FloatPanelTrigger::Focus)
                {
                    continue;
                }
            }
            else if (!panel->IsOpen() || panel->AutoCloseDelay() == 0)
            {
                // Fixed/free/snap/drawer panels without a deadline do not need
                // another input-tree hit test or a presentation timer update.
                continue;
            }
            FloatPanel* modal = TopModalPanel();
            const bool blocked = modal && !IsInFloatingScope(panel, modal);
            UIElement* hit = overHost ? HitTestInput(point) : nullptr;
            const bool anchorHover = !blocked && panel->AnchorContains(hit);
            bool panelHover = !blocked && IsInFloatingScope(hit, panel);
            if (!panelHover && overHost && !m_popup && panel->IsOpen() && panel->Mode() == FloatPanelMode::Popover &&
                !blocked && panel->m_anchorAvailable)
            {
                // Preserve a narrow bridge across the arrow/gap. Do not claim
                // arbitrary other panels or native windows as part of this one.
                const Rect a = panel->m_anchorRect;
                const Rect b = panel->Bounds();
                const float x = LKT::Min(a.x, b.x);
                const float y = LKT::Min(a.y, b.y);
                const Rect bridge{
                    x, y, LKT::Max(a.x + a.width, b.x + b.width) - x, LKT::Max(a.y + a.height, b.y + b.height) - y};
                FloatPanel* other = nullptr;
                for (UIElement* node = hit; node; node = node->Parent())
                {
                    if ((other = dynamic_cast<FloatPanel*>(node)) != nullptr)
                    {
                        break;
                    }
                }
                panelHover = (!other || other == panel) && bridge.Contains(point);
            }
            const bool focusInside = IsInFloatingScope(m_focused, panel);
            const bool anchorFocus = panel->AnchorContains(m_focused);
            const bool protectedInput =
                IsInFloatingScope(m_captured, panel) || (m_popup && IsInFloatingScope(m_popupOwner, panel));
            panel->TickPresentation(now,
                                    panelHover,
                                    anchorHover,
                                    focusInside,
                                    anchorFocus,
                                    protectedInput,
                                    paused || (blocked && panel->Mode() == FloatPanelMode::Popover));
        }
        if (snapshot != stackSnapshot)
        {
            delete[] snapshot;
        }
    }
}
