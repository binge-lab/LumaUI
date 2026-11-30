#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/FloatPanel.h>
#include "FloatPanelContent.h"

#include <LumaUI/Graphics/RenderContext.h>

namespace
{
    bool Inside(const LUI::UIElement* element, const LUI::UIElement* root) noexcept
    {
        for (const LUI::UIElement* node = element; node; node = node->Parent())
        {
            if (node == root)
                return true;
        }
        return false;
    }

    bool Covers(const LUI::Rect& cover, const LUI::Rect& target) noexcept
    {
        return cover.x <= target.x && cover.y <= target.y && cover.x + cover.width >= target.x + target.width &&
               cover.y + cover.height >= target.y + target.height;
    }
}

namespace LUI
{
    FloatPanel* Window::AddFloatPanel(FloatPanel* panel)
    {
        if (!CheckAccess() || !panel || panel->Parent() || panel->OwningWindow())
            return nullptr;
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            if (m_floatPanels.At(i) == panel)
                return nullptr;
        }
        if (!m_floatPanels.Add(panel))
            return nullptr;
        panel->AttachToWindow(this);
        if (panel->Mode() == FloatPanelMode::Popover)
        {
            panel->SyncAnchorTarget();
        }
        if (panel->HasPlacementTarget())
            panel->SyncPlacementTarget();
        else
            panel->ArrangeInViewport(FloatPanelViewport());
        m_bindings.RefreshAll();
        if (panel->IsModalPresentation() && panel->IsOpen())
        {
            BeginModalPanelFocus(panel);
            FinishModalPanelFocus(panel);
        }
        Invalidate();
        RequestPointerRefresh();
        return panel;
    }

    LKT::usize Window::FloatPanelCount() const noexcept
    {
        return m_floatPanels.Count();
    }

    FloatPanel* Window::FloatPanelAt(LKT::usize index) const noexcept
    {
        return index < m_floatPanels.Count() ? static_cast<FloatPanel*>(m_floatPanels.At(index)) : nullptr;
    }

    bool Window::BringFloatPanelToFront(FloatPanel* panel)
    {
        if (!CheckAccess() || !panel)
            return false;
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            if (m_floatPanels.At(i) != panel)
                continue;
            if (i + 1 == m_floatPanels.Count())
                return true;
            // Reorder in-place: no allocation can fail halfway through a gesture.
            for (LKT::usize j = i + 1; j < m_floatPanels.Count(); ++j)
                m_floatPanels.SetAt(j - 1, m_floatPanels.At(j));
            m_floatPanels.SetAt(m_floatPanels.Count() - 1, panel);
            Invalidate();
            RequestPointerRefresh();
            return true;
        }
        return false;
    }

    Rect Window::FloatPanelViewport() const noexcept
    {
        RECT client{};
        if (!m_hwnd || !::GetClientRect(m_hwnd, &client))
            return {};
        const float width = LKT::Max(0.0f, PixelsToDip(static_cast<float>(client.right - client.left)));
        const float height = LKT::Max(0.0f, PixelsToDip(static_cast<float>(client.bottom - client.top)));
        const float top = LKT::Min(height, m_customCaption ? m_captionHeight : 0.0f);
        return {0.0f, top, width, height - top};
    }

    void Window::ArrangeFloatPanels()
    {
        const Rect viewport = FloatPanelViewport();
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel->Mode() == FloatPanelMode::Popover)
            {
                panel->SyncAnchorTarget();
            }
            if (panel->HasPlacementTarget())
            {
                panel->SyncPlacementTarget();
                if (panel->m_targetAvailable && panel->IsPresented())
                    panel->ArrangeInViewport(panel->m_viewport);
            }
            else if (panel->IsPresented())
                panel->ArrangeInViewport(viewport);
        }
    }

    void Window::UpdateFloatPanelAutoHide(ULONGLONG now)
    {
        if (!m_hwnd || !CheckAccess())
            return;
        UpdateFloatPanelPresentations(now);
        // Zero-duration close can finish inside a popup command. Retry focus only
        // after its posted dismissal, never delete that popup during its callback.
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel && panel->m_drawerFocusPending && !m_popup)
            {
                FinishModalPanelFocus(panel);
            }
        }
        bool needed = false;
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel->HasPlacementTarget())
                panel->SyncPlacementTarget();
            if (panel->IsPresented() && panel->AutoHide())
            {
                needed = true;
                break;
            }
        }
        if (!needed)
            return;
        POINT screen{};
        const bool cursorValid = ::GetCursorPos(&screen) != FALSE;
        const bool overHost = cursorValid && ::WindowFromPoint(screen) == m_hwnd;
        const Point point = cursorValid ? ScreenPixelToClientDip(screen) : Point{};
        const bool pressed =
            ((::GetAsyncKeyState(VK_LBUTTON) | ::GetAsyncKeyState(VK_RBUTTON) | ::GetAsyncKeyState(VK_MBUTTON)) &
             0x8000) != 0;
        const bool paused = !cursorValid || !IsVisible() || ::IsIconic(m_hwnd) || m_inSizeMove ||
                            m_frostedOutlineRegionApplied || TopModalPanel() || ::GetCapture() != nullptr || pressed;
        // Re-hit once in Z-order. A hidden/covered strip cannot open through another
        // FloatPanel, an external HWND, or an unrelated PopupMenu.
        UIElement* hit = overHost && !m_popup ? HitTestFloatPanels(point) : nullptr;
        FloatPanel* hoveredPanel = nullptr;
        for (UIElement* node = hit; node; node = node->Parent())
        {
            hoveredPanel = dynamic_cast<FloatPanel*>(node);
            if (hoveredPanel)
                break;
        }
        FloatPanel* raise = nullptr;
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            const bool protectedInput =
                Inside(m_focused, panel) || Inside(m_captured, panel) || (m_popup && Inside(m_popupOwner, panel));
            bool pointerNearPanel = false;
            if (overHost && !m_popup && !paused)
            {
                if (panel->IsAutoHidden())
                    pointerNearPanel = hoveredPanel == panel && panel->AutoHideActivationRect().Contains(point);
                else
                    pointerNearPanel =
                        (!hoveredPanel || hoveredPanel == panel) && panel->AutoHideKeepOpenRect().Contains(point);
            }
            const FloatPanelAutoHideState before = panel->AutoHideState();
            panel->TickAutoHide(now, pointerNearPanel, protectedInput, paused);
            if (pointerNearPanel && before == FloatPanelAutoHideState::Hidden &&
                panel->AutoHideState() != FloatPanelAutoHideState::Hidden)
                raise = panel;
        }
        // Do not mutate the collection during the tick loop.
        if (raise)
            BringFloatPanelToFront(raise);
    }

    void Window::RenderFloatPanels(RenderContext& context)
    {
        const Rect viewport = FloatPanelViewport();
        // Refresh every attachment before evaluating later-sibling coverage.
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel && panel->Mode() == FloatPanelMode::Popover)
            {
                panel->SyncAnchorTarget();
            }
            if (panel && panel->HasPlacementTarget())
                panel->SyncPlacementTarget();
        }
        context.PushClip(viewport);
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel->HasPlacementTarget())
                panel->SyncPlacementTarget();
            if (!panel->IsPresented() || !panel->PlacementTargetAvailable())
                continue;
            bool occluded = false;
            for (LKT::usize j = i + 1; j < m_floatPanels.Count(); ++j)
            {
                Rect coverage{};
                if (FloatPanelAt(j)->ProvidesOpaqueCoverage(coverage) && Covers(coverage, panel->PresentationBounds()))
                {
                    occluded = true;
                    break;
                }
            }
            // Translucent, rounded and path-masked panels are deliberately not
            // treated as solid occluders. Hidden/covered animation states survive.
            // A drawer mask can cover much more than its own body. Even when a
            // later panel covers that body, the mask is still needed elsewhere.
            panel->DrawDrawerMask(context);
            if (!occluded)
            {
                panel->Render(context);
            }
        }
        context.PopClip();
    }

    UIElement* Window::HitTestFloatPanels(Point point) const noexcept
    {
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            FloatPanel* modal = TopModalPanel();
            if (modal && !IsInFloatingScope(panel, modal))
            {
                continue;
            }
            if (panel->Mode() == FloatPanelMode::Popover)
            {
                panel->SyncAnchorTarget();
            }
            if (panel->HasPlacementTarget())
                panel->SyncPlacementTarget();
            if (UIElement* hit = panel->HitTest(point))
                return hit;
        }
        return nullptr;
    }

    void Window::CollectFloatPanelFocus(LKT::PointerArray& elements) const
    {
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel->HasPlacementTarget())
                panel->SyncPlacementTarget();
            panel->CollectFocusable(elements);
        }
    }

    bool Window::ProcessFloatPanelAccessKey(wchar_t key)
    {
        if (FloatPanel* drawer = TopModalPanel())
        {
            return drawer->ProcessAccessKey(key);
        }
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            if (FloatPanelAt(i - 1)->ProcessAccessKey(key))
                return true;
        }
        return false;
    }

    void Window::ReleaseFloatPanelFocusOnPointerDown(UIElement* target)
    {
        if (!m_focused || (m_popup && Inside(target, m_popup)))
            return;
        for (UIElement* node = m_focused; node; node = node->Parent())
        {
            FloatPanel* panel = dynamic_cast<FloatPanel*>(node);
            if (panel && panel->AutoHideEffective() && !Inside(target, panel))
            {
                // Clicking an un-focusable page background also ends editing in
                // an auto-hide panel. Hover alone never steals keyboard focus.
                FocusElement(nullptr);
                return;
            }
        }
    }

    void Window::DeactivateFloatPanel(FloatPanel* panel)
    {
        if (!CheckAccess() || !panel)
            return;
        // Anchored children are logical descendants even though all floating
        // roots share Window ownership. Close them before their owner disappears.
        const LKT::usize count = m_floatPanels.Count();
        // Avoid the Windows RPC macro name "small" (#define small char).
        FloatPanel* stackSnapshot[64]{};
        FloatPanel** snapshot = count <= 64 ? stackSnapshot : new FloatPanel*[count];
        for (LKT::usize i = 0; i < count; ++i)
        {
            snapshot[i] = FloatPanelAt(i);
        }
        for (LKT::usize i = count; i > 0; --i)
        {
            FloatPanel* child = snapshot[i - 1];
            if (child && child != panel && child->Mode() == FloatPanelMode::Popover && child->IsOpen() &&
                IsInFloatingScope(child, panel))
            {
                child->Close();
            }
        }
        if (snapshot != stackSnapshot)
        {
            delete[] snapshot;
        }
        if (Inside(m_captured, panel))
        {
            CancelPointerCapture();
            if (::GetCapture() == m_hwnd)
                ::ReleaseCapture();
        }
        if (Inside(m_hovered, panel))
        {
            for (UIElement* node = m_hovered; node; node = node->Parent())
                node->SetPointerWithinInternal(false);
            m_hovered = nullptr;
            CancelToolTip();
        }
        if (Inside(m_focused, panel))
            FocusElement(nullptr);
        if (Inside(m_popupOwner, panel))
        {
            // Do not delete a PopupMenu while one of its commands is dispatching.
            // ClosePopup posts the generation-tagged dismissal. The panel and all
            // child controls stay alive until Window destruction.
            ClosePopup();
        }
        RequestPointerRefresh();
    }

    void Window::ClearFloatPanels() noexcept
    {
        // Destruction-only: normal UI commands use Close/Open to avoid deleting a
        // Button/Navigation sender from inside its own event dispatch stack.
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            m_floatPanels.SetAt(i, nullptr);
            if (panel)
            {
                panel->AttachToWindow(nullptr);
                delete panel;
            }
        }
        m_floatPanels.Clear();
    }

    LKT::usize Window::AutomationRootCount() const noexcept
    {
        if (m_popup)
            return 1;
        if (TopInteractivePopover() || TopModalPanel())
        {
            return 1;
        }
        LKT::usize count = m_content ? 1u : 0u;
        if (m_customCaption && m_captionContent)
            ++count;
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            if (FloatPanelAt(i)->IsInputEnabled())
                ++count;
        }
        return count;
    }

    UIElement* Window::AutomationRootAt(LKT::usize index) const noexcept
    {
        if (m_popup)
            return index == 0 ? m_popup : nullptr;
        if (FloatPanel* popover = TopInteractivePopover())
        {
            return index == 0 ? popover : nullptr;
        }
        if (FloatPanel* drawer = TopModalPanel())
        {
            return index == 0 ? drawer : nullptr;
        }
        if (m_customCaption && m_captionContent)
        {
            if (index == 0)
                return m_captionContent;
            --index;
        }
        if (m_content)
        {
            if (index == 0)
                return m_content;
            --index;
        }
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel->IsInputEnabled())
            {
                if (index == 0)
                    return panel;
                --index;
            }
        }
        return nullptr;
    }

    void Window::DetachPlacementTarget(UIElement* target) noexcept
    {
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel && panel->m_drawerRestoreFocus == target)
            {
                panel->m_drawerRestoreFocus = nullptr;
            }
            if (panel && panel->m_popoverRestoreFocus == target)
            {
                panel->m_popoverRestoreFocus = nullptr;
            }
            if (panel && panel->m_anchorTarget == target)
            {
                panel->m_anchorTarget = nullptr;
                panel->m_anchorAvailable = false;
                panel->m_anchorDetached = true;
                panel->InvalidateConfirmation();
                // Do not run layout or user callbacks from a target destructor.
                // The next presentation/layout pass closes this hidden panel.
                DeactivateFloatPanel(panel);
                Invalidate();
            }
            if (panel && panel->m_placementTarget == target)
            {
                panel->m_placementTarget = nullptr;
                panel->m_targetAvailable = false;
                panel->m_dragging = false;
                // Named attachments may bind again on the next layout. No lookup
                // or layout is performed inside a target's destructor.
                DeactivateFloatPanel(panel);
            }
        }
    }

    bool Window::PlacementTargetViewport(UIElement* target, Rect& viewport, Rect& clip) const noexcept
    {
        viewport = {};
        clip = {};
        if (!target || target->OwningWindow() != this)
            return false;
        viewport = target->Bounds();
        clip = FloatPanelViewport();
        const UIElement* child = target;
        for (const UIElement* node = target; node; child = node, node = node->Parent())
        {
            if (node->Opacity() <= 0.001f || node->Bounds().width <= 0.0f || node->Bounds().height <= 0.0f)
                return false;
            // Attachments to other floating panels are disallowed to avoid placement
            // cycles. A floating toolbar may contain arbitrary normal controls.
            if (dynamic_cast<const FloatPanel*>(node))
                return false;
            if (node != target && !node->PresentsChild(child))
                return false;
            if (node == target || node->ClipToBounds())
            {
                const Rect bounds = node->Bounds();
                const float left = LKT::Max(clip.x, bounds.x);
                const float top = LKT::Max(clip.y, bounds.y);
                const float right = LKT::Min(clip.x + clip.width, bounds.x + bounds.width);
                const float bottom = LKT::Min(clip.y + clip.height, bounds.y + bounds.height);
                clip = {left, top, LKT::Max(0.0f, right - left), LKT::Max(0.0f, bottom - top)};
            }
        }
        return clip.width > 0.0f && clip.height > 0.0f;
    }
}

namespace LUI
{
    void Window::DeactivateSubtree(UIElement* root, UIElement* fallback)
    {
        if (!CheckAccess() || !root)
        {
            return;
        }
        if (Inside(m_captured, root))
        {
            CancelPointerCapture();
            if (::GetCapture() == m_hwnd)
            {
                ::ReleaseCapture();
            }
        }
        if (Inside(m_hovered, root))
        {
            ClearPointerHoverState();
        }
        if (Inside(m_popupOwner, root))
        {
            ClosePopup();
        }
        if (Inside(m_focused, root))
        {
            FocusElement(nullptr);
            if (fallback && fallback->OwningWindow() == this && fallback->Focusable())
            {
                FocusElement(fallback);
            }
        }
        RequestPointerRefresh();
    }

    FloatPanel* Window::TopModalPanel() const noexcept
    {
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (panel && panel->IsModalPresentation() && panel->IsPresented() && panel->DrawerMask() &&
                !panel->HasPlacementTarget() && panel->PlacementTargetAvailable() && panel->Opacity() > 0.001f)
            {
                return panel;
            }
        }
        return nullptr;
    }

    bool Window::HandleFloatPanelEscape()
    {
        FloatPanel* modal = TopModalPanel();
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (!panel || !panel->IsPresented() || !panel->PlacementTargetAvailable() ||
                (modal && !IsInFloatingScope(panel, modal)))
            {
                continue;
            }
            if (panel->IsModalPresentation() || panel->Mode() == FloatPanelMode::Popover)
            {
                if (panel->KeyboardDismiss() && panel->IsOpen())
                {
                    panel->Close();
                }
                return true;
            }
        }
        return false;
    }

    void Window::BeginModalPanelFocus(FloatPanel* panel)
    {
        if (!panel || !panel->IsOpen() || !panel->IsModalPresentation())
        {
            return;
        }
        if (!Inside(m_focused, panel) && !panel->m_drawerRestoreFocus)
        {
            panel->m_drawerRestoreFocus = m_popup && m_popupOwner ? m_popupOwner : m_focused;
        }
        if (m_popup)
        {
            ClosePopup();
        }
        // Immediate blur prevents keys reaching the page during opening motion.
        FocusElement(nullptr);
    }

    void Window::FinishModalPanelFocus(FloatPanel* panel)
    {
        if (!panel)
        {
            return;
        }
        if (m_popup)
        {
            panel->m_drawerFocusPending = true;
            return;
        }
        panel->m_drawerFocusPending = false;
        if (panel->IsOpen() && panel->IsModalPresentation())
        {
            if (TopModalPanel() && TopModalPanel() != panel)
            {
                return;
            }
            if (!panel->PlacementTargetAvailable())
            {
                return;
            }
            LKT::PointerArray items;
            panel->CollectFocusable(items);
            // Prefer a body control; the panel itself is the keyboard close action.
            UIElement* candidate = items.Count() > 1 ? static_cast<UIElement*>(items.At(1)) : panel;
            if (panel->m_standardContent && panel->m_standardContent->InitialFocus())
            {
                candidate = panel->m_standardContent->InitialFocus();
            }
            FocusElement(candidate);
        }
        else
        {
            UIElement* previous = panel->m_drawerRestoreFocus;
            panel->m_drawerRestoreFocus = nullptr;
            if (previous && previous->OwningWindow() == this && (!m_focused || Inside(m_focused, panel)))
            {
                FocusElement(previous);
            }
        }
    }
}
