#include <LumaUI/UI/FloatPanel.h>
#include "FloatPanelContent.h"
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <math.h>

namespace LUI
{
    FloatPanel::~FloatPanel()
    {
        if (OwningWindow())
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
    }

    void FloatPanel::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
        {
            previous->UnregisterAnimationClient(this);
            m_drawerRestoreFocus = nullptr;
            m_drawerFocusPending = false;
        }
        Panel::AttachToWindow(window);
        if (!window)
        {
            m_drawerAnimating = false;
            m_drawerProgress = m_open ? 1.0f : 0.0f;
        }
        else if (m_drawerAnimating)
        {
            window->RegisterAnimationClient(this);
        }
    }

    void FloatPanel::SetDrawerPlacement(FloatPanelDrawerPlacement value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_drawerPlacement = value;
        RefreshPlacement();
    }

    FloatPanelDrawerPlacement FloatPanel::DrawerPlacement() const noexcept
    {
        return m_drawerPlacement;
    }

    void FloatPanel::SetDrawerSize(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
        {
            return;
        }
        m_drawerSize = LKT::Clamp(value, 48.0f, 10000.0f);
        RefreshPlacement();
    }

    float FloatPanel::DrawerSize() const noexcept
    {
        return m_drawerSize;
    }

    void FloatPanel::SetDrawerDuration(unsigned int value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_drawerProgress = EvaluateDrawerProgress(::GetTickCount64());
        m_drawerFrom = m_drawerProgress;
        m_drawerStart = ::GetTickCount64();
        m_drawerDuration = value > 5000u ? 5000u : value;
        if (m_drawerAnimating && !m_drawerDuration)
        {
            FinishDrawerTransition();
        }
    }

    unsigned int FloatPanel::DrawerDuration() const noexcept
    {
        return m_drawerDuration;
    }

    void FloatPanel::SetDrawerMask(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_drawerMask = value;
            InvalidateVisual();
            InvalidateCursor();
        }
    }

    bool FloatPanel::DrawerMask() const noexcept
    {
        return m_drawerMask;
    }

    void FloatPanel::SetDrawerMaskClosable(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_drawerMaskClosable = value;
        }
    }

    bool FloatPanel::DrawerMaskClosable() const noexcept
    {
        return m_drawerMaskClosable;
    }

    void FloatPanel::SetDrawerKeyboard(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_drawerKeyboard = value;
        }
    }

    bool FloatPanel::DrawerKeyboard() const noexcept
    {
        return m_drawerKeyboard;
    }

    void FloatPanel::SetDrawerClosable(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_drawerClosable = value;
            InvalidateVisual();
            InvalidateCursor();
        }
    }

    bool FloatPanel::DrawerClosable() const noexcept
    {
        return m_drawerClosable;
    }

    void FloatPanel::SetDrawerMaskColor(const Color& value) noexcept
    {
        if (CheckAccess())
        {
            m_drawerMaskColor = value;
            InvalidateVisual();
        }
    }

    Color FloatPanel::DrawerMaskColor() const noexcept
    {
        return m_drawerMaskColor;
    }

    void FloatPanel::SetAfterOpenChangedHandler(AfterOpenChangedHandler handler, void* context) noexcept
    {
        m_afterOpenChanged = handler;
        m_afterOpenContext = context;
    }

    bool FloatPanel::IsPresented() const noexcept
    {
        return m_open || (IsModalPresentation() && (m_drawerAnimating || m_drawerProgress > 0.0f));
    }

    bool FloatPanel::IsDrawerAnimating() const noexcept
    {
        return m_drawerAnimating;
    }

    float FloatPanel::EvaluateDrawerProgress(unsigned long long now) const noexcept
    {
        if (!m_drawerAnimating || !m_drawerDuration)
        {
            return m_drawerProgress;
        }
        const unsigned long long elapsed = now >= m_drawerStart ? now - m_drawerStart : 0;
        const float t = LKT::Min(1.0f, static_cast<float>(elapsed) / static_cast<float>(m_drawerDuration));
        const float ease = t * t * (3.0f - 2.0f * t);
        return m_drawerFrom + ((m_open ? 1.0f : 0.0f) - m_drawerFrom) * ease;
    }

    float FloatPanel::DrawerProgress() const noexcept
    {
        return EvaluateDrawerProgress(::GetTickCount64());
    }

    void FloatPanel::SetDrawerOpen(bool value)
    {
        if (!CheckAccess() || m_open == value)
        {
            return;
        }
        CancelDrag();
        ResetAutoHide();
        m_drawerProgress = EvaluateDrawerProgress(::GetTickCount64());
        m_drawerFrom = m_drawerProgress;
        m_drawerStart = ::GetTickCount64();
        m_open = value;
        m_drawerPressedPart = 0;
        m_drawerHotPart = 0;
        Window* window = OwningWindow();
        if (window)
        {
            if (value)
            {
                BringToFront();
                window->BeginModalPanelFocus(this);
            }
            else
            {
                window->DeactivateFloatPanel(this);
            }
        }
        m_drawerAnimating = window && m_drawerDuration > 0u;
        if (m_drawerAnimating)
        {
            window->RegisterAnimationClient(this);
        }
        else
        {
            m_drawerProgress = value ? 1.0f : 0.0f;
        }
        RefreshStandardContent();
        NotifyPropertyChanged(L"IsOpen");
        // Callbacks may change state but must not delete the sender synchronously.
        if (m_openChanged)
        {
            m_openChanged(*this, value, m_openContext);
        }
        if (!m_drawerAnimating && m_open == value)
        {
            FinishDrawerTransition();
        }
    }

    void FloatPanel::FinishDrawerTransition()
    {
        m_drawerAnimating = false;
        m_drawerProgress = m_open ? 1.0f : 0.0f;
        Window* window = OwningWindow();
        if (window)
        {
            window->UnregisterAnimationClient(this);
        }
        RefreshPlacement();
        if (window)
        {
            window->FinishModalPanelFocus(this);
        }
        const bool state = m_open;
        if (m_afterOpenChanged)
        {
            m_afterOpenChanged(*this, state, m_afterOpenContext);
        }
    }

    void FloatPanel::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_drawerAnimating || !IsModalPresentation())
        {
            return;
        }
        m_drawerProgress = EvaluateDrawerProgress(now);
        if (now >= m_drawerStart && now - m_drawerStart >= m_drawerDuration)
        {
            FinishDrawerTransition();
            return;
        }
        Window* window = OwningWindow();
        // This local Arrange keeps hit tests, IME and child carets in the same
        // coordinate system as rendering; no full Window layout is done per tick.
        if (m_hasViewport && m_targetAvailable && window && window->IsVisible())
        {
            ArrangeInViewport(m_viewport);
            InvalidateVisual();
            InvalidateCursor();
        }
    }

    void FloatPanel::ArrangeDrawerInViewport(const Rect& viewport)
    {
        if (m_arranging)
        {
            return;
        }
        m_arranging = true;
        m_viewport = viewport;
        m_hasViewport = true;
        m_drawerProgress = EvaluateDrawerProgress(::GetTickCount64());
        Rect rect = viewport;
        const bool vertical = m_drawerPlacement == FloatPanelDrawerPlacement::Left ||
                              m_drawerPlacement == FloatPanelDrawerPlacement::Right;
        if (vertical)
        {
            rect.width = LKT::Min(viewport.width, m_drawerSize);
            rect.x = m_drawerPlacement == FloatPanelDrawerPlacement::Left
                         ? viewport.x - rect.width * (1.0f - m_drawerProgress)
                         : viewport.x + viewport.width - rect.width * m_drawerProgress;
        }
        else
        {
            rect.height = LKT::Min(viewport.height, m_drawerSize);
            rect.y = m_drawerPlacement == FloatPanelDrawerPlacement::Top
                         ? viewport.y - rect.height * (1.0f - m_drawerProgress)
                         : viewport.y + viewport.height - rect.height * m_drawerProgress;
        }
        EnsureStandardContent();
        Measure({rect.width, rect.height});
        m_layoutRect = rect;
        Arrange(rect);
        m_arranging = false;
    }

    Rect FloatPanel::DrawerMaskBounds() const noexcept
    {
        if (!m_targetRequired)
        {
            return m_viewport;
        }
        return m_attachmentClip;
    }

    void FloatPanel::DrawDrawerMask(RenderContext& context)
    {
        if (!IsModalPresentation() || !m_drawerMask || !IsPresented() || !m_targetAvailable)
        {
            return;
        }
        Color color = m_drawerMaskColor;
        color.a *= m_drawerProgress * Opacity();
        if (color.a > 0.001f)
        {
            context.FillRectangle(DrawerMaskBounds(), color);
        }
    }

    Rect FloatPanel::DrawerCloseBounds() const noexcept
    {
        if (!IsModalPresentation() || !m_drawerClosable)
        {
            return {};
        }
        const Rect r = Bounds();
        return {r.x + LKT::Max(0.0f, r.width - 44.0f), r.y + 6.0f, LKT::Min(36.0f, r.width), 36.0f};
    }

    int FloatPanel::DrawerPartAt(Point point) const noexcept
    {
        if (!IsModalPresentation() || !m_targetAvailable || !DrawerMaskBounds().Contains(point))
        {
            return 0;
        }
        if (m_drawerClosable && DrawerCloseBounds().Contains(point))
        {
            return 1;
        }
        if (m_drawerMask && m_drawerMaskClosable && !Bounds().Contains(point))
        {
            return 2;
        }
        return 0;
    }

    void FloatPanel::OnMouseLeave(MouseEventArgs&)
    {
        if (m_drawerHotPart)
        {
            m_drawerHotPart = 0;
            InvalidateVisual();
        }
    }

    bool FloatPanel::GetFocusVisual(Rect& rect, float& radius) const noexcept
    {
        if (!IsModalPresentation() || !m_drawerClosable)
        {
            return false;
        }
        rect = DrawerCloseBounds();
        radius = 4.0f;
        return true;
    }

    float FloatPanel::FocusVisualPadding() const noexcept
    {
        return 0.0f;
    }

    void FloatPanel::DrawDrawerHeader(RenderContext& context)
    {
        const Rect r = Bounds();
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(30, 30, 30));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(200, 200, 200));
        context.DrawText(m_title, {r.x + 16.0f, r.y, LKT::Max(0.0f, r.width - 70.0f), 48.0f}, 16.0f, text);
        context.DrawLine({r.x, r.y + 48.0f}, {r.x + r.width, r.y + 48.0f}, border, 1.0f);
        if (m_drawerClosable)
        {
            const Rect close = DrawerCloseBounds();
            if (m_drawerHotPart == 1 || m_drawerPressedPart == 1)
            {
                const Color hover =
                    ResolveThemeColor(m_drawerPressedPart == 1 && m_drawerHotPart == 1 ? ThemeColorRole::Selection
                                                                                       : ThemeColorRole::SurfaceHover,
                                      border);
                context.FillRoundedRectangle(close, 4.0f, hover);
            }
            Icon::DrawNamed(context, L"Close", {close.x + 10.0f, close.y + 10.0f, 16.0f, 16.0f}, text);
        }
    }
}
