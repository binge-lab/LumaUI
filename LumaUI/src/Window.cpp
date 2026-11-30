#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Badge.h>
#include <LumaUI/Core/Application.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include "FrostedGlassBackdrop.h"
#include <LumaUI/Platform/Automation.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>
#include <windowsx.h>
#include <imm.h>
#include <Psapi.h>
#include <wchar.h>

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "Psapi.lib")

namespace
{
    bool EqualPixelRect(const RECT& a, const RECT& b) noexcept
    {
        return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
    }

    unsigned int QueryDpiFromWindow(HWND hwnd)
    {
        HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
        if (user32)
        {
            typedef UINT(WINAPI * GetDpiForWindowFn)(HWND);
            GetDpiForWindowFn getDpiForWindow =
                reinterpret_cast<GetDpiForWindowFn>(::GetProcAddress(user32, "GetDpiForWindow"));
            if (getDpiForWindow && hwnd)
            {
                const UINT dpi = getDpiForWindow(hwnd);
                if (dpi != 0)
                    return dpi;
            }
        }
        HWND dcWindow = hwnd;
        HDC dc = ::GetDC(dcWindow);
        if (!dc)
        {
            dcWindow = nullptr;
            dc = ::GetDC(nullptr);
        }
        unsigned int dpi = 96;
        if (dc)
        {
            const int value = ::GetDeviceCaps(dc, LOGPIXELSX);
            if (value > 0)
                dpi = static_cast<unsigned int>(value);
            ::ReleaseDC(dcWindow, dc);
        }
        return dpi;
    }

    void AdjustWindowRectForDpiCompat(RECT* rect, DWORD style, DWORD exStyle, unsigned int dpi)
    {
        HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
        if (user32)
        {
            typedef BOOL(WINAPI * AdjustWindowRectExForDpiFn)(LPRECT, DWORD, BOOL, DWORD, UINT);
            AdjustWindowRectExForDpiFn adjust =
                reinterpret_cast<AdjustWindowRectExForDpiFn>(::GetProcAddress(user32, "AdjustWindowRectExForDpi"));
            if (adjust && adjust(rect, style, FALSE, exStyle, dpi))
                return;
        }
        ::AdjustWindowRectEx(rect, style, FALSE, exStyle);
    }
}

namespace LUI
{
    Window::~Window()
    {
        m_captionChanged = nullptr;
        m_captionChangedContext = nullptr;
        CancelToolTip();
        ClearAccelerators();
        m_animations.Clear();
        m_bindings.Clear();
        FocusElement(nullptr);
        StopFrostedGlassWorker();
        DiscardDeviceResources();
        if (m_hwnd && ::IsWindow(m_hwnd) && m_frostCaptureExclusionActive)
            ApplyFrostCaptureExclusion(false);
        delete m_frostedGlass;
        m_frostedGlass = nullptr;
        if (m_hwnd && ::IsWindow(m_hwnd))
            ::DestroyWindow(m_hwnd);
        delete m_popup;
        m_popup = nullptr;
        m_popupOwner = nullptr;
        ClearBadges();
        ClearFloatPanels();
        UIElement* caption = m_captionContent;
        m_captionContent = nullptr;
        delete caption;
        delete m_content;
        m_content = nullptr;
    }

    bool Window::Create(const WindowOptions& options)
    {
        if (m_hwnd || !Application::Current() || !Application::Current()->D2DFactory() ||
            (m_captionContent && !options.customCaption))
            return false;
        m_bindings.SetOwner(this);
        m_animations.SetOwner(this);
        if (!RegisterWindowClass())
            return false;
        m_themeAccentExplicit = options.hasAccentColor;
        m_themeAccentOverride = options.accentColor;
        m_theme = CreateThemePalette(options.theme, m_themeAccentExplicit ? &m_themeAccentOverride : nullptr);
        m_backColorExplicit = !options.useThemeBack;
        m_backColor = options.useThemeBack ? m_theme.windowBack : options.backColor;
        m_title = options.title;
        m_customCaption = options.customCaption;
        m_captionHeight = options.captionHeight < 28.0f ? 28.0f : options.captionHeight;
        m_frostedGlassEnabled = options.frostedGlass;
        m_frostedGlassBlurRadius = options.frostedGlassBlurRadius < 0.0f ? 0.0f : options.frostedGlassBlurRadius;
        m_frostedGlassTint = options.frostedGlassTint;
        m_frostedGlassTintExplicit = !options.useThemeFrostedGlassTint;
        m_frostedGlassQuality = options.frostedGlassQuality;
        m_frostedGlassCacheMargin = options.frostedGlassCacheMargin < 0.0f ? 0.0f : options.frostedGlassCacheMargin;
        m_frostedGlassInteractiveFps =
            options.frostedGlassInteractiveFps > 60u ? 60u : options.frostedGlassInteractiveFps;
        m_frostedGlassPreferGpu = options.frostedGlassPreferGpu;
        m_frostedGlassMoveResizeMode = options.frostedGlassMoveResizeMode;
        m_frostedGlassOutlineThickness =
            options.frostedGlassOutlineThickness < 1.0f
                ? 1.0f
                : (options.frostedGlassOutlineThickness > 24.0f ? 24.0f : options.frostedGlassOutlineThickness);
        m_showFpsOverlay = options.showFpsOverlay;
        m_quitOnClose = options.quitOnClose;
        m_closeOnDeactivate = options.closeOnDeactivate;
        m_closeOnEscape = options.closeOnEscape;
        m_owner = options.owner;
        m_dpi = QueryDpiFromWindow(options.owner);

        DWORD style = options.style;
        if (m_customCaption)
            style &= ~static_cast<DWORD>(WS_CAPTION);
        RECT rect{
            0, 0, DipToPixels(static_cast<float>(options.width)), DipToPixels(static_cast<float>(options.height))};
        if (!m_customCaption)
            AdjustWindowRectForDpiCompat(&rect, style, options.exStyle, m_dpi);
        m_hwnd = ::CreateWindowExW(options.exStyle,
                                   WindowClassName,
                                   options.title.CStr(),
                                   style,
                                   CW_USEDEFAULT,
                                   CW_USEDEFAULT,
                                   rect.right - rect.left,
                                   rect.bottom - rect.top,
                                   options.owner,
                                   nullptr,
                                   ::GetModuleHandleW(nullptr),
                                   this);
        if (!m_hwnd)
            return false;
        UpdateDpi();
        Application::Current()->RegisterWindow(this);
        if (m_frostedGlassEnabled)
        {
            if (!m_frostedGlass)
                m_frostedGlass = new FrostedGlassBackdrop();
            // WDA_EXCLUDEFROMCAPTURE only keeps this Window out of the DXGI capture.
            // The blur itself remains entirely LumaUI-owned.
            m_frostCaptureExclusionActive = ApplyFrostCaptureExclusion(true);
            RefreshFrostedGlassNow(true, false); // Window is still hidden here, so this is a clean fallback snapshot.
            // Ongoing work is moved to a dedicated producer once capture exclusion is
            // available. The UI-thread backdrop then keeps presentation pixels only.
            if (m_frostCaptureExclusionActive && EnsureFrostedGlassWorker() && m_frostedGlass)
                m_frostedGlass->ReleaseCapturePipeline();
        }
        m_toolTip.Initialize(m_hwnd);
        LayoutContent();
        return true;
    }

    void Window::Show(int command)
    {
        if (!CheckAccess() || !m_hwnd)
            return;
        ::ShowWindow(m_hwnd, command);
        ::UpdateWindow(m_hwnd);
        // Initial enable, actual geometry changes and WM_ACTIVATE own refreshes.
        // Repeated Show or SW_SHOWNOACTIVATE must not recapture the desktop.
    }

    void Window::Hide()
    {
        if (CheckAccess() && m_hwnd)
            ::ShowWindow(m_hwnd, SW_HIDE);
    }

    void Window::Minimize()
    {
        if (CheckAccess() && m_hwnd && !TopModalPanel() && !IsWindowMinimized() &&
            (::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_MINIMIZEBOX) != 0)
            ::PostMessageW(m_hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
    }

    void Window::Maximize()
    {
        if (CheckAccess() && m_hwnd && !TopModalPanel() && !IsWindowMaximized() &&
            (::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_MAXIMIZEBOX) != 0)
            ::PostMessageW(m_hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    }

    void Window::Restore()
    {
        if (CheckAccess() && m_hwnd && !TopModalPanel() && (IsWindowMinimized() || IsWindowMaximized()))
            ::PostMessageW(m_hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    }

    bool Window::IsWindowMinimized() const noexcept
    {
        return m_hwnd && ::IsIconic(m_hwnd) != FALSE;
    }

    bool Window::IsWindowMaximized() const noexcept
    {
        return m_hwnd && ::IsZoomed(m_hwnd) != FALSE;
    }

    void Window::ShowSystemMenu()
    {
        ShowSystemMenu({0.0f, CaptionHeight()});
    }

    void Window::ShowSystemMenu(Point clientPosition)
    {
        if (!CheckAccess() || !m_hwnd || TopModalPanel() ||
            (::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_SYSMENU) == 0)
            return;
        if (m_popup)
            ClosePopupNow(true);
        CancelToolTip();
        CancelPointerCapture();
        if (::GetCapture() == m_hwnd)
            ::ReleaseCapture();
        HMENU menu = ::GetSystemMenu(m_hwnd, FALSE);
        if (!menu)
            return;
        const LONG_PTR style = ::GetWindowLongPtrW(m_hwnd, GWL_STYLE);
        const bool minimized = IsWindowMinimized();
        const bool maximized = IsWindowMaximized();
        ::EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | ((minimized || maximized) ? MF_ENABLED : MF_GRAYED));
        ::EnableMenuItem(menu, SC_MOVE, MF_BYCOMMAND | ((!minimized && !maximized) ? MF_ENABLED : MF_GRAYED));
        ::EnableMenuItem(menu, SC_SIZE,
                         MF_BYCOMMAND | ((!minimized && !maximized && (style & WS_THICKFRAME) != 0)
                                             ? MF_ENABLED : MF_GRAYED));
        ::EnableMenuItem(menu, SC_MINIMIZE,
                         MF_BYCOMMAND | ((!minimized && (style & WS_MINIMIZEBOX) != 0) ? MF_ENABLED : MF_GRAYED));
        ::EnableMenuItem(menu, SC_MAXIMIZE,
                         MF_BYCOMMAND | ((!maximized && (style & WS_MAXIMIZEBOX) != 0) ? MF_ENABLED : MF_GRAYED));
        // SC_CLOSE and application-added menu entries retain the caller's policy.
        POINT screen{DipToPixels(clientPosition.x), DipToPixels(clientPosition.y)};
        ::ClientToScreen(m_hwnd, &screen);
        ::SetForegroundWindow(m_hwnd);
        const UINT command = static_cast<UINT>(::TrackPopupMenuEx(
            menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
            screen.x, screen.y, m_hwnd, nullptr));
        if (command != 0 && m_hwnd && ::IsWindow(m_hwnd))
            ::PostMessageW(m_hwnd, WM_SYSCOMMAND, command, MAKELPARAM(screen.x, screen.y));
        RequestPointerRefresh();
    }

    void Window::Close()
    {
        if (m_hwnd)
            ::PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
    }

    void Window::Destroy()
    {
        if (CheckAccess() && m_hwnd && ::IsWindow(m_hwnd))
            ::DestroyWindow(m_hwnd);
    }

    void Window::Invalidate()
    {
        if (m_hwnd)
            ::InvalidateRect(m_hwnd, nullptr, FALSE);
    }

    void Window::RequestLayout()
    {
        if (!CheckAccess())
            return;
        LayoutContent();
        Invalidate();
    }

    void Window::SetScreenBounds(int x, int y, int widthPixels, int heightPixels, bool noActivate)
    {
        if (!CheckAccess() || !m_hwnd)
            return;
        ::SetWindowPos(
            m_hwnd, HWND_TOP, x, y, widthPixels, heightPixels, SWP_NOOWNERZORDER | (noActivate ? SWP_NOACTIVATE : 0));
    }

    void Window::SetContent(UIElement* content)
    {
        // Caption and body are separately owned roots; do not transfer a node
        // already owned by the caption into the body without detaching it.
        for (UIElement* node = content; node; node = node->Parent())
            if (node == m_captionContent)
                return;
        if (!CheckAccess())
        {
            delete content;
            return;
        }
        // The caption survives body replacement. Release its input state before
        // any popup/body teardown can discard Window's capture or hover pointers.
        ClearInteractionState();
        m_captionHoverButton = 0;
        if (m_popup)
            ClosePopupNow(false);
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
        {
            FloatPanel* panel = FloatPanelAt(i);
            if (panel && (panel->IsModalPresentation() || panel->Mode() == FloatPanelMode::Popover))
            {
                panel->Close();
            }
        }
        m_bindings.RemoveForTree(m_content);
        m_animations.RemoveForTree(m_content);
        if (m_content != content)
        {
            delete m_content;
            m_content = content;
        }
        if (m_content)
        {
            m_content->SetParent(nullptr);
            m_content->AttachToWindow(this);
        }
        m_bindings.RefreshAll();
        LayoutContent();
        Invalidate();
    }

    bool Window::SetCaptionContent(UIElement* content)
    {
        if (!CheckAccess())
            return false;
        if (content == m_captionContent)
            return true;
        if (content && (!m_customCaption || content->Parent() || content->OwningWindow()))
            return false;
        // Caption content may be supplied before Create. Register its bindings
        // against this Window immediately instead of losing pre-create specs.
        m_bindings.SetOwner(this);
        m_animations.SetOwner(this);
        ClearInteractionState();
        if (m_popup)
            ClosePopupNow(false);
        m_captionHoverButton = 0;
        UIElement* previous = m_captionContent;
        m_captionContent = nullptr;
        if (previous)
        {
            m_bindings.RemoveForTree(previous);
            m_animations.RemoveForTree(previous);
            previous->AttachToWindow(nullptr);
            delete previous;
        }
        m_captionContent = content;
        if (m_captionContent)
        {
            m_captionContent->SetParent(nullptr);
            m_captionContent->AttachToWindow(this);
        }
        m_bindings.RefreshAll();
        LayoutContent();
        Invalidate();
        return true;
    }

    UIElement* Window::FindName(const LKT::String& name) const
    {

        if (m_popup)
        {
            UIElement* found = m_popup->FindName(name);
            if (found)
                return found;
        }
        for (LKT::usize i = m_floatPanels.Count(); i > 0; --i)
        {
            FloatPanel* panel = FloatPanelAt(i - 1);
            if (panel)
            {
                if (UIElement* found = panel->FindName(name))
                    return found;
            }
        }
        for (LKT::usize i = 0; i < m_badges.Count(); ++i)
        {
            Badge* badge = BadgeAt(i);
            if (badge && badge->Name() == name)
                return badge;
        }
        if (m_captionContent)
        {
            if (UIElement* found = m_captionContent->FindName(name))
                return found;
        }
        return m_content ? m_content->FindName(name) : nullptr;
    }

    bool Window::ShowPopup(UIElement* content, const Rect& bounds, UIElement* owner, bool preserveOwnerFocus)
    {
        if (!CheckAccess() || !content)
        {
            delete content;
            return false;
        }

        if (FloatPanel* modal = TopModalPanel())
        {
            if (!IsInFloatingScope(owner, modal))
            {
                delete content;
                return false;
            }
        }
        // Auto-complete style popups must remain interactive without taking text
        // focus away from their owner. Preserve focus only when the owner already
        // owns it; all other popup callers retain the original focus-clearing
        // behavior.
        const bool keepOwnerFocus = preserveOwnerFocus && owner && m_focused == owner;
        ClosePopupNow(false);
        // A closed notification may synchronously open a replacement. Keep it,
        // rather than overwriting its owned pointer and leaking the whole tree.
        if (m_popup)
        {
            delete content;
            return false;
        }
        if (keepOwnerFocus)
        {
            CancelPointerCapture();
            if (::GetCapture() == m_hwnd)
                ::ReleaseCapture();
            m_trackingMouse = false;
            ClearPointerHoverState();
            m_captured = nullptr;
            CancelToolTip();
        }
        else
        {
            ClearInteractionState();
        }

        m_popup = content;
        m_popupOwner = owner;
        if (++m_popupGeneration == 0)
            ++m_popupGeneration;
        m_popupBounds = bounds;
        m_popup->SetParent(nullptr);
        m_popup->AttachToWindow(this);
        LayoutContent();
        Invalidate();
        return true;
    }

    void Window::ClosePopup()
    {
        if (!CheckAccess() || !m_popup || !m_hwnd)
            return;
        ::PostMessageW(m_hwnd, PopupCloseMessage, static_cast<WPARAM>(m_popupGeneration), 0);
    }

    void Window::DetachPopupOwner(UIElement* owner) noexcept
    {
        if (!CheckAccess() || !owner || m_popupOwner != owner)
            return;
        m_popupOwner = nullptr;
        ClosePopup();
    }

    void Window::ClosePopupNow(bool restoreOwnerFocus)
    {
        if (!m_popup)
            return;
        UIElement* owner = m_popupOwner;
        if (m_focused)
        {
            UIElement* current = m_focused;
            while (current)
            {
                if (current == m_popup)
                {
                    FocusElement(nullptr);
                    break;
                }
                current = current->Parent();
            }
        }
        ClearPointerHoverState();
        m_captured = nullptr;
        if (::GetCapture() == m_hwnd)
            ::ReleaseCapture();
        m_bindings.RemoveForTree(m_popup);
        m_animations.RemoveForTree(m_popup);
        delete m_popup;
        m_popup = nullptr;
        m_popupOwner = nullptr;
        // Restore focus before notifying the owner. Popover suppresses focus-open
        // until this notification; callbacks may also replace the popup tree.
        if (restoreOwnerFocus && owner && owner->OwningWindow() == this && owner->Focusable())
        {
            // The popup owner may have just been folded into a collapsed body.
            // Return to the nearest still-present focusable ancestor, not a hidden editor.
            for (UIElement* candidate = owner; candidate; candidate = candidate->Parent())
            {
                if (candidate->Focusable() && FocusElement(candidate))
                {
                    break;
                }
            }
        }
        LayoutContent();
        Invalidate();
        if (owner && owner->OwningWindow() == this)
            owner->OnOwnedPopupClosed(); // No owner access after user notification.
    }

    void Window::SetTitle(const LKT::String& title)
    {
        if (!CheckAccess() || m_title == title)
            return;
        m_title = title;
        if (m_hwnd)
            ::SetWindowTextW(m_hwnd, title.CStr());
        Invalidate();
        NotifyCaptionChanged();
    }

    void Window::NotifyCaptionChanged()
    {
        if (!m_captionChanged || m_notifyingCaptionChanged)
            return;
        m_notifyingCaptionChanged = true;
        CaptionChangedHandler handler = m_captionChanged;
        void* context = m_captionChangedContext;
        handler(*this, context);
        m_notifyingCaptionChanged = false;
    }

    void Window::SetFrostedGlassEnabled(bool value) noexcept
    {
        if (!CheckAccess() || m_frostedGlassEnabled == value)
            return;
        m_frostedGlassEnabled = value;
        if (value)
        {
            if (!m_frostedGlass)
                m_frostedGlass = new FrostedGlassBackdrop();
            m_frostedRegionBaselineValid = false;
            SetFrostedGeometryFallbackActive(false);
            m_frostCaptureExclusionActive = ApplyFrostCaptureExclusion(true);
            if (m_frostCaptureExclusionActive)
                EnsureFrostedGlassWorker();
            ScheduleFrostedGlassRefresh(true);
        }
        else
        {
            StopFrostedGlassWorker();
            if (m_frostCaptureExclusionActive)
                ApplyFrostCaptureExclusion(false);
            m_frostCaptureExclusionActive = false;
            m_frostRefreshPosted = false;
            m_frostRefreshForce = false;
            m_frostedGlassFrontInteractive = false;
            SetFrostedGeometryFallbackActive(false);
            if (m_frostedOutlineLayoutPending)
            {
                m_frostedOutlineLayoutPending = false;
                LayoutContent();
            }
            m_frostedGeometryPending = false;
            m_frostedRegionBaselineValid = false;
            if (m_frostedGlass)
                m_frostedGlass->Clear();
            Invalidate();
        }
    }

    void Window::SetFrostedGlassBlurRadius(float value) noexcept
    {
        if (!CheckAccess())
            return;
        value = value < 0.0f ? 0.0f : (value > 48.0f ? 48.0f : value);
        if (m_frostedGlassBlurRadius == value)
            return;
        m_frostedGlassBlurRadius = value;
        if (m_frostedGlassEnabled)
            ScheduleFrostedGlassRefresh(true);
    }

    void Window::SetFrostedGlassQuality(FrostedGlassQuality value) noexcept
    {
        if (!CheckAccess() || m_frostedGlassQuality == value)
            return;
        m_frostedGlassQuality = value;
        if (m_frostedGlassEnabled)
            ScheduleFrostedGlassRefresh(true);
    }

    void Window::SetFrostedGlassCacheMargin(float value) noexcept
    {
        if (!CheckAccess())
            return;
        if (value < 0.0f)
            value = 0.0f;
        if (value > 1024.0f)
            value = 1024.0f;
        if (m_frostedGlassCacheMargin == value)
            return;
        m_frostedGlassCacheMargin = value;
        if (m_frostedGlassEnabled)
            ScheduleFrostedGlassRefresh(true);
    }

    void Window::SetFrostedGlassInteractiveFps(unsigned int value) noexcept
    {
        if (!CheckAccess())
            return;
        if (value > 60u)
            value = 60u;
        m_frostedGlassInteractiveFps = value;
    }

    void Window::SetFrostedGlassPreferGpu(bool value) noexcept
    {
        if (!CheckAccess() || m_frostedGlassPreferGpu == value)
            return;
        m_frostedGlassPreferGpu = value;
        if (m_frostedGlassEnabled)
            ScheduleFrostedGlassRefresh(true);
    }

    void Window::SetFrostedGlassMoveResizeMode(FrostedGlassMoveResizeMode value) noexcept
    {
        if (!CheckAccess() || m_frostedGlassMoveResizeMode == value)
            return;
        m_frostedGlassMoveResizeMode = value;
        if (m_frostedGlassUseSolidBack)
        {
            if (value == FrostedGlassMoveResizeMode::OutlineFrame)
                UpdateFrostedOutlineRegion();
            else
            {
                ClearFrostedOutlineRegion();
                if (m_frostedOutlineLayoutPending)
                {
                    m_frostedOutlineLayoutPending = false;
                    LayoutContent();
                }
            }
        }
        Invalidate();
    }

    void Window::SetFrostedGlassOutlineThickness(float value) noexcept
    {
        if (!CheckAccess())
            return;
        if (value < 1.0f)
            value = 1.0f;
        if (value > 24.0f)
            value = 24.0f;
        if (m_frostedGlassOutlineThickness == value)
            return;
        m_frostedGlassOutlineThickness = value;
        if (m_frostedOutlineRegionApplied)
            UpdateFrostedOutlineRegion();
    }

    bool Window::FrostedGlassGpuAccelerated() const noexcept
    {
        return m_frostedGlass && m_frostedGlass->LastCaptureUsedGpu();
    }

    bool Window::FrostedGlassWorkerActive() const noexcept
    {
        return m_frostedGlassWorker && m_frostedGlassWorker->IsRunning();
    }

    bool Window::FrostedGlassWorkerBusy() const noexcept
    {
        return m_frostedGlassWorker && m_frostedGlassWorker->IsBusy();
    }

    void Window::SetFrostedGlassTint(const Color& color) noexcept
    {
        if (!CheckAccess())
            return;
        m_frostedGlassTint = color;
        m_frostedGlassTintExplicit = true;
        Invalidate();
    }

    void Window::ClearFrostedGlassTint() noexcept
    {
        if (!CheckAccess())
            return;
        m_frostedGlassTintExplicit = false;
        Invalidate();
    }

    Color Window::FrostedGlassTint() const noexcept
    {
        if (m_frostedGlassTintExplicit)
            return m_frostedGlassTint;
        Color tint = m_theme.windowBack;
        tint.a = 0.44f;
        return tint;
    }

    bool Window::RefreshFrostedGlass()
    {
        if (!CheckAccess() || !m_frostedGlassEnabled)
            return false;
        m_frostRefreshPosted = false;
        m_frostRefreshForce = false;
        // On the normal modern path a manual refresh is also asynchronous: it queues
        // a full-quality generation and returns immediately so UI input never waits.
        if (RequestFrostedGlassWorker(true, false))
            return true;
        const bool ok = RefreshFrostedGlassNow(true, false);
        m_frostedGlassFrontInteractive = false;
        if (!ok)
            ClearFrostedOutlineRegion();
        Invalidate();
        return ok;
    }

    void Window::SetTheme(ThemeKind kind) noexcept
    {
        if (!CheckAccess())
            return;
        m_theme = CreateThemePalette(kind, m_themeAccentExplicit ? &m_themeAccentOverride : nullptr);
        if (!m_backColorExplicit)
            m_backColor = m_theme.windowBack;
        Invalidate();
    }

    void Window::SetThemeAccent(const Color& color) noexcept
    {
        if (!CheckAccess())
            return;
        m_themeAccentOverride = color;
        m_themeAccentExplicit = true;
        m_theme = CreateThemePalette(m_theme.kind, &m_themeAccentOverride);
        if (!m_backColorExplicit)
            m_backColor = m_theme.windowBack;
        Invalidate();
    }

    void Window::SetFpsOverlayEnabled(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        if (m_showFpsOverlay == value)
            return;
        m_showFpsOverlay = value;
        m_lastPaintTick = 0;
        m_fpsSampleStartTick = 0;
        m_fpsSampleFrames = 0;
        m_currentFps = 0.0f;
        m_lastFrameMs = 0.0f;
        m_totalUiElements = 0;
        m_renderedUiElements = 0;
        m_workingSetBytes = 0;
        m_privateBytes = 0;
        Invalidate();
    }

    void Window::ClearThemeAccent() noexcept
    {
        if (!CheckAccess())
            return;
        m_themeAccentExplicit = false;
        m_theme = CreateThemePalette(m_theme.kind, nullptr);
        if (!m_backColorExplicit)
            m_backColor = m_theme.windowBack;
        Invalidate();
    }

    void Window::RegisterAnimationClient(UIElement* element)
    {
        if (!element)
            return;
        for (LKT::usize i = 0; i < m_animationClients.Count(); ++i)
            if (m_animationClients.At(i) == element)
                return;
        m_animationClients.Add(element);
    }

    void Window::UnregisterAnimationClient(UIElement* element)
    {
        if (!element)
            return;
        for (LKT::usize i = 0; i < m_animationClients.Count(); ++i)
        {
            if (m_animationClients.At(i) == element)
            {
                m_animationClients.RemoveAt(i);
                return;
            }
        }
    }

    bool Window::CheckAccess() const noexcept
    {
        if (!m_hwnd)
            return true;
        return ::GetWindowThreadProcessId(m_hwnd, nullptr) == ::GetCurrentThreadId();
    }

    bool Window::FocusElement(UIElement* element)
    {
        if (!CheckAccess())
            return false;
        if (element && (!element->Focusable() || element->OwningWindow() != this))
            return false;
        for (UIElement* node = element; node; node = node->Parent())
        {
            if (node->Parent() && !node->Parent()->PresentsChild(node))
            {
                return false;
            }
            if (FloatPanel* panel = dynamic_cast<FloatPanel*>(node))
            {
                if (!panel->IsInputEnabled())
                    return false;
            }
        }
        if (element && !m_popup)
        {
            if (FloatPanel* modal = TopModalPanel())
            {
                if (!IsInFloatingScope(element, modal))
                {
                    return false;
                }
            }
        }
        if (element && m_popup)
        {
            UIElement* current = element;
            bool insidePopup = false;
            while (current)
            {
                if (current == m_popup)
                {
                    insidePopup = true;
                    break;
                }
                current = current->Parent();
            }
            if (!insidePopup && element != m_popupOwner)
                return false;
        }
        if (m_focused == element)
            return true;
        UIElement* oldFocus = m_focused;
        m_focused = element;
        if (oldFocus)
        {
            oldFocus->SetFocusedInternal(false);
            FocusEventArgs args{};
            args.source = oldFocus;
            args.relatedElement = element;
            oldFocus->NotifyInputEvent(InputEventKind::LostFocus, args);
            oldFocus->OnLostFocus(args);
        }
        if (m_focused)
        {
            m_focused->SetFocusedInternal(true);
            FocusEventArgs args{};
            args.source = m_focused;
            args.relatedElement = oldFocus;
            m_focused->NotifyInputEvent(InputEventKind::GotFocus, args);
            m_focused->OnGotFocus(args);
            UpdateImeWindow();
        }
        Invalidate();
        return true;
    }

    bool Window::FocusNext(bool reverse)
    {
        UIElement* root = InputRoot();
        if (!CheckAccess())
            return false;
        LKT::PointerArray focusable;
        const bool mainScope = !m_popup && root == m_content;
        if (mainScope && m_customCaption && m_captionContent)
            m_captionContent->CollectFocusable(focusable);
        if (root)
            root->CollectFocusable(focusable);
        if (mainScope)
            CollectFloatPanelFocus(focusable);
        if (focusable.IsEmpty())
            return FocusElement(nullptr);

        // Stable TabIndex ordering. Equal TabIndex values preserve visual-tree order.
        for (LKT::usize i = 1; i < focusable.Count(); ++i)
        {
            UIElement* value = static_cast<UIElement*>(focusable.At(i));
            LKT::usize j = i;
            while (j > 0)
            {
                UIElement* previous = static_cast<UIElement*>(focusable.At(j - 1));
                if (!previous || !value || previous->TabIndex() <= value->TabIndex())
                    break;
                focusable.SetAt(j, previous);
                --j;
            }
            focusable.SetAt(j, value);
        }

        LKT::usize current = static_cast<LKT::usize>(-1);
        for (LKT::usize i = 0; i < focusable.Count(); ++i)
            if (static_cast<UIElement*>(focusable.At(i)) == m_focused)
            {
                current = i;
                break;
            }
        LKT::usize index = reverse ? focusable.Count() - 1 : 0;
        if (current != static_cast<LKT::usize>(-1))
            index = reverse ? (current == 0 ? focusable.Count() - 1 : current - 1) : (current + 1) % focusable.Count();
        return FocusElement(static_cast<UIElement*>(focusable.At(index)));
    }

    bool Window::AddAccelerator(unsigned int commandId,
                                unsigned int virtualKey,
                                bool control,
                                bool alt,
                                bool shift,
                                AcceleratorHandler handler,
                                void* context)
    {
        if (!CheckAccess() || virtualKey == 0 || !handler)
            return false;
        AcceleratorEntry* entry = new AcceleratorEntry();
        entry->commandId = commandId;
        entry->virtualKey = virtualKey;
        entry->control = control;
        entry->alt = alt;
        entry->shift = shift;
        entry->handler = handler;
        entry->context = context;
        if (!m_accelerators.Add(entry))
        {
            delete entry;
            return false;
        }
        return true;
    }

    void Window::ClearAccelerators() noexcept
    {
        for (LKT::usize i = 0; i < m_accelerators.Count(); ++i)
            delete static_cast<AcceleratorEntry*>(m_accelerators.At(i));
        m_accelerators.Clear();
    }

    LRESULT CALLBACK Window::StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        Window* window = reinterpret_cast<Window*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE)
        {
            CREATESTRUCTW* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            window = static_cast<Window*>(create->lpCreateParams);
            window->m_hwnd = hwnd;
            window->m_dpi = QueryDpiFromWindow(hwnd);
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        }
        return window ? window->WndProc(message, wParam, lParam) : ::DefWindowProcW(hwnd, message, wParam, lParam);
    }

    LRESULT Window::WndProc(UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
            case WM_NCCALCSIZE:
                if (m_customCaption)
                    return 0;
                break;
            case WM_NCHITTEST:
                if (m_customCaption)
                    return HitTestResizeBorder(lParam);
                break;
            case WM_SYSCOMMAND:
                // Alt+Space keeps the real Window menu even without a system-
                // drawn caption. Other system commands retain DefWindowProc.
                if (m_customCaption && (wParam & 0xFFF0u) == SC_KEYMENU && lParam == L' ')
                {
                    ShowSystemMenu();
                    return 0;
                }
                break;
            case WM_GETMINMAXINFO:
                if (m_customCaption)
                {
                    MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
                    HMONITOR monitor = ::MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
                    MONITORINFO monitorInfo{};
                    monitorInfo.cbSize = sizeof(monitorInfo);
                    if (info && monitor && ::GetMonitorInfoW(monitor, &monitorInfo))
                    {
                        info->ptMaxPosition.x = monitorInfo.rcWork.left - monitorInfo.rcMonitor.left;
                        info->ptMaxPosition.y = monitorInfo.rcWork.top - monitorInfo.rcMonitor.top;
                        info->ptMaxSize.x = monitorInfo.rcWork.right - monitorInfo.rcWork.left;
                        info->ptMaxSize.y = monitorInfo.rcWork.bottom - monitorInfo.rcWork.top;
                        return 0;
                    }
                }
                break;
            case WM_ERASEBKGND:
                return 1;
            case WM_PAINT:
                Paint();
                return 0;
            case WM_ENTERSIZEMOVE:
                m_inSizeMove = true;
                if (m_frostedGlassEnabled)
                {
                    SetFrostedGeometryFallbackActive(true);
                    m_frostedGeometryPending = false;
                    if (m_frostedGlassWorker)
                        m_frostedGlassWorker->CancelPending();
                    Invalidate();
                }
                return 0;
            case WM_EXITSIZEMOVE:
                m_inSizeMove = false;
                if (m_frostedOutlineLayoutPending)
                {
                    m_frostedOutlineLayoutPending = false;
                    LayoutContent();
                }
                if (m_frostedGlassEnabled)
                {
                    // Restore the full HWND immediately. The normal solid fallback remains
                    // until the old backdrop is validated or a new capture is published.
                    ClearFrostedOutlineRegion();
                    m_frostedGeometryPending = false;
                    EvaluateFrostedGlassGeometryChange();
                    Invalidate();
                }
                return 0;
            case WM_MOVE:
                if (m_frostedGlassEnabled)
                {
                    QueueFrostedGeometryRefresh();
                    Invalidate();
                }
                return 0;
            case WM_SIZE:
                if (m_renderTarget)
                    m_renderTarget->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
                if (m_frostedOutlineRegionApplied)
                {
                    UpdateFrostedOutlineRegion();
                    m_frostedOutlineLayoutPending = true;
                }
                else
                {
                    LayoutContent();
                }
                if (m_frostedGlassEnabled)
                    QueueFrostedGeometryRefresh();
                Invalidate();
                NotifyCaptionChanged();
                return 0;
            case WM_DPICHANGED:
                UpdateDpi(LOWORD(wParam));
                if (const RECT* suggested = reinterpret_cast<const RECT*>(lParam))
                    ::SetWindowPos(m_hwnd,
                                   nullptr,
                                   suggested->left,
                                   suggested->top,
                                   suggested->right - suggested->left,
                                   suggested->bottom - suggested->top,
                                   SWP_NOZORDER | SWP_NOACTIVATE);
                LayoutContent();
                if (m_frostedGlassEnabled)
                    QueueFrostedGeometryRefresh();
                Invalidate();
                return 0;
            case FrostRefreshMessage:
            {
                // A disable/re-enable or explicit refresh can leave an old posted
                // message behind. Only the outstanding coalesced request may run.
                if (!m_frostRefreshPosted)
                    return 0;
                m_frostRefreshPosted = false;
                if (m_frostedGlassEnabled && (m_inSizeMove || m_frostedGeometryPending))
                    return 0; // Preserve the forced request until geometry settles.
                const bool forceCapture = m_frostRefreshForce;
                m_frostRefreshForce = false;
                if (m_frostedGlassEnabled)
                {
                    if (!RequestFrostedGlassWorker(forceCapture, false))
                    {
                        if (RefreshFrostedGlassNow(forceCapture, false))
                        {
                            m_frostedGlassFrontInteractive = false;
                            Invalidate();
                        }
                        else
                        {
                            // A failed capture must never leave a hollow HWND behind.
                            // Keep the safe solid background fallback until a later refresh succeeds.
                            ClearFrostedOutlineRegion();
                            m_frostedGlassUseSolidBack = true;
                            Invalidate();
                        }
                    }
                }
                return 0;
            }
            case FrostWorkerReadyMessage:
                ConsumeFrostedGlassWorkerResult();
                return 0;
            case WM_SETCURSOR:
                if (reinterpret_cast<HWND>(wParam) == m_hwnd && LOWORD(lParam) == HTCLIENT)
                {
                    POINT screen{};
                    if (::GetCursorPos(&screen))
                    {
                        UpdatePointerCursor(ScreenPixelToClientDip(screen));
                        return TRUE;
                    }
                }
                break;
            case WM_CAPTURECHANGED:
                if (reinterpret_cast<HWND>(lParam) != m_hwnd)
                    CancelPointerCapture();
                return 0;
            case WM_CANCELMODE:
                CancelPointerCapture();
                if (::GetCapture() == m_hwnd)
                    ::ReleaseCapture();
                return 0;
            case PointerRefreshMessage:
                m_pointerRefreshPosted = false;
                RefreshPointerState();
                return 0;
            case WM_CONTEXTMENU:
            {
                const bool keyboard = GET_X_LPARAM(lParam) == -1 && GET_Y_LPARAM(lParam) == -1;
                const Point point =
                    keyboard ? Point{} : ScreenPixelToClientDip({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
                if (ProcessContextMenu(point, keyboard))
                    return 0;
                break; // Preserve the native caption/system-menu fallback.
            }
            case WM_MOUSEMOVE:
                ProcessMouseMove(ClientPointFromLParam(lParam), (wParam & MK_LBUTTON) != 0);
                return 0;
            case WM_MOUSELEAVE:
                ProcessMouseLeave();
                return 0;
            case WM_LBUTTONDOWN:
                ProcessMouseDown(ClientPointFromLParam(lParam));
                return 0;
            case WM_LBUTTONUP:
                ProcessMouseUp(ClientPointFromLParam(lParam));
                return 0;
            case WM_LBUTTONDBLCLK:
                ProcessMouseDoubleClick(ClientPointFromLParam(lParam));
                return 0;
            case WM_MOUSEWHEEL:
            {
                POINT p{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                ::ScreenToClient(m_hwnd, &p);
                ProcessMouseWheel({PixelsToDip(static_cast<float>(p.x)), PixelsToDip(static_cast<float>(p.y))},
                                  GET_WHEEL_DELTA_WPARAM(wParam));
                return 0;
            }
            case WM_KEYDOWN:
                if (m_popup && wParam == VK_ESCAPE)
                {
                    ClosePopup();
                    return 0;
                }

                if (!m_popup && wParam == VK_ESCAPE && HandleFloatPanelEscape())
                {
                    return 0;
                }
                if (m_closeOnEscape && wParam == VK_ESCAPE)
                {
                    Hide();
                    if (m_owner)
                        ::InvalidateRect(m_owner, nullptr, FALSE);
                    return 0;
                }
                (void)ProcessKeyDown(wParam, lParam);
                return 0;
            case WM_SYSKEYDOWN:
                // Alt+Space belongs to the native Window menu, not to the
                // focused Button's ordinary Space activation contract.
                if (m_customCaption && wParam == VK_SPACE)
                    break;
                if (m_popup && wParam == VK_ESCAPE)
                {
                    ClosePopup();
                    return 0;
                }

                if (!m_popup && wParam == VK_ESCAPE && HandleFloatPanelEscape())
                {
                    return 0;
                }
                if (m_closeOnEscape && wParam == VK_ESCAPE)
                {
                    Hide();
                    if (m_owner)
                        ::InvalidateRect(m_owner, nullptr, FALSE);
                    return 0;
                }
                if (ProcessKeyDown(wParam, lParam))
                    return 0;
                // Alt+letter is completed by WM_SYSCHAR. Preserve native processing for
                // other unhandled system keys (notably Alt+F4).
                if ((::GetKeyState(VK_MENU) & 0x8000) != 0 &&
                    ((wParam >= L'A' && wParam <= L'Z') || (wParam >= L'0' && wParam <= L'9')))
                    return 0;
                break;
            case WM_KEYUP:
                ProcessKeyUp(wParam, lParam);
                // VK_APPS was already processed on key-down; never let the native
                // default handler open a second menu on release.
                return 0;
            case WM_SYSKEYUP:
                if (ProcessKeyUp(wParam, lParam))
                    return 0;
                break;
            case WM_SYSCHAR:
                // Let DefWindowProc produce SC_KEYMENU once for Alt+Space.
                if (m_customCaption && wParam == L' ')
                    break;
                // When a MenuBar-owned popup is already open, Alt+<mnemonic> should
                // still be able to jump directly to another top-level menu. Plain
                // alphanumeric navigation inside the popup remains handled by OnKeyDown.
                if (m_popupOwner && m_popupOwner->ProcessAccessKey(static_cast<wchar_t>(wParam)))
                    return 0;
                if (ProcessAccessKey(static_cast<wchar_t>(wParam)))
                    return 0;
                break;
            case WM_CHAR:
                ProcessTextInput(wParam);
                return 0;
            case WM_IME_STARTCOMPOSITION:
                UpdateImeWindow();
                return 0;
            case WM_IME_COMPOSITION:
                ProcessImeComposition(lParam);
                return 0;
            case WM_IME_ENDCOMPOSITION:
                if (m_focused)
                {
                    ImeCompositionEventArgs args{};
                    args.source = m_focused;
                    args.committed = false;
                    m_focused->OnImeComposition(args);
                }
                return 0;
            case WM_SETFOCUS:
                if (!m_focused)
                    FocusNext(false);
                UpdateImeWindow();
                return 0;
            case WM_ACTIVATE:
                if (LOWORD(wParam) != WA_INACTIVE && !HIWORD(wParam) && m_frostedGlassEnabled)
                    ScheduleFrostedGlassRefresh(true);
                if (LOWORD(wParam) == WA_INACTIVE && m_popup)
                    ClosePopupNow(false);
                if (m_closeOnDeactivate && LOWORD(wParam) == WA_INACTIVE)
                {
                    Hide();
                    if (m_owner)
                        ::InvalidateRect(m_owner, nullptr, FALSE);
                }
                return 0;
            case PopupCloseMessage:
                // A close requested for popup A must never close a later popup B.
                if (static_cast<unsigned int>(wParam) == m_popupGeneration)
                    ClosePopupNow(true);
                return 0;
            case WM_GETOBJECT:
                if (static_cast<LONG>(lParam) == UiaRootObjectId)
                    return HandleAutomationGetObject(this, wParam, lParam);
                break;
            case WM_DESTROY:
            {
                const bool shouldQuit = m_quitOnClose;
                ClearFrostedOutlineRegion();
                StopFrostedGlassWorker();
                CancelToolTip();
                ClearInteractionState();
                if (shouldQuit)
                    ::PostQuitMessage(0);
                return 0;
            }
            case WM_NCDESTROY:
            {
                HWND hwnd = m_hwnd;
                const LRESULT result = ::DefWindowProcW(hwnd, message, wParam, lParam);
                if (Application::Current())
                    Application::Current()->UnregisterWindow(this);
                if (hwnd)
                    ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                m_hwnd = nullptr;
                return result;
            }
        }
        return ::DefWindowProcW(m_hwnd, message, wParam, lParam);
    }

    bool Window::RegisterWindowClass()
    {
        HINSTANCE instance = ::GetModuleHandleW(nullptr);
        WNDCLASSEXW existing{};
        existing.cbSize = sizeof(existing);
        if (::GetClassInfoExW(instance, WindowClassName, &existing))
            return true;
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = &Window::StaticWndProc;
        wc.hInstance = instance;
        wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = ::LoadIconW(nullptr, IDI_APPLICATION);
        wc.hIconSm = wc.hIcon;
        wc.lpszClassName = WindowClassName;
        return ::RegisterClassExW(&wc) != 0;
    }

    bool Window::CreateDeviceResources()
    {
        if (m_renderTarget)
            return true;
        RECT rect{};
        ::GetClientRect(m_hwnd, &rect);
        const D2D1_SIZE_U size =
            D2D1::SizeU(static_cast<UINT32>(LKT::Max(static_cast<long>(0), static_cast<long>(rect.right - rect.left))),
                        static_cast<UINT32>(LKT::Max(static_cast<long>(0), static_cast<long>(rect.bottom - rect.top))));
        if (FAILED(Application::Current()->D2DFactory()->CreateHwndRenderTarget(
                D2D1::RenderTargetProperties(), D2D1::HwndRenderTargetProperties(m_hwnd, size), &m_renderTarget)))
            return false;
        m_renderTarget->SetDpi(static_cast<float>(m_dpi), static_cast<float>(m_dpi));
        return true;
    }

    void Window::DiscardDeviceResources()
    {
        if (m_frostedGlass)
            m_frostedGlass->DiscardDeviceBitmap();
        if (m_renderTarget)
        {
            m_renderTarget->Release();
            m_renderTarget = nullptr;
        }
    }

    void Window::LayoutContent()
    {
        if (!m_hwnd)
            return;
        RECT rect{};
        ::GetClientRect(m_hwnd, &rect);
        const Size available{
            PixelsToDip(static_cast<float>(LKT::Max(static_cast<long>(0), static_cast<long>(rect.right - rect.left)))),
            PixelsToDip(static_cast<float>(LKT::Max(static_cast<long>(0), static_cast<long>(rect.bottom - rect.top))))};
        if (m_customCaption && m_captionContent)
        {
            const Size captionAvailable{available.width, LKT::Min(available.height, m_captionHeight)};
            m_captionContent->Measure(captionAvailable);
            m_captionContent->Arrange({0.0f, 0.0f, captionAvailable.width, captionAvailable.height});
        }
        if (m_content)
        {
            const float top = m_customCaption ? m_captionHeight : 0.0f;
            const Size contentAvailable{available.width, LKT::Max(0.0f, available.height - top)};
            m_content->Measure(contentAvailable);
            m_content->Arrange({0.0f, top, contentAvailable.width, contentAvailable.height});
        }
        ArrangeFloatPanels();
        ArrangeBadges();
        if (m_popup)
        {
            const float topLimit = LKT::Min(available.height, m_customCaption ? m_captionHeight : 0.0f);
            const Rect viewport{0.0f, topLimit, available.width, LKT::Max(0.0f, available.height - topLimit)};
            Rect preferred = m_popupBounds;
            if (m_popup->ResolvePopupBounds(viewport, preferred))
            {
                // Already anchored/flipped by the popup presenter. Do not subsequently
                // move a cursor menu above the TextBox that merely owns its focus.
                m_popupBounds = preferred;
            }
            else
            {
                // Preserve the existing control-anchored path for Popover, ComboBox,
                // Suggestions etc. Only presenters opting in own their placement.
                if (m_popupOwner && m_popupOwner->GetOwnedPopupBounds(preferred))
                    m_popupBounds = preferred;
                float x = m_popupBounds.x, y = m_popupBounds.y;
                const float width = LKT::Clamp(m_popupBounds.width, 0.0f, viewport.width);
                const float height = LKT::Clamp(m_popupBounds.height, 0.0f, viewport.height);
                x = LKT::Clamp(x, viewport.x, viewport.x + viewport.width - width);
                if (y + height > available.height)
                    y = m_popupOwner ? m_popupOwner->Bounds().y - height - 2.0f : available.height - height;
                y = LKT::Clamp(y, viewport.y, viewport.y + viewport.height - height);
                m_popupBounds = {x, y, width, height};
            }
            m_popup->Measure({m_popupBounds.width, m_popupBounds.height});
            m_popup->Arrange(m_popupBounds);
        }

        RequestPointerRefresh();
    }

    void Window::Paint()
    {
        PAINTSTRUCT paint{};
        ::BeginPaint(m_hwnd, &paint);
        if (CreateDeviceResources())
        {
            const ULONGLONG now = ::GetTickCount64();
            UpdateFpsStatistics(now);
            ++m_renderPassId;
            if (m_renderPassId == 0)
                ++m_renderPassId;
            m_renderTarget->BeginDraw();
            m_renderTarget->SetTransform(D2D1::Matrix3x2F::Identity());
            // HWND render targets are opaque composition surfaces. In OutlineFrame mode
            // the HWND itself has a hollow region, so clearing with the theme Focus color
            // paints only the retained frame strips and normal visual-tree rendering is skipped.
            const bool outlineOnly = m_frostedOutlineRegionApplied;
            const Color clearColor = outlineOnly ? ThemeColorValue(ThemeColorRole::Focus) : m_backColor;
            m_renderTarget->Clear(D2D1::ColorF(clearColor.r, clearColor.g, clearColor.b, 1.0f));
            RenderContext context(m_renderTarget, Application::Current()->DWriteFactory(), m_renderPassId);
            if (!outlineOnly)
            {
                DrawWindowBack(context);
                if (m_content)
                    m_content->Render(context);
                RenderFloatPanels(context);
                if (m_customCaption)
                    DrawCaption(context);
                if (m_popup)
                    m_popup->Render(context);
                if (m_showFpsOverlay)
                    DrawFpsOverlay(context);
            }
            const HRESULT result = m_renderTarget->EndDraw();
            if (result == D2DERR_RECREATE_TARGET)
                DiscardDeviceResources();
        }
        ::EndPaint(m_hwnd, &paint);
    }

    bool Window::RenderPreview(RenderContext& destination, const Rect& clip)
    {
        if (!CheckAccess() || !m_hwnd || IsVisible() || !destination.NativeTarget() ||
            clip.width <= 0.0f || clip.height <= 0.0f)
            return false;
        ++m_renderPassId;
        if (m_renderPassId == 0)
            ++m_renderPassId;
        RenderContext preview(destination.NativeTarget(), destination.DWriteFactory(), m_renderPassId);
        // The outer authoring control has already applied its translation. A new
        // context starts a local culling stack; the explicit viewport prevents
        // offscreen design elements from being mistaken for rendered elements.
        preview.SetCullViewport(clip);
        preview.PushClip(clip);
        RECT client{};
        ::GetClientRect(m_hwnd, &client);
        const Rect paper{0.0f, 0.0f, PixelsToDip(static_cast<float>(client.right)),
                         PixelsToDip(static_cast<float>(client.bottom))};
        preview.FillRectangle(paper, m_backColor);
        if (m_content)
            m_content->Render(preview);
        RenderFloatPanels(preview);
        if (m_customCaption)
            DrawCaption(preview);
        preview.PopClip();
        return true;
    }

    RECT Window::ClientScreenPixelRect() const noexcept
    {
        RECT result{};
        if (!m_hwnd)
            return result;
        RECT client{};
        if (!::GetClientRect(m_hwnd, &client))
            return result;
        POINT topLeft{client.left, client.top};
        POINT bottomRight{client.right, client.bottom};
        ::ClientToScreen(m_hwnd, &topLeft);
        ::ClientToScreen(m_hwnd, &bottomRight);
        result.left = topLeft.x;
        result.top = topLeft.y;
        result.right = bottomRight.x;
        result.bottom = bottomRight.y;
        return result;
    }

    bool Window::ApplyFrostCaptureExclusion(bool value) noexcept
    {
        if (!m_hwnd)
            return false;
        HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
        if (!user32)
            return false;
        typedef BOOL(WINAPI * SetWindowDisplayAffinityFn)(HWND, DWORD);
        SetWindowDisplayAffinityFn setAffinity =
            reinterpret_cast<SetWindowDisplayAffinityFn>(::GetProcAddress(user32, "SetWindowDisplayAffinity"));
        if (!setAffinity)
            return false;
        const DWORD affinity = value ? static_cast<DWORD>(WDA_EXCLUDEFROMCAPTURE) : static_cast<DWORD>(WDA_NONE);
        return setAffinity(m_hwnd, affinity) != FALSE;
    }

    void Window::ScheduleFrostedGlassRefresh(bool forceCapture)
    {
        if (!m_frostedGlassEnabled || !m_hwnd)
            return;
        if (forceCapture)
            m_frostRefreshForce = true;
        // Activation/configuration requests made during a move are retained and
        // coalesced with its final geometry refresh, never discarded or polled.
        if (m_inSizeMove || m_frostedGeometryPending)
            return;
        if (m_frostRefreshPosted)
            return;
        m_frostRefreshPosted = true;
        ::PostMessageW(m_hwnd, FrostRefreshMessage, 0, 0);
    }

    bool Window::EnsureFrostedGlassWorker()
    {
        if (!m_hwnd || !m_frostCaptureExclusionActive)
            return false;
        if (!m_frostedGlassWorker)
            m_frostedGlassWorker = new FrostedGlassWorker();
        if (!m_frostedGlassWorker)
            return false;
        return m_frostedGlassWorker->Start(m_hwnd, FrostWorkerReadyMessage);
    }

    void Window::StopFrostedGlassWorker() noexcept
    {
        if (!m_frostedGlassWorker)
            return;
        m_frostedGlassWorker->Stop();
        delete m_frostedGlassWorker;
        m_frostedGlassWorker = nullptr;
    }

    bool Window::RequestFrostedGlassWorker(bool forceCapture, bool interactive)
    {
        if (!m_frostedGlassEnabled || !m_hwnd)
            return false;
        if (!m_frostedGlass)
            m_frostedGlass = new FrostedGlassBackdrop();
        if (!m_frostedGlass)
            return false;
        const RECT screenRect = ClientScreenPixelRect();
        if (screenRect.right <= screenRect.left || screenRect.bottom <= screenRect.top)
            return false;

        // A cached front frame is already sufficient for simple movement. Do not wake
        // the worker unless the Window actually leaves that cache or a quality refresh
        // was explicitly requested.
        if (!forceCapture && m_frostedGlass->CanReuseFor(screenRect) &&
            !(m_frostedGlassFrontInteractive && !interactive))
            return true;

        // Without capture exclusion a visible HWND can feed itself back into Desktop
        // Duplication. Keep the legacy hidden-snapshot/synchronous fallback for that
        // uncommon path rather than producing recursive blur in the worker.
        if (!m_frostCaptureExclusionActive || !EnsureFrostedGlassWorker())
            return false;

        FrostedGlassCaptureRequest request{};
        request.screenRect = screenRect;
        request.blurRadiusPixels = LKT::Max(0, DipToPixels(m_frostedGlassBlurRadius));
        request.refreshDesktopFrame = true;
        request.downsampleScale = ResolveFrostedGlassScale(interactive);
        request.cacheMarginPixels =
            LKT::Max(0, DipToPixels(interactive ? m_frostedGlassCacheMargin * 0.40f : m_frostedGlassCacheMargin));
        request.preferGpu = m_frostedGlassPreferGpu;
        request.interactive = interactive;
        return m_frostedGlassWorker->Request(request) != 0;
    }

    void Window::ConsumeFrostedGlassWorkerResult()
    {
        if (!CheckAccess() || !m_frostedGlassEnabled || !m_frostedGlassWorker)
            return;
        if (!m_frostedGlass)
            m_frostedGlass = new FrostedGlassBackdrop();
        if (!m_frostedGlass)
            return;
        bool interactive = false;
        if (m_frostedGlassWorker->ConsumeLatest(*m_frostedGlass, interactive))
        {
            m_frostedGlassFrontInteractive = interactive;
            SetFrostedGeometryFallbackActive(false);
            UpdateFrostedGlassRegionBaseline();
            Invalidate();
        }
    }

    void Window::QueueFrostedGeometryRefresh() noexcept
    {
        if (!m_frostedGlassEnabled || !m_hwnd)
            return;
        // WM_ENTERSIZEMOVE/WM_EXITSIZEMOVE covers normal user drags. This short
        // settle window also covers programmatic SetWindowPos/resize sequences.
        SetFrostedGeometryFallbackActive(true);
        m_frostedGeometryPending = true;
        m_frostedGeometryDueTick = ::GetTickCount64() + 90ull;
        if (m_frostedGlassWorker)
            m_frostedGlassWorker->CancelPending();
    }

    void Window::EvaluateFrostedGlassGeometryChange()
    {
        if (!m_frostedGlassEnabled || !m_hwnd || m_inSizeMove)
            return;
        // The outline is only an interactive tracker. Once movement settles, restore
        // the normal full HWND while the solid fallback remains visible during validation/capture.
        ClearFrostedOutlineRegion();
        if (m_frostedOutlineLayoutPending)
        {
            m_frostedOutlineLayoutPending = false;
            LayoutContent();
        }
        const RECT current = ClientScreenPixelRect();
        if (current.right <= current.left || current.bottom <= current.top)
            return;
        const bool geometryChanged = !m_frostedRegionBaselineValid || !EqualPixelRect(current, m_frostedRegionBaseline);

        if (geometryChanged || m_frostRefreshForce)
        {
            ScheduleFrostedGlassRefresh(true);
            return;
        }

        // Only this Window's client screen rectangle is compared. Other windows
        // and desktop contents are deliberately not enumerated or monitored.
        SetFrostedGeometryFallbackActive(false);
        Invalidate();
    }

    void Window::UpdateFrostedGlassRegionBaseline() noexcept
    {
        if (!m_hwnd)
            return;
        const RECT current = ClientScreenPixelRect();
        if (current.right <= current.left || current.bottom <= current.top)
            return;
        m_frostedRegionBaseline = current;
        m_frostedRegionBaselineValid = true;
    }

    void Window::SetFrostedGeometryFallbackActive(bool value) noexcept
    {
        m_frostedGlassUseSolidBack = value;
        if (value && m_frostedGlassMoveResizeMode == FrostedGlassMoveResizeMode::OutlineFrame)
            UpdateFrostedOutlineRegion();
        else
            ClearFrostedOutlineRegion();
    }

    void Window::UpdateFrostedOutlineRegion() noexcept
    {
        if (!m_hwnd || !m_frostedGlassUseSolidBack ||
            m_frostedGlassMoveResizeMode != FrostedGlassMoveResizeMode::OutlineFrame)
        {
            ClearFrostedOutlineRegion();
            return;
        }

        RECT windowRect{};
        if (!::GetWindowRect(m_hwnd, &windowRect))
            return;
        const int width = windowRect.right - windowRect.left;
        const int height = windowRect.bottom - windowRect.top;
        if (width <= 0 || height <= 0)
            return;

        int thickness = DipToPixels(m_frostedGlassOutlineThickness);
        if (thickness < 2)
            thickness = 2;
        const int maxThickness = LKT::Max(2, LKT::Min(width, height) / 3);
        if (thickness > maxThickness)
            thickness = maxThickness;

        HRGN outer = ::CreateRectRgn(0, 0, width, height);
        if (!outer)
            return;
        if (width > thickness * 2 && height > thickness * 2)
        {
            HRGN inner = ::CreateRectRgn(thickness, thickness, width - thickness, height - thickness);
            if (inner)
            {
                ::CombineRgn(outer, outer, inner, RGN_DIFF);
                ::DeleteObject(inner);
            }
        }

        // On success ownership of outer transfers to the system. Replacing an existing
        // frame region is safe and is required as WM_SIZE changes the tracker dimensions.
        if (::SetWindowRgn(m_hwnd, outer, TRUE) != 0)
            m_frostedOutlineRegionApplied = true;
        else
            ::DeleteObject(outer);
    }

    void Window::ClearFrostedOutlineRegion() noexcept
    {
        if (!m_frostedOutlineRegionApplied)
            return;
        if (!m_hwnd || !::IsWindow(m_hwnd))
        {
            m_frostedOutlineRegionApplied = false;
            return;
        }
        // Keep the state true if the system rejects the restore so normal content
        // is never rendered into an accidentally still-hollow HWND.
        if (::SetWindowRgn(m_hwnd, nullptr, TRUE) != 0)
            m_frostedOutlineRegionApplied = false;
    }

    float Window::ResolveFrostedGlassScale(bool interactive) const noexcept
    {
        if (interactive)
        {
            RECT client{};
            if (!m_hwnd || !::GetClientRect(m_hwnd, &client))
                return 0.25f;
            const unsigned long long width = static_cast<unsigned long long>(LKT::Max(0L, client.right - client.left));
            const unsigned long long height = static_cast<unsigned long long>(LKT::Max(0L, client.bottom - client.top));
            const unsigned long long pixels = width * height;
            if (pixels >= 3000000ull)
                return 0.166667f;
            if (pixels >= 1500000ull)
                return 0.20f;
            return 0.25f;
        }
        switch (m_frostedGlassQuality)
        {
            case FrostedGlassQuality::High:
                return 0.50f;
            case FrostedGlassQuality::Normal:
                return 0.333333f;
            case FrostedGlassQuality::Performance:
                return 0.25f;
            default:
                break;
        }

        RECT client{};
        if (!m_hwnd || !::GetClientRect(m_hwnd, &client))
            return 0.333333f;
        const unsigned long long width = static_cast<unsigned long long>(LKT::Max(0L, client.right - client.left));
        const unsigned long long height = static_cast<unsigned long long>(LKT::Max(0L, client.bottom - client.top));
        const unsigned long long pixels = width * height;
        if (pixels >= 2400000ull)
            return 0.25f;
        if (pixels <= 900000ull)
            return 0.50f;
        return 0.333333f;
    }

    bool Window::RefreshFrostedGlassNow(bool forceCapture, bool interactive)
    {
        if (!m_frostedGlassEnabled || !m_hwnd)
            return false;
        if (!m_frostedGlass)
            m_frostedGlass = new FrostedGlassBackdrop();
        if (!m_frostedGlass)
            return false;
        const RECT screenRect = ClientScreenPixelRect();
        if (screenRect.right <= screenRect.left || screenRect.bottom <= screenRect.top)
            return false;

        // Moving within the expanded blurred cache is effectively free: only the source
        // rectangle used by DrawBitmap changes. No desktop capture or blur is repeated.
        if (!forceCapture && m_frostedGlass->CanReuseFor(screenRect))
            return true;

        const int blurPixels = LKT::Max(0, DipToPixels(m_frostedGlassBlurRadius));
        const int cacheMarginPixels =
            LKT::Max(0, DipToPixels(interactive ? m_frostedGlassCacheMargin * 0.5f : m_frostedGlassCacheMargin));
        const float scale = ResolveFrostedGlassScale(interactive);
        // When capture exclusion is supported, refresh the underlying desktop frame every
        // time. On older systems, keep using the clean snapshot captured while this Window
        // was hidden instead of feeding the Window back into its own blur.
        const bool refreshDesktopFrame = m_frostCaptureExclusionActive || !IsVisible() || !m_frostedGlass->HasPixels();
        const bool captured = m_frostedGlass->Capture(
            screenRect, blurPixels, refreshDesktopFrame, scale, cacheMarginPixels, m_frostedGlassPreferGpu);
        if (captured)
        {
            SetFrostedGeometryFallbackActive(false);
            UpdateFrostedGlassRegionBaseline();
        }
        return captured;
    }

    void Window::DrawWindowBack(RenderContext& context)
    {
        if (m_frostedGlassUseSolidBack)
            return;
        if (!m_frostedGlassEnabled || !m_frostedGlass || !m_frostedGlass->HasPixels())
            return;
        ID2D1RenderTarget* target = context.NativeTarget();
        if (!target || !m_frostedGlass->EnsureBitmap(target) || !m_frostedGlass->Bitmap())
            return;
        RECT client{};
        ::GetClientRect(m_hwnd, &client);
        const float width = PixelsToDip(static_cast<float>(client.right - client.left));
        const float height = PixelsToDip(static_cast<float>(client.bottom - client.top));
        const D2D1_RECT_F dest = D2D1::RectF(0.0f, 0.0f, width, height);
        D2D1_RECT_F source{};
        const RECT screenRect = ClientScreenPixelRect();
        const bool haveSource = m_frostedGlass->SourceRectFor(screenRect, source);
        target->DrawBitmap(m_frostedGlass->Bitmap(),
                           dest,
                           1.0f,
                           D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                           haveSource ? &source : nullptr);
        const Color tint = FrostedGlassTint();
        if (tint.a > 0.001f)
            context.FillRectangle({0.0f, 0.0f, width, height}, tint);
    }

    void Window::DrawFpsOverlay(RenderContext& context)
    {
        wchar_t line1[256]{};
        wchar_t line2[256]{};
        swprintf_s(line1,
                   256,
                   L"FPS %.1f | Frame %.2f ms | UI %u | Drawn %u",
                   m_currentFps,
                   m_lastFrameMs,
                   m_totalUiElements,
                   m_renderedUiElements);
        const double workingMb = static_cast<double>(m_workingSetBytes) / (1024.0 * 1024.0);
        const double privateMb = static_cast<double>(m_privateBytes) / (1024.0 * 1024.0);
        swprintf_s(line2,
                   256,
                   L"Memory WS %.1f MB | Private %.1f MB | Anim %u",
                   workingMb,
                   privateMb,
                   static_cast<unsigned int>(m_animationClients.Count()));
        const float top = (m_customCaption ? m_captionHeight : 0.0f) + 7.0f;
        // Diagnostics remain background-free. Lower alpha keeps the red overlay readable
        // without obscuring the content that is being profiled.
        const Color diagnostic = Color::FromArgb(156, 255, 32, 32);
        context.DrawText(line1,
                         {10.0f, top, 520.0f, 20.0f},
                         12.0f,
                         diagnostic,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        context.DrawText(line2,
                         {10.0f, top + 18.0f, 520.0f, 20.0f},
                         12.0f,
                         diagnostic,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void Window::CountVisualTree(UIElement* root, unsigned int& total, unsigned int& rendered) const noexcept
    {
        if (!root)
            return;
        ++total;
        if (root->WasRenderedInCurrentWindowPass())
            ++rendered;
        const LKT::usize count = root->AutomationChildCount();
        for (LKT::usize i = 0; i < count; ++i)
            CountVisualTree(root->AutomationChildAt(i), total, rendered);
    }

    void Window::UpdatePerformanceDiagnostics() noexcept
    {
        unsigned int total = 0;
        unsigned int rendered = 0;
        if (m_customCaption)
            CountVisualTree(m_captionContent, total, rendered);
        CountVisualTree(m_content, total, rendered);
        for (LKT::usize i = 0; i < m_floatPanels.Count(); ++i)
            CountVisualTree(FloatPanelAt(i), total, rendered);
        CountVisualTree(m_popup, total, rendered);
        m_totalUiElements = total;
        m_renderedUiElements = rendered;

        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);
        if (::GetProcessMemoryInfo(
                ::GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)))
        {
            m_workingSetBytes = static_cast<unsigned long long>(counters.WorkingSetSize);
            m_privateBytes = static_cast<unsigned long long>(counters.PrivateUsage);
        }
    }

    void Window::UpdateFpsStatistics(ULONGLONG now) noexcept
    {
        if (!m_showFpsOverlay)
            return;
        if (m_lastPaintTick != 0)
        {
            const ULONGLONG delta = now > m_lastPaintTick ? now - m_lastPaintTick : 0;
            m_lastFrameMs = static_cast<float>(delta);
        }
        m_lastPaintTick = now;
        if (m_fpsSampleStartTick == 0)
            m_fpsSampleStartTick = now;
        ++m_fpsSampleFrames;
        const ULONGLONG elapsed = now > m_fpsSampleStartTick ? now - m_fpsSampleStartTick : 0;
        if (elapsed >= 500)
        {
            m_currentFps =
                elapsed > 0 ? (static_cast<float>(m_fpsSampleFrames) * 1000.0f / static_cast<float>(elapsed)) : 0.0f;
            m_fpsSampleFrames = 0;
            m_fpsSampleStartTick = now;
            UpdatePerformanceDiagnostics();
        }
    }

    void Window::UpdateDpi(unsigned int dpi)
    {
        m_dpi = dpi ? dpi : QueryDpiFromWindow(m_hwnd);
        if (m_dpi == 0)
            m_dpi = 96;
        if (m_renderTarget)
            m_renderTarget->SetDpi(static_cast<float>(m_dpi), static_cast<float>(m_dpi));
    }

    float Window::PixelsToDip(float pixels) const noexcept
    {
        return pixels * 96.0f / static_cast<float>(m_dpi ? m_dpi : 96);
    }

    int Window::DipToPixels(float dips) const noexcept
    {
        return static_cast<int>(dips * static_cast<float>(m_dpi ? m_dpi : 96) / 96.0f + 0.5f);
    }

    Point Window::ClientPointFromLParam(LPARAM lParam) const noexcept
    {
        return {PixelsToDip(static_cast<float>(GET_X_LPARAM(lParam))),
                PixelsToDip(static_cast<float>(GET_Y_LPARAM(lParam)))};
    }

    POINT Window::ClientDipToScreen(Point point) const noexcept
    {
        POINT p{DipToPixels(point.x), DipToPixels(point.y)};
        if (m_hwnd)
            ::ClientToScreen(m_hwnd, &p);
        return p;
    }

    Point Window::ScreenPixelToClientDip(POINT point) const noexcept
    {
        if (m_hwnd)
            ::ScreenToClient(m_hwnd, &point);
        return {PixelsToDip(static_cast<float>(point.x)), PixelsToDip(static_cast<float>(point.y))};
    }

    RECT Window::ElementScreenRect(const UIElement* element) const noexcept
    {
        RECT result{};
        if (!element || !m_hwnd)
            return result;
        const Rect& r = element->Bounds();
        POINT a = ClientDipToScreen({r.x, r.y});
        POINT b = ClientDipToScreen({r.x + r.width, r.y + r.height});
        result.left = a.x;
        result.top = a.y;
        result.right = b.x;
        result.bottom = b.y;
        return result;
    }

    UIElement* Window::HitTestScreenPoint(POINT screenPoint) const noexcept
    {
        return HitTestInput(ScreenPixelToClientDip(screenPoint));
    }

    void Window::ProcessMouseMove(Point point, bool leftDown)
    {
        m_lastMousePoint = point;
        if (!m_trackingMouse)
        {
            TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hwnd, 0};
            ::TrackMouseEvent(&tracking);
            m_trackingMouse = true;
        }

        // Mouse callbacks are re-entrant. A control may open/close a popup, replace
        // content, or otherwise clear Window interaction state from OnMouseEnter /
        // OnMouseLeave. Never dereference m_hovered after invoking user/control code
        // unless the member still points at the same element.
        if (!TopModalPanel() && !m_captured && HandleCaptionMouseMove(point))
        {
            UIElement* leaving = m_hovered;
            if (leaving)
            {
                // Clear the member first so a re-entrant callback cannot leave a stale
                // hover pointer installed in Window. The local is used only until the
                // callback itself is invoked.
                m_hovered = nullptr;
                CancelToolTip();
                for (UIElement* current = leaving; current; current = current->Parent())
                {
                    current->SetPointerWithinInternal(false);
                    current->OnPointerWithinChanged(false);
                }

                MouseEventArgs leave{};
                leave.source = leaving;
                leave.position = point;
                leave.leftButtonDown = leftDown;
                leaving->NotifyInputEvent(InputEventKind::MouseLeave, leave);
                leaving->OnMouseLeave(leave);
            }
            UpdatePointerCursor(point);
            return;
        }

        UIElement* hover = HitTestInput(point);
        if (hover != m_hovered)
        {
            UIElement* leaving = m_hovered;
            if (leaving)
            {
                // Detach Window state before dispatch. OnMouseLeave may synchronously
                // open/close a popup and mutate m_hovered.
                m_hovered = nullptr;
                CancelToolTip();
                for (UIElement* current = leaving; current; current = current->Parent())
                {
                    current->SetPointerWithinInternal(false);
                    current->OnPointerWithinChanged(false);
                }

                MouseEventArgs leave{};
                leave.source = leaving;
                leave.position = point;
                leave.leftButtonDown = leftDown;
                leaving->NotifyInputEvent(InputEventKind::MouseLeave, leave);
                leaving->OnMouseLeave(leave);
            }
            else
            {
                CancelToolTip();
            }

            // A leave callback may have changed the active input tree (for example by
            // closing a popup), so determine the hover target again before entering.
            hover = HitTestInput(point);
            m_hovered = hover;
            if (hover)
            {
                for (UIElement* current = hover; current; current = current->Parent())
                {
                    current->SetPointerWithinInternal(true);
                    current->OnPointerWithinChanged(true);
                }

                // Pointer-within callbacks are also allowed to change Window state.
                if (m_hovered == hover)
                {
                    // Snapshot/schedule tooltip state before OnMouseEnter. The callback
                    // is allowed to open/close popups or destroy/rebuild visual content.
                    // No tooltip property is read from hover after the callback returns.
                    ScheduleToolTip(hover, point);

                    MouseEventArgs enter{};
                    enter.source = hover;
                    enter.position = point;
                    enter.leftButtonDown = leftDown;
                    hover->NotifyInputEvent(InputEventKind::MouseEnter, enter);
                    hover->OnMouseEnter(enter);
                }
            }
        }

        // Hover callbacks above may have opened/closed a popup or changed capture.
        // Re-resolve the move target instead of using a pointer obtained before those
        // callbacks.
        UIElement* target = m_captured ? m_captured : HitTestInput(point);
        if (target)
        {
            MouseEventArgs move{};
            move.source = target;
            move.position = point;
            move.leftButtonDown = leftDown;
            target->NotifyInputEvent(InputEventKind::MouseMove, move);
            target->OnMouseMove(move);
        }
        UpdatePointerCursor(point);
    }

    void Window::ProcessMouseLeave()
    {
        m_trackingMouse = false;
        CancelToolTip();
        if (m_captionHoverButton != 0)
        {
            m_captionHoverButton = 0;
            Invalidate();
        }

        UIElement* leaving = m_hovered;
        if (!leaving)
            return;

        // Clear Window state before dispatch for the same re-entrancy reason as
        // ProcessMouseMove(). OnMouseLeave may synchronously change the popup/content
        // tree and clear hover state itself.
        m_hovered = nullptr;
        for (UIElement* current = leaving; current; current = current->Parent())
        {
            current->SetPointerWithinInternal(false);
            current->OnPointerWithinChanged(false);
        }

        MouseEventArgs leave{};
        leave.source = leaving;
        leave.position = m_lastMousePoint;
        leave.leftButtonDown = false;
        leaving->NotifyInputEvent(InputEventKind::MouseLeave, leave);
        leaving->OnMouseLeave(leave);
    }

    void Window::ProcessMouseDown(Point point)
    {
        CancelToolTip();
        ::SetFocus(m_hwnd);
        if (m_popup && !m_popup->ContainsPopupPoint(point) &&
            !(m_popupOwner && m_popupOwner->KeepOwnedPopupOnPointerDown() && m_popupOwner->Bounds().Contains(point)))
            ClosePopupNow(true);
        DismissOutsideFloatPopovers(point);
        UpdatePointerCursor(point);
        if (!TopModalPanel() && HandleCaptionMouseDown(point))
            return;
        UIElement* target = HitTestInput(point);
        if (!target || !target->AcceptsPointerAction(point))
            return;
        ReleaseFloatPanelFocusOnPointerDown(target);
        target = HitTestInput(point);
        if (!target || !target->AcceptsPointerAction(point))
            return;
        if (UIElement* focusable = FindFocusableAncestor(target))
            FocusElement(focusable);
        else
            FocusElement(nullptr);
        // Focus callbacks can replace the input tree.
        target = HitTestInput(point);
        if (!target || !target->AcceptsPointerAction(point))
            return;
        for (UIElement* node = target; node; node = node->Parent())
        {
            if (FloatPanel* panel = dynamic_cast<FloatPanel*>(node))
            {
                BringFloatPanelToFront(panel);
                break;
            }
        }
        BeginPointerCapture(target, point);
        m_floatTriggerPressed = FindFloatPanelTrigger(target);
        m_floatTriggerGeneration = m_floatTriggerPressed ? m_floatTriggerPressed->m_confirmationId : 0;
        MouseEventArgs args{};
        args.source = target;
        args.position = point;
        args.leftButtonDown = true;
        target->NotifyInputEvent(InputEventKind::MouseDown, args);
        target->OnMouseDown(args);
        UpdatePointerCursor(point);
    }

    void Window::ProcessMouseUp(Point point)
    {
        if (!TopModalPanel() && HandleCaptionMouseUp(point))
        {
            UpdatePointerCursor(point);
            return;
        }
        FloatPanel* trigger = m_floatTriggerPressed;
        const unsigned long long triggerGeneration = m_floatTriggerGeneration;
        m_floatTriggerPressed = nullptr;
        const bool triggerClick =
            trigger && trigger->m_confirmationId == triggerGeneration && trigger->AnchorContains(HitTestInput(point));
        UIElement* target = m_captured ? m_captured : HitTestInput(point);
        if (!m_captured && target && !target->AcceptsPointerAction(point))
            target = nullptr;
        // Clear Window's capture pointers before invoking a handler that may open
        // a popup or remove the clicked element. Never dereference target afterward.
        m_captured = nullptr;
        m_capturedCursor = nullptr;
        if (target)
        {
            target->SetPressedInternal(false);
            MouseEventArgs args{};
            args.source = target;
            args.position = point;
            if (triggerClick)
            {
                target->OnMouseCaptureLost();
            }
            else
            {
                target->NotifyInputEvent(InputEventKind::MouseUp, args);
                target->OnMouseUp(args);
            }
        }
        if (triggerClick && trigger->m_confirmationId == triggerGeneration)
        {
            trigger->Toggle();
        }
        if (::GetCapture() == m_hwnd && !m_captured)
            ::ReleaseCapture();
        RequestPointerRefresh();
        RefreshPointerState();
    }

    void Window::ProcessMouseDoubleClick(Point point)
    {
        CancelToolTip();
        if (!TopModalPanel() && HandleCaptionDoubleClick(point))
            return;
        UIElement* target = HitTestInput(point);
        if (!target || !target->AcceptsPointerAction(point))
            return;
        if (UIElement* focusable = FindFocusableAncestor(target))
            FocusElement(focusable);
        target = HitTestInput(point);
        if (!target || !target->AcceptsPointerAction(point))
            return;
        // WM_LBUTTONDBLCLK replaces the second down, so it needs capture/pressed
        // setup too. Its trailing WM_LBUTTONUP ends the same pointer gesture.
        BeginPointerCapture(target, point);
        m_floatTriggerPressed = FindFloatPanelTrigger(target);
        m_floatTriggerGeneration = m_floatTriggerPressed ? m_floatTriggerPressed->m_confirmationId : 0;
        MouseEventArgs args{};
        args.source = target;
        args.position = point;
        args.leftButtonDown = true;
        target->NotifyInputEvent(InputEventKind::MouseDoubleClick, args);
        target->OnMouseDoubleClick(args);
        UpdatePointerCursor(point);
    }

    void Window::ProcessMouseWheel(Point point, int delta)
    {
        UIElement* target = HitTestInput(point);
        MouseWheelEventArgs args{};
        args.position = point;
        args.delta = delta;
        while (target && !args.handled)
        {
            args.source = target;
            target->NotifyInputEvent(InputEventKind::MouseWheel, args);
            target->OnMouseWheel(args);
            target = target->Parent();
        }
    }

    bool Window::ProcessAccelerator(WPARAM wParam)
    {
        const bool control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
        const bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        for (LKT::usize i = 0; i < m_accelerators.Count(); ++i)
        {
            AcceleratorEntry* entry = static_cast<AcceleratorEntry*>(m_accelerators.At(i));
            if (!entry || entry->virtualKey != static_cast<unsigned int>(wParam) || entry->control != control ||
                entry->alt != alt || entry->shift != shift)
                continue;
            AcceleratorHandler handler = entry->handler;
            const unsigned int command = entry->commandId;
            void* context = entry->context;
            if (handler)
                handler(*this, command, context);
            return true;
        }
        return false;
    }

    bool Window::ProcessAccessKey(wchar_t key)
    {
        UIElement* root = InputRoot();
        if (key >= L'a' && key <= L'z')
            key = static_cast<wchar_t>(key - L'a' + L'A');
        if (!m_popup && ProcessFloatPanelAccessKey(key))
            return true;
        if (!m_popup && root == m_content && m_customCaption && m_captionContent &&
            m_captionContent->ProcessAccessKey(key))
            return true;
        return root && root->ProcessAccessKey(key);
    }

    bool Window::ProcessContextMenu(Point point, bool keyboard)
    {
        if (!keyboard)
        {
            DismissOutsideFloatPopovers(point);
        }
        if (!CheckAccess() || m_captured || m_captionPressedButton != 0)
            return false;
        if (!keyboard && IsCaptionDragPoint(point))
        {
            ShowSystemMenu(point);
            return true;
        }
        CancelToolTip();
        if (!keyboard && m_popup && !m_popup->ContainsPopupPoint(point))
            ClosePopupNow(true);
        UIElement* target = keyboard ? m_focused : HitTestInput(point);
        ContextMenuEventArgs args{};
        args.source = target;
        args.position = point;
        args.keyboard = keyboard;
        while (target && !args.handled)
        {
            UIElement* parent = target->Parent();
            target->NotifyInputEvent(InputEventKind::ContextMenu, args);
            target->OnContextMenu(args);
            target = parent;
        }
        UpdateImeWindow();
        return args.handled;
    }

    bool Window::ProcessKeyDown(WPARAM wParam, LPARAM lParam)
    {
        KeyEventArgs args{};
        args.source = m_focused;
        args.virtualKey = static_cast<unsigned int>(wParam);
        args.shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        args.control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        args.alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
        args.repeat = (lParam & (1LL << 30)) != 0;
        if (wParam == VK_ESCAPE && m_captured)
        {
            FloatPanel* panel = dynamic_cast<FloatPanel*>(m_captured);
            if (panel && panel->IsDragging())
            {
                CancelPointerCapture();
                if (::GetCapture() == m_hwnd)
                    ::ReleaseCapture();
                return true;
            }
        }
        if (!args.control && !args.alt && ((wParam == VK_F10 && args.shift) || wParam == VK_APPS))
            return ProcessContextMenu({}, true);

        // Local text editing takes priority over matching Window accelerators.
        // Non-editing keys (e.g. Ctrl+S) still use the application accelerator table.
        const unsigned long long generation = m_popupGeneration;
        const bool editMenu = m_popup && m_popup->WantsPopupKeyboardRouting();
        if (m_focused)
        {
            m_focused->NotifyInputEvent(InputEventKind::KeyDown, args);
            m_focused->OnPreviewKeyDown(args);
        }
        if (args.handled)
        {
            if (editMenu && m_popup && generation == m_popupGeneration)
                ClosePopup();
            UpdateImeWindow();
            return true;
        }
        if (m_popup && m_popup->WantsPopupKeyboardRouting())
        {
            args.source = m_popup;
            m_popup->NotifyInputEvent(InputEventKind::KeyDown, args);
            m_popup->OnKeyDown(args);
            // A popup menu owns keyboard navigation/mnemonics, not the text editor.
            UpdateImeWindow();
            return true;
        }
        if (wParam == VK_ESCAPE && !m_popup && HandleFloatPanelEscape())
        {
            return true;
        }
        if (!TopModalPanel() && ProcessAccelerator(wParam))
            return true;
        if (InvokeFloatPanelKey(wParam, args.repeat, args.control, args.alt))
        {
            return true;
        }
        if (wParam == VK_TAB)
        {
            FocusNext(args.shift);
            return true;
        }
        if (((wParam == VK_F10 && !args.shift && !args.control && !args.alt) || wParam == VK_MENU) && !m_popup)
        {
            if (ProcessAccessKey(0))
                return true;
        }
        if (!m_focused)
            return false;
        args.source = m_focused;
        m_focused->OnKeyDown(args);
        UpdateImeWindow();
        return args.handled;
    }

    bool Window::ProcessKeyUp(WPARAM wParam, LPARAM lParam)
    {
        UIElement* target = m_popup && m_popup->WantsPopupKeyboardRouting() ? m_popup : m_focused;
        if (!target)
            return false;
        KeyEventArgs args{};
        args.source = target;
        args.virtualKey = static_cast<unsigned int>(wParam);
        args.shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        args.control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        args.alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
        args.repeat = (lParam & (1LL << 30)) != 0;
        target->NotifyInputEvent(InputEventKind::KeyUp, args);
        target->OnKeyUp(args);
        return args.handled;
    }

    void Window::ProcessTextInput(WPARAM wParam)
    {
        if (!m_focused || wParam == L'\t')
            return;
        // TranslateMessage can queue WM_CHAR after a menu mnemonic key-down.
        // Never insert that mnemonic into the still-focused TextBox.
        if (m_popup && m_popup->WantsPopupKeyboardRouting())
            return;
        TextInputEventArgs args{};
        args.source = m_focused;
        args.character = static_cast<wchar_t>(wParam);
        m_focused->NotifyInputEvent(InputEventKind::TextInput, args);
        m_focused->OnTextInput(args);
        UpdateImeWindow();
    }

    void Window::ProcessImeComposition(LPARAM lParam)
    {
        if (!m_focused)
            return;
        HIMC context = ::ImmGetContext(m_hwnd);
        if (!context)
            return;
        const bool committed = (lParam & GCS_RESULTSTR) != 0;
        const LONG flag = committed ? GCS_RESULTSTR : GCS_COMPSTR;
        const LONG bytes = ::ImmGetCompositionStringW(context, flag, nullptr, 0);
        if (bytes >= 0)
        {
            const LKT::usize chars = static_cast<LKT::usize>(bytes / sizeof(wchar_t));
            wchar_t* buffer = new wchar_t[chars + 1];
            if (bytes > 0)
                ::ImmGetCompositionStringW(context, flag, buffer, static_cast<DWORD>(bytes));
            buffer[chars] = 0;
            ImeCompositionEventArgs args{};
            args.source = m_focused;
            args.text.Assign(buffer, chars);
            args.committed = committed;
            m_focused->OnImeComposition(args);
            delete[] buffer;
        }
        ::ImmReleaseContext(m_hwnd, context);
        UpdateImeWindow();
    }

    void Window::UpdateImeWindow()
    {
        if (!m_hwnd || !m_focused)
            return;
        Rect caret{};
        if (!m_focused->GetTextInputCaretRect(caret))
            return;
        HIMC context = ::ImmGetContext(m_hwnd);
        if (!context)
            return;
        COMPOSITIONFORM form{};
        form.dwStyle = CFS_POINT;
        form.ptCurrentPos.x = DipToPixels(caret.x);
        form.ptCurrentPos.y = DipToPixels(caret.y + caret.height);
        ::ImmSetCompositionWindow(context, &form);
        CANDIDATEFORM candidate{};
        candidate.dwIndex = 0;
        candidate.dwStyle = CFS_CANDIDATEPOS;
        candidate.ptCurrentPos = form.ptCurrentPos;
        ::ImmSetCandidateWindow(context, &candidate);
        ::ImmReleaseContext(m_hwnd, context);
    }

    void Window::RefreshHoverToolTip(UIElement* element)
    {
        if (CheckAccess() && element && element == m_hovered && !m_captured && !m_popup)
            ScheduleToolTip(element, m_lastMousePoint);
    }

    void Window::ScheduleToolTip(UIElement* element, Point point)
    {
        CancelToolTip();
        if (!element)
            return;

        // Copy all tooltip data while the hit-tested element is known to be valid.
        // Later event callbacks may mutate/delete popup content, so delayed display
        // must never dereference m_toolTipTarget.
        const LKT::String& text = element->ToolTipText();
        if (text.IsEmpty())
            return;
        m_toolTipText = text;
        m_toolTipTarget = element;
        m_lastMousePoint = point;
        const unsigned int delay = element->ToolTipDelay();
        if (delay == 0)
            ShowScheduledToolTip();
        else
            m_toolTipDueTick = ::GetTickCount64() + static_cast<ULONGLONG>(delay);
    }

    void Window::CancelToolTip()
    {
        m_toolTipDueTick = 0;
        m_toolTip.Hide();
        m_toolTipTarget = nullptr;
        m_toolTipText.Clear();
    }

    void Window::ShowScheduledToolTip()
    {
        m_toolTipDueTick = 0;
        if (!m_toolTipTarget || m_toolTipTarget != m_hovered || m_toolTipText.IsEmpty())
            return;
        POINT screenPoint = ClientDipToScreen(m_lastMousePoint);
        m_toolTip.Show(m_toolTipText, screenPoint.x, screenPoint.y);
    }

    void Window::OnMasterTimer(ULONGLONG now)
    {
        if (!m_hwnd || !CheckAccess())
            return;

        // FPS diagnostics intentionally keeps the Window in a continuous render loop.
        // Reuse the existing 10 ms Master Timer; do not create another Win32 timer.
        if (m_showFpsOverlay && IsVisible())
            Invalidate();

        if (m_toolTipDueTick != 0 && now >= m_toolTipDueTick)
        {
            m_toolTipDueTick = 0;
            ShowScheduledToolTip();
        }

        if (m_animations.HasAnimations())
            m_animations.Tick(now);

        if (m_frostedGlassEnabled && !m_inSizeMove)
        {
            if (m_frostedGeometryPending && now >= m_frostedGeometryDueTick)
            {
                m_frostedGeometryPending = false;
                EvaluateFrostedGlassGeometryChange();
            }
        }

        UpdateFloatPanelAutoHide(now);

        LKT::usize animationIndex = 0;
        while (animationIndex < m_animationClients.Count())
        {
            UIElement* element = static_cast<UIElement*>(m_animationClients.At(animationIndex));
            if (element && element->OwningWindow() == this)
                element->OnMasterAnimationTick(static_cast<unsigned long long>(now));
            // A completing ProgressBar (or any client) may unregister itself.
            // Do not skip the client which shifts into its slot.
            if (animationIndex < m_animationClients.Count() && m_animationClients.At(animationIndex) == element)
                ++animationIndex;
        }
    }

    UIElement* Window::InputRoot() const noexcept
    {
        if (m_popup)
            return m_popup;
        if (FloatPanel* popover = TopInteractivePopover())
        {
            return popover;
        }
        if (FloatPanel* drawer = TopModalPanel())
        {
            return drawer;
        }
        return m_content;
    }

    UIElement* Window::HitTestInput(Point point) const noexcept
    {
        if (m_popup)
        {
            if (m_popup->ContainsPopupPoint(point))
                return m_popup->HitTest(point);

            // The popup remains the exclusive floating input layer, but its owner
            // still needs pointer-move feedback. This is what lets a MenuBar keep
            // its active item synchronized while the cursor moves File -> Edit ->
            // View without first dismissing the open popup. Return the owner itself
            // (not an arbitrary child behind the popup) to preserve popup modality.
            if (m_popupOwner && m_popupOwner->OwningWindow() == this && m_popupOwner->WantsPopupOwnerPointerRouting() &&
                m_popupOwner->Bounds().Contains(point))
                return m_popupOwner;
            return nullptr;
        }
        if (UIElement* floating = HitTestFloatPanels(point))
            return floating;
        if (TopModalPanel())
            return nullptr;
        if (m_customCaption && m_captionContent && IsCaptionPoint(point))
            return m_captionContent->HitTest(point);
        return m_content ? m_content->HitTest(point) : nullptr;
    }

    Rect Window::CaptionButtonRect(int button) const noexcept
    {
        RECT rc{};
        if (m_hwnd)
            ::GetClientRect(m_hwnd, &rc);
        const float width = PixelsToDip(static_cast<float>(rc.right - rc.left));
        const float buttonWidth = 46.0f;
        const float left = width - static_cast<float>(4 - button) * buttonWidth;
        return {left, 0.0f, buttonWidth, m_captionHeight};
    }

    int Window::CaptionButtonAt(Point point) const noexcept
    {
        if (!m_customCaption || m_captionContent || point.y < 0.0f || point.y >= m_captionHeight)
            return 0;
        for (int i = 1; i <= 3; ++i)
            if (CaptionButtonRect(i).Contains(point))
                return i;
        return 0;
    }

    bool Window::IsCaptionPoint(Point point) const noexcept
    {
        if (!m_customCaption || !m_hwnd || point.x < 0.0f || point.y < 0.0f || point.y >= m_captionHeight)
            return false;
        RECT client{};
        ::GetClientRect(m_hwnd, &client);
        return point.x < PixelsToDip(static_cast<float>(client.right - client.left)) &&
               point.y < PixelsToDip(static_cast<float>(client.bottom - client.top));
    }

    bool Window::IsCaptionDragPoint(Point point) const noexcept
    {
        if (!IsCaptionPoint(point) || m_captured || m_captionPressedButton != 0 || m_popup ||
            TopModalPanel() || TopInteractivePopover())
            return false;
        if (!m_captionContent)
            return CaptionButtonAt(point) == 0;
        if (!m_captionContent->IsInputEnabled())
            return false;
        UIElement* target = m_captionContent->HitTest(point);
        for (UIElement* node = target; node; node = node->Parent())
        {
            const CaptionHitTest mode = node->CaptionHitTestValue();
            if (mode == CaptionHitTest::Client)
                return false;
            if (mode == CaptionHitTest::Drag)
                return true;
            // A Button stays a client region even when disabled or excluded from
            // keyboard focus. Other focusable controls are interactive by default;
            // custom nonfocusable interaction surfaces can explicitly use Client.
            if (dynamic_cast<Button*>(node) || node->Focusable())
                return false;
            if (node == m_captionContent)
                break;
        }
        return m_captionContent->CaptionHitTestValue() != CaptionHitTest::Client;
    }

    bool Window::HandleCaptionMouseMove(Point point)
    {
        if (m_captionContent)
            return false; // Ordinary controls own hover/capture in a user caption.
        if (!IsCaptionPoint(point) && m_captionPressedButton == 0)
        {
            if (m_captionHoverButton != 0)
            {
                m_captionHoverButton = 0;
                Invalidate();
            }
            return false;
        }
        const int hit = CaptionButtonAt(point);
        if (hit != m_captionHoverButton)
        {
            m_captionHoverButton = hit;
            Invalidate();
        }
        return IsCaptionPoint(point);
    }

    bool Window::HandleCaptionMouseDown(Point point)
    {
        if (!IsCaptionPoint(point))
            return false;
        if (m_captionContent && !IsCaptionDragPoint(point))
            return false;
        const int button = CaptionButtonAt(point);
        if (button != 0)
        {
            m_captionPressedButton = button;
            ::SetCapture(m_hwnd);
            UpdatePointerCursor(point);
            Invalidate();
            return true;
        }
        ::ReleaseCapture();
        POINT screen{};
        ::GetCursorPos(&screen);
        ::SendMessageW(m_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(screen.x, screen.y));
        return true;
    }

    bool Window::HandleCaptionMouseUp(Point point)
    {
        if (m_captionPressedButton == 0)
            return false;
        const int pressed = m_captionPressedButton;
        m_captionPressedButton = 0;
        if (::GetCapture() == m_hwnd)
            ::ReleaseCapture();
        const int hit = CaptionButtonAt(point);
        if (hit == pressed)
        {
            if (pressed == 1)
                Minimize();
            else if (pressed == 2)
            {
                if (IsWindowMaximized())
                    Restore();
                else
                    Maximize();
            }
            else if (pressed == 3)
                Close();
        }
        Invalidate();
        return true;
    }

    bool Window::HandleCaptionDoubleClick(Point point)
    {
        if (!IsCaptionDragPoint(point))
            return false;
        if ((::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_MAXIMIZEBOX) != 0)
        {
            if (IsWindowMaximized())
                Restore();
            else
                Maximize();
        }
        return true;
    }

    void Window::DrawCaption(RenderContext& context)
    {
        RECT rc{};
        ::GetClientRect(m_hwnd, &rc);
        const float width = PixelsToDip(static_cast<float>(rc.right - rc.left));
        Rect caption{0.0f, 0.0f, width, m_captionHeight};
        if (m_captionContent)
        {
            context.PushClip(caption);
            m_captionContent->Render(context);
            context.PopClip();
            return;
        }
        Color captionBack = ThemeColorValue(ThemeColorRole::Surface);
        if (m_frostedGlassEnabled)
            captionBack.a = LKT::Min(captionBack.a, 0.86f);
        const Color captionText = ThemeColorValue(ThemeColorRole::Text);
        const Color captionHover = ThemeColorValue(ThemeColorRole::SurfaceHover);
        const Color captionPressed = ThemeColorValue(ThemeColorRole::Selection);
        const Color captionBorder = ThemeColorValue(ThemeColorRole::Border);
        const Color danger = ThemeColorValue(ThemeColorRole::Danger);
        context.FillRectangle(caption, captionBack);
        Rect titleRect{14.0f, 0.0f, LKT::Max(0.0f, width - 14.0f - 46.0f * 3.0f), m_captionHeight};
        context.DrawText(
            m_title, titleRect, 14.0f, captionText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        for (int button = 1; button <= 3; ++button)
        {
            Rect r = CaptionButtonRect(button);
            if (m_captionHoverButton == button)
            {
                Color fill = button == 3 ? danger : captionHover;
                if (button == 3)
                    fill.a = 0.92f;
                context.FillRectangle(r, fill);
            }
            if (m_captionPressedButton == button)
            {
                Color fill = button == 3 ? danger : captionPressed;
                fill.a = button == 3 ? 0.72f : LKT::Max(0.42f, fill.a);
                context.FillRectangle(r, fill);
            }
            const Color icon = (button == 3 && (m_captionHoverButton == button || m_captionPressedButton == button))
                                   ? Color::White()
                                   : captionText;
            Rect iconRect{r.x + (r.width - 16.0f) * 0.5f, r.y + (r.height - 16.0f) * 0.5f, 16.0f, 16.0f};
            if (button == 1)
                Icon::DrawNamed(context, L"WindowMinimize", iconRect, icon);
            else if (button == 2)
                Icon::DrawNamed(context, ::IsZoomed(m_hwnd) ? L"WindowRestore" : L"WindowMaximize", iconRect, icon);
            else
                Icon::DrawNamed(context, L"Close", iconRect, icon);
        }
        context.DrawLine({0.0f, m_captionHeight - 0.5f}, {width, m_captionHeight - 0.5f}, captionBorder, 1.0f);
    }

    LRESULT Window::HitTestResizeBorder(LPARAM lParam) const noexcept
    {
        if (!m_hwnd || m_captured || m_captionPressedButton != 0)
            return HTCLIENT;
        POINT p{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        POINT client = p;
        ::ScreenToClient(m_hwnd, &client);
        const Point dipPoint{PixelsToDip(static_cast<float>(client.x)), PixelsToDip(static_cast<float>(client.y))};
        const bool captionDrag = IsCaptionDragPoint(dipPoint);
        // Retain the built-in caption's historical button hit regions. User
        // captions reserve the sizing border before their client/drag regions.
        if (!m_captionContent && CaptionButtonAt(dipPoint) != 0)
            return HTCLIENT;
        if (!IsWindowMaximized() && (::GetWindowLongPtrW(m_hwnd, GWL_STYLE) & WS_THICKFRAME) != 0)
        {
            RECT wr{};
            ::GetWindowRect(m_hwnd, &wr);
            const int border = DipToPixels(6.0f);
            const bool left = p.x < wr.left + border;
            const bool right = p.x >= wr.right - border;
            const bool top = p.y < wr.top + border;
            const bool bottom = p.y >= wr.bottom - border;
            if (top && left)
                return HTTOPLEFT;
            if (top && right)
                return HTTOPRIGHT;
            if (bottom && left)
                return HTBOTTOMLEFT;
            if (bottom && right)
                return HTBOTTOMRIGHT;
            if (left)
                return HTLEFT;
            if (right)
                return HTRIGHT;
            if (top)
                return HTTOP;
            if (bottom)
                return HTBOTTOM;
        }
        // Native nonclient dragging/double-clicking keeps normal move/maximize
        // behavior, while client controls continue through LumaUI's input route.
        return captionDrag ? HTCAPTION : HTCLIENT;
    }

    UIElement* Window::FindFocusableAncestor(UIElement* element) const noexcept
    {
        while (element)
        {
            if (element->Focusable())
                return element;
            element = element->Parent();
        }
        return nullptr;
    }

    void Window::ClearInteractionState()
    {
        CancelPointerCapture();
        if (::GetCapture() == m_hwnd)
            ::ReleaseCapture();
        m_trackingMouse = false;
        ClearPointerHoverState();
        m_captured = nullptr;
        m_capturedCursor = nullptr;
        CancelToolTip();
        FocusElement(nullptr);
        RequestPointerRefresh();
    }

    void Window::ClearPointerHoverState()
    {
        UIElement* previous = m_hovered;
        m_hovered = nullptr;
        if (!previous)
            return;
        // The member is detached before any virtual callback. Clear the complete
        // ancestor chain: retaining IsPointerWithin here made old ComboBoxes keep
        // drawing Theme.Focus even though Window no longer considered them hovered.
        for (UIElement* node = previous; node; node = node->Parent())
            node->SetPointerWithinInternal(false);
        MouseEventArgs leave{};
        leave.source = previous;
        leave.position = m_lastMousePoint;
        previous->NotifyInputEvent(InputEventKind::MouseLeave, leave);
        previous->OnMouseLeave(leave);
        // A leave handler may mutate its tree. Never access previous again.
        Invalidate();
    }

}
