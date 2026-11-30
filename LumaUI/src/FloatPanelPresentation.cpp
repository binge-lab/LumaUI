#include <LumaUI/UI/FloatPanel.h>
#include "FloatPanelContent.h"
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <math.h>

namespace
{
    bool Top(LUI::FloatPanelPlacement p) noexcept
    {
        return p <= LUI::FloatPanelPlacement::TopRight;
    }

    bool Bottom(LUI::FloatPanelPlacement p) noexcept
    {
        return p >= LUI::FloatPanelPlacement::Bottom && p <= LUI::FloatPanelPlacement::BottomRight;
    }

    bool Left(LUI::FloatPanelPlacement p) noexcept
    {
        return p >= LUI::FloatPanelPlacement::Left && p <= LUI::FloatPanelPlacement::LeftBottom;
    }

    LUI::FloatPanelPlacement Opposite(LUI::FloatPanelPlacement p) noexcept
    {
        const int n = static_cast<int>(p);
        return static_cast<LUI::FloatPanelPlacement>((n / 3) % 2 == 0 ? n + 3 : n - 3);
    }

    LUI::Rect At(LUI::FloatPanelPlacement p, LUI::Rect b, LUI::Size s, float gap) noexcept
    {
        float x = b.x + (b.width - s.width) * 0.5f, y = b.y - s.height - gap;
        if (Bottom(p))
            y = b.y + b.height + gap;
        if (Top(p) || Bottom(p))
        {
            const int alignment = static_cast<int>(p) % 3;
            if (alignment == 1)
                x = b.x;
            else if (alignment == 2)
                x = b.x + b.width - s.width;
        }
        else
        {
            x = Left(p) ? b.x - s.width - gap : b.x + b.width + gap;
            y = b.y + (b.height - s.height) * 0.5f;
            const int alignment = static_cast<int>(p) % 3;
            if (alignment == 1)
                y = b.y;
            else if (alignment == 2)
                y = b.y + b.height - s.height;
        }
        return {x, y, s.width, s.height};
    }

    float OutsideArea(LUI::Rect r, LUI::Rect a) noexcept
    {
        const float w = LKT::Max(0.0f, LKT::Min(r.x + r.width, a.x + a.width) - LKT::Max(r.x, a.x));
        const float h = LKT::Max(0.0f, LKT::Min(r.y + r.height, a.y + a.height) - LKT::Max(r.y, a.y));
        return r.width * r.height - w * h;
    }
}

namespace LUI
{
    bool FloatPanel::IsModalPresentation() const noexcept
    {
        return m_mode == FloatPanelMode::Drawer || m_mode == FloatPanelMode::Dialog;
    }

    void FloatPanel::EnsureStandardContent()
    {
        if (!m_useStandardContent || m_standardContent || ChildCount() || m_refreshingContent)
        {
            return;
        }
        m_refreshingContent = true;
        m_standardContent = new FloatPanelContent(*this);
        if (!AddChild(m_standardContent))
        {
            // AddChild owns the supplied object even on allocation failure.
            m_standardContent = nullptr;
        }
        m_refreshingContent = false;
    }

    void FloatPanel::RefreshStandardContent()
    {
        if (m_refreshingContent)
        {
            return;
        }
        m_refreshingContent = true;
        if (m_standardContent)
        {
            m_standardContent->Update();
        }
        m_refreshingContent = false;
        RefreshPlacement();
    }

    bool FloatPanel::AllowsOpen()
    {
        if (m_opening || m_disabled)
        {
            return false;
        }
        m_opening = true;
        const bool allowed = !m_openingHandler || m_openingHandler(*this, m_openingContext);
        m_opening = false;
        return allowed && !m_disabled;
    }

    void FloatPanel::SetAnchorTarget(UIElement* target)
    {
        if (!CheckAccess() || target == this)
        {
            return;
        }
        if (m_open && m_mode == FloatPanelMode::Popover)
        {
            Close();
        }
        m_anchorTargetName.Clear();
        m_anchorTarget = target;
        m_anchorAvailable = false;
        m_triggerWasInside = false;
        m_triggerDismissed = false;
        SyncAnchorTarget();
        RefreshPlacement();
    }

    void FloatPanel::SetAnchorTargetName(const LKT::String& name)
    {
        if (!CheckAccess())
        {
            return;
        }
        if (m_open && m_mode == FloatPanelMode::Popover && OwningWindow())
        {
            Close();
        }
        m_anchorTarget = nullptr;
        m_anchorTargetName = name;
        m_anchorAvailable = false;
        m_triggerWasInside = false;
        m_triggerDismissed = false;
        SyncAnchorTarget();
        RefreshPlacement();
    }

    bool FloatPanel::AnchorContains(UIElement* element) const noexcept
    {
        for (UIElement* node = element; node; node = node->Parent())
        {
            if (node == m_anchorTarget)
            {
                return m_anchorTarget != nullptr;
            }
        }
        return false;
    }

    void FloatPanel::SyncAnchorTarget()
    {
        if (m_mode != FloatPanelMode::Popover || m_arranging)
        {
            return;
        }
        Window* window = OwningWindow();
        if (!window)
        {
            m_anchorAvailable = false;
            return;
        }
        if (!m_anchorTarget && !m_anchorTargetName.IsEmpty())
        {
            m_anchorTarget = window->FindName(m_anchorTargetName);
        }
        if (m_anchorDetached)
        {
            m_anchorDetached = false;
            if (m_open)
            {
                Close();
            }
        }
        const bool previous = m_anchorAvailable;
        m_anchorAvailable = m_anchorTarget && m_anchorTarget != this && m_anchorTarget->OwningWindow() == window;
        Rect visible = window->FloatPanelViewport();
        for (UIElement* node = m_anchorAvailable ? m_anchorTarget : nullptr; node; node = node->Parent())
        {
            if (node == this || node->Opacity() <= 0.001f || !node->IsInputEnabled() ||
                (node->Parent() && !node->Parent()->PresentsChild(node)))
            {
                m_anchorAvailable = false;
                break;
            }
            if (node == m_anchorTarget || node->ClipToBounds())
            {
                const Rect bounds = node->Bounds();
                const float x = LKT::Max(visible.x, bounds.x);
                const float y = LKT::Max(visible.y, bounds.y);
                visible = {x,
                           y,
                           LKT::Max(0.0f, LKT::Min(visible.x + visible.width, bounds.x + bounds.width) - x),
                           LKT::Max(0.0f, LKT::Min(visible.y + visible.height, bounds.y + bounds.height) - y)};
            }
        }
        m_anchorAvailable = m_anchorAvailable && visible.width > 0.0f && visible.height > 0.0f;
        if (!m_anchorAvailable)
        {
            if (m_open && previous)
            {
                Close();
            }
            return;
        }
        const Rect next = m_anchorTarget->Bounds();
        const bool changed = !previous || next.x != m_anchorRect.x || next.y != m_anchorRect.y ||
                             next.width != m_anchorRect.width || next.height != m_anchorRect.height;
        m_anchorRect = next;
        if (changed && m_open)
        {
            ArrangeInViewport(m_targetRequired ? m_viewport : window->FloatPanelViewport());
            InvalidateVisual();
        }
    }

    void FloatPanel::ArrangePopoverInViewport(const Rect& viewport)
    {
        if (m_arranging)
        {
            return;
        }
        m_arranging = true;
        m_viewport = viewport;
        m_hasViewport = true;
        const Rect available = WorkArea(viewport);
        EnsureStandardContent();
        const float width = LKT::Min(available.width, Width() >= 0.0f ? Width() : 300.0f);
        Measure({width, available.height});
        const Size size{LKT::Min(width, DesiredSize().width), LKT::Min(available.height, DesiredSize().height)};
        const float gap = m_arrow ? 8.0f : 6.0f;
        m_actualPlacement = m_placement;
        Rect rect = At(m_placement, m_anchorRect, size, gap);
        if (m_autoAdjust)
        {
            const FloatPanelPlacement opposite = Opposite(m_placement);
            const Rect alternative = At(opposite, m_anchorRect, size, gap);
            if (OutsideArea(alternative, available) < OutsideArea(rect, available))
            {
                m_actualPlacement = opposite;
                rect = alternative;
            }
        }
        rect.x = LKT::Clamp(rect.x, available.x, available.x + LKT::Max(0.0f, available.width - rect.width));
        rect.y = LKT::Clamp(rect.y, available.y, available.y + LKT::Max(0.0f, available.height - rect.height));
        m_layoutRect = rect;
        Arrange(rect);
        m_arranging = false;
    }

    void FloatPanel::ArrangeDialogInViewport(const Rect& viewport)
    {
        if (m_arranging)
        {
            return;
        }
        m_arranging = true;
        m_viewport = viewport;
        m_hasViewport = true;
        m_drawerProgress = EvaluateDrawerProgress(::GetTickCount64());
        const Rect available = WorkArea(viewport);
        EnsureStandardContent();
        const float width = LKT::Min(available.width, Width() >= 0.0f ? Width() : 560.0f);
        Measure({width, available.height});
        const float height = LKT::Min(available.height, DesiredSize().height);
        const Rect rect{available.x + (available.width - width) * 0.5f,
                        available.y + (available.height - height) * 0.5f,
                        width,
                        height};
        m_layoutRect = rect;
        Arrange(rect);
        m_arranging = false;
    }

    void FloatPanel::DrawPopoverArrow(RenderContext& context)
    {
        if (m_mode != FloatPanelMode::Popover || !m_arrow || !m_open || !m_anchorAvailable)
        {
            return;
        }
        const Rect body = Bounds();
        Rect arrow{};
        const wchar_t* icon = L"TriangleDown";
        if (Top(m_actualPlacement) || Bottom(m_actualPlacement))
        {
            const float x = LKT::Clamp(
                m_anchorRect.x + m_anchorRect.width * 0.5f - 6.0f, body.x, body.x + LKT::Max(0.0f, body.width - 12.0f));
            arrow = {x, Top(m_actualPlacement) ? body.y + body.height - 2.0f : body.y - 10.0f, 12.0f, 12.0f};
            icon = Top(m_actualPlacement) ? L"TriangleDown" : L"TriangleUp";
        }
        else
        {
            const float y = LKT::Clamp(m_anchorRect.y + m_anchorRect.height * 0.5f - 6.0f,
                                       body.y,
                                       body.y + LKT::Max(0.0f, body.height - 12.0f));
            arrow = {Left(m_actualPlacement) ? body.x + body.width - 2.0f : body.x - 10.0f, y, 12.0f, 12.0f};
            icon = Left(m_actualPlacement) ? L"TriangleRight" : L"TriangleLeft";
        }
        Color border = m_borderColorExplicit ? m_borderColor
                                             : ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(120, 120, 120));
        Color surface = BackBrush() ? BackColor() : ResolveThemeColor(ThemeColorRole::Surface, Color::White());
        border.a *= Opacity();
        surface.a *= Opacity();
        Icon::DrawNamed(context, icon, arrow, border);
        arrow.x += 1.0f;
        arrow.y += 1.0f;
        arrow.width -= 2.0f;
        arrow.height -= 2.0f;
        Icon::DrawNamed(context, icon, arrow, surface);
    }

    void FloatPanel::InvalidateConfirmation()
    {
        m_confirmPending = false;
        ++m_confirmationId;
        if (!m_confirmationId)
        {
            ++m_confirmationId;
        }
    }

    bool FloatPanel::Confirm()
    {
        if (!CheckAccess() || !m_confirmation || !IsInputEnabled() || m_confirmPending || m_confirming || m_okDisabled)
        {
            return false;
        }
        const unsigned long long token = ++m_confirmationId;
        m_confirming = true;
        const FloatPanelConfirmResult result =
            m_confirmHandler ? m_confirmHandler(*this, m_confirmContext) : FloatPanelConfirmResult::Close;
        m_confirming = false;
        if (!m_open || token != m_confirmationId)
        {
            return true;
        }
        if (result == FloatPanelConfirmResult::Close)
        {
            Close();
        }
        else if (result == FloatPanelConfirmResult::Pending)
        {
            m_confirmPending = true;
            RefreshStandardContent();
        }
        return true;
    }

    bool FloatPanel::Cancel()
    {
        if (!CheckAccess() || !m_confirmation || !m_open || m_confirmPending || m_confirming || !m_showCancel ||
            m_cancelDisabled || m_disabled)
        {
            return false;
        }
        Close();
        if (m_cancelHandler)
        {
            m_cancelHandler(*this, m_cancelContext);
        }
        return true;
    }

    bool FloatPanel::CompleteConfirm(unsigned long long token, bool close)
    {
        if (!CheckAccess() || !m_open || !m_confirmPending || token != m_confirmationId)
        {
            return false;
        }
        m_confirmPending = false;
        if (close)
        {
            Close();
        }
        else
        {
            RefreshStandardContent();
            if (OwningWindow() && m_standardContent && m_standardContent->InitialFocus())
            {
                OwningWindow()->FocusElement(m_standardContent->InitialFocus());
            }
        }
        return true;
    }

    void FloatPanel::InvokeAction()
    {
        if (CheckAccess() && IsInputEnabled() && !m_confirmPending && m_actionHandler)
        {
            m_actionHandler(*this, m_actionContext);
        }
    }

    void FloatPanel::SetDisabled(bool value)
    {
        if (!CheckAccess() || m_disabled == value)
        {
            return;
        }
        m_disabled = value;
        if (value)
        {
            Close();
        }
        RefreshStandardContent();
    }

    void FloatPanel::SetTrigger(FloatPanelTrigger value) noexcept
    {
        if (CheckAccess())
        {
            m_trigger = value;
            m_triggerWasInside = false;
            m_triggerDismissed = false;
            m_triggerOpenDue = m_triggerCloseDue = 0;
        }
    }

    void FloatPanel::SetTriggerDelays(unsigned int openDelay, unsigned int closeDelay) noexcept
    {
        if (CheckAccess())
        {
            m_triggerOpenDelay = openDelay > 10000u ? 10000u : openDelay;
            m_triggerCloseDelay = closeDelay > 10000u ? 10000u : closeDelay;
        }
    }

    void FloatPanel::SetClosable(bool value) noexcept
    {
        SetDrawerClosable(value);
        RefreshStandardContent();
    }

    void FloatPanel::SetAutoCloseDelay(unsigned int milliseconds) noexcept
    {
        if (CheckAccess())
        {
            m_autoCloseDelay = milliseconds;
            RestartAutoClose();
        }
    }

    void FloatPanel::RestartAutoClose() noexcept
    {
        if (CheckAccess())
        {
            m_autoCloseElapsed = 0;
            m_presentationTick = ::GetTickCount64();
            InvalidateVisual();
        }
    }

    float FloatPanel::AutoCloseRemaining() const noexcept
    {
        if (!m_autoCloseDelay)
        {
            return 1.0f;
        }
        return LKT::Max(0.0f, 1.0f - static_cast<float>(m_autoCloseElapsed) / static_cast<float>(m_autoCloseDelay));
    }

    void FloatPanel::TickPresentation(unsigned long long now,
                                      bool pointerInPanel,
                                      bool pointerInAnchor,
                                      bool focusInPanel,
                                      bool focusInAnchor,
                                      bool protectedInput,
                                      bool paused)
    {
        const bool wasOpen = m_open;
        const unsigned long long generation = m_confirmationId;
        const unsigned long long elapsed =
            m_presentationTick && now >= m_presentationTick ? now - m_presentationTick : 0;
        m_presentationTick = now;
        if (m_disabled)
        {
            return;
        }
        if (paused)
        {
            m_triggerOpenDue = m_triggerCloseDue = 0;
            return;
        }
        if (m_mode == FloatPanelMode::Popover && m_anchorAvailable)
        {
            const bool inside = m_trigger == FloatPanelTrigger::Focus ? focusInAnchor : pointerInAnchor;
            const bool keep = pointerInPanel || focusInPanel || protectedInput || inside;
            if (!keep)
            {
                m_triggerDismissed = false;
            }
            if (m_trigger == FloatPanelTrigger::Hover || m_trigger == FloatPanelTrigger::Focus)
            {
                if (!m_open && inside && !m_triggerDismissed)
                {
                    if (!m_triggerOpenDue)
                    {
                        m_triggerOpenDue = now + (m_trigger == FloatPanelTrigger::Hover ? m_triggerOpenDelay : 0);
                    }
                    if (now >= m_triggerOpenDue)
                    {
                        // Re-arm only after leaving if a conditional opening is denied.
                        m_triggerDismissed = true;
                        Open();
                    }
                }
                else
                {
                    m_triggerOpenDue = 0;
                }
                if (m_open && !keep)
                {
                    if (!m_triggerCloseDue)
                    {
                        m_triggerCloseDue = now + m_triggerCloseDelay;
                    }
                    if (now >= m_triggerCloseDue)
                    {
                        Close();
                        // Leaving the hover/focus region is not an explicit
                        // dismissal. The next genuine entry may open immediately.
                        m_triggerDismissed = false;
                    }
                }
                else
                {
                    m_triggerCloseDue = 0;
                }
            }
            m_triggerWasInside = inside;
        }
        if (!wasOpen || generation != m_confirmationId || !m_open || !m_autoCloseDelay || m_confirmPending ||
            protectedInput || focusInPanel || (m_pauseOnHover && pointerInPanel))
        {
            return;
        }
        const unsigned long long remaining =
            m_autoCloseElapsed < m_autoCloseDelay ? m_autoCloseDelay - m_autoCloseElapsed : 0;
        m_autoCloseElapsed = elapsed >= remaining ? m_autoCloseDelay : m_autoCloseElapsed + elapsed;
        if (m_autoCloseElapsed >= m_autoCloseDelay)
        {
            Close();
        }
        else if (m_showAutoCloseProgress)
        {
            InvalidateAnimationVisual();
        }
    }

    void FloatPanel::SetDescription(const LKT::String& value)
    {
        if (!CheckAccess() || m_description == value)
        {
            return;
        }
        m_description = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetOkText(const LKT::String& value)
    {
        if (!CheckAccess() || m_okText == value)
        {
            return;
        }
        m_okText = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetCancelText(const LKT::String& value)
    {
        if (!CheckAccess() || m_cancelText == value)
        {
            return;
        }
        m_cancelText = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetIcon(const LKT::String& value)
    {
        if (!CheckAccess() || m_contentIcon == value)
        {
            return;
        }
        m_contentIcon = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetIconColor(const Color& value)
    {
        if (!CheckAccess())
        {
            return;
        }
        m_contentIconColor = value;
        m_contentIconColorExplicit = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetActionText(const LKT::String& value)
    {
        if (!CheckAccess() || m_actionText == value)
        {
            return;
        }
        m_actionText = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetConfirmation(bool value)
    {
        if (!CheckAccess() || m_confirmation == value)
        {
            return;
        }
        m_confirmation = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetShowCancel(bool value)
    {
        if (!CheckAccess() || m_showCancel == value)
        {
            return;
        }
        m_showCancel = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetShowIcon(bool value)
    {
        if (!CheckAccess() || m_showIcon == value)
        {
            return;
        }
        m_showIcon = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetOkDanger(bool value)
    {
        if (!CheckAccess() || m_okDanger == value)
        {
            return;
        }
        m_okDanger = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetOkDisabled(bool value)
    {
        if (!CheckAccess() || m_okDisabled == value)
        {
            return;
        }
        m_okDisabled = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetCancelDisabled(bool value)
    {
        if (!CheckAccess() || m_cancelDisabled == value)
        {
            return;
        }
        m_cancelDisabled = value;
        m_useStandardContent = true;
        RefreshStandardContent();
    }

    void FloatPanel::SetArrow(bool value) noexcept
    {
        if (!CheckAccess() || m_arrow == value)
        {
            return;
        }
        m_arrow = value;
        RefreshPlacement();
    }

    void FloatPanel::SetAutoAdjustOverflow(bool value) noexcept
    {
        if (!CheckAccess() || m_autoAdjust == value)
        {
            return;
        }
        m_autoAdjust = value;
        RefreshPlacement();
    }

    void FloatPanel::SetCloseOnOutsideClick(bool value) noexcept
    {
        if (!CheckAccess() || m_closeOnOutside == value)
        {
            return;
        }
        m_closeOnOutside = value;
        RefreshPlacement();
    }

    void FloatPanel::SetPauseOnHover(bool value) noexcept
    {
        if (!CheckAccess() || m_pauseOnHover == value)
        {
            return;
        }
        m_pauseOnHover = value;
        RefreshPlacement();
    }

    void FloatPanel::SetShowAutoCloseProgress(bool value) noexcept
    {
        if (!CheckAccess() || m_showAutoCloseProgress == value)
        {
            return;
        }
        m_showAutoCloseProgress = value;
        RefreshPlacement();
    }

    void FloatPanel::SetPlacement(FloatPanelPlacement value) noexcept
    {
        if (!CheckAccess() || m_placement == value)
        {
            return;
        }
        m_placement = value;
        RefreshStandardContent();
    }

    void FloatPanel::SetTone(FloatPanelTone value)
    {
        if (!CheckAccess() || m_tone == value)
        {
            return;
        }
        m_tone = value;
        RefreshStandardContent();
    }

    void FloatPanel::SetOkType(ButtonType value)
    {
        if (!CheckAccess() || m_okType == value)
        {
            return;
        }
        m_okType = value;
        RefreshStandardContent();
    }

    void FloatPanel::SetOpeningHandler(OpeningHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_openingHandler = handler;
            m_openingContext = context;
        }
    }

    void FloatPanel::SetConfirmHandler(ConfirmHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_confirmHandler = handler;
            m_confirmContext = context;
        }
    }

    void FloatPanel::SetCancelHandler(CancelHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_cancelHandler = handler;
            m_cancelContext = context;
        }
    }

    void FloatPanel::SetActionHandler(ActionHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_actionHandler = handler;
            m_actionContext = context;
        }
    }
}
