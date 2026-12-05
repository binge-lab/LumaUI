#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaUI/Graphics/Color.h>
#include <LumaUI/Graphics/Geometry.h>
#include <LumaUI/Graphics/StrokeStyle.h>
#include <LumaUI/Platform/ToolTip.h>
#include <LumaUI/Core/Resources.h>
#include <LumaUI/Core/ResourceArchive.h>
#include <LumaUI/Core/Binding.h>
#include <LumaUI/Core/Animation.h>
#include <LumaUI/Core/Theme.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <d2d1.h>

namespace LUI
{
    class UIElement;
    class FloatPanel;
    class Badge;
    class RenderContext;
    class FrostedGlassBackdrop;
    class FrostedGlassWorker;

    enum class FrostedGlassQuality
    {
        Auto,
        High,
        Normal,
        Performance
    };

    // Visual used while a frosted Window is being interactively moved or resized.
    // SolidColor preserves the current full-window fallback. OutlineFrame temporarily
    // reduces the HWND region to a hollow frame and skips normal content rendering.
    enum class FrostedGlassMoveResizeMode
    {
        SolidColor,
        OutlineFrame
    };

    struct WindowOptions
    {
        LKT::String title = L"LumaUI";
        int width = 900;
        int height = 560;
        Color backColor = Color::FromRgb(17, 24, 39);
        ThemeKind theme = ThemeKind::Dark;
        Color accentColor = Color::FromRgb(124, 58, 237);
        bool hasAccentColor = false;
        bool useThemeBack = true;
        DWORD style = WS_OVERLAPPEDWINDOW;
        DWORD exStyle = 0;
        HWND owner = nullptr;
        bool quitOnClose = true;
        bool closeOnDeactivate = false;
        bool closeOnEscape = false;
        bool customCaption = true;
        float captionHeight = 40.0f;
        // Opt in to standard window caption actions beside LumaUI caption content.
        // Requires customCaption and a top-level WS_CAPTION | WS_SYSMENU window.
        // Glass off: Windows paints and tracks the native buttons. Glass on:
        // Window paints/tracks the three caption slots on its own backdrop and
        // dispatches Win32 system commands; no ordinary Button controls are used.
        bool systemCaptionButtons = false;
        // LumaUI-owned frosted-glass pipeline. DXGI captures the desktop, LumaUI
        // crops/downsamples and performs a GPU Direct2D Gaussian effect when available,
        // with a downsampled CPU box-blur fallback. No DWM/Acrylic blur effect is used.
        bool frostedGlass = false;
        float frostedGlassBlurRadius = 18.0f;
        Color frostedGlassTint = Color::FromArgb(112, 17, 24, 39);
        bool useThemeFrostedGlassTint = true;
        FrostedGlassQuality frostedGlassQuality = FrostedGlassQuality::Auto;
        float frostedGlassCacheMargin = 192.0f;
        unsigned int frostedGlassInteractiveFps = 30;
        bool frostedGlassPreferGpu = true;
        FrostedGlassMoveResizeMode frostedGlassMoveResizeMode = FrostedGlassMoveResizeMode::SolidColor;
        float frostedGlassOutlineThickness = 4.0f;
        bool showFpsOverlay = false;
    };

    class Window final : private LKT::NonCopyable
    {
    public:
        Window() = default;
        ~Window();

        bool Create(const WindowOptions& options = {});
        void Show(int command = SW_SHOWNORMAL);
        void Hide();
        void Minimize();
        void Maximize();
        void Restore();
        // Avoid the IsMinimized/IsMaximized macros from <windowsx.h>.
        bool IsWindowMinimized() const noexcept;
        bool IsWindowMaximized() const noexcept;
        // LumaUI-rendered Window menu, anchored in client DIPs (normally below an icon).
        void ShowSystemMenu();
        void ShowSystemMenu(Point clientPosition);
        void ShowSystemMenu(Point clientPosition, UIElement* owner);
        void Close();
        void Destroy();
        void Invalidate();
        // Coalesced pointer re-hit after layout, scroll or popup changes. No timer.
        void RequestPointerRefresh() noexcept;
        void RequestLayout();
        void RefreshHoverToolTip(UIElement* element);
        void SetScreenBounds(int x, int y, int widthPixels, int heightPixels, bool noActivate = false);

        // Takes ownership of content.
        void SetContent(UIElement* content);
        // Custom-caption mode only. Takes ownership of an unattached visual root
        // on success; failure leaves ownership with the caller. nullptr restores
        // the built-in caption. The root shares normal input, focus and bindings.
        bool SetCaptionContent(UIElement* content);
        UIElement* CaptionContent() const noexcept
        {
            return m_captionContent;
        }
        // Draw a hidden Window's actual visual tree into an existing D2D frame.
        // The caller owns BeginDraw/EndDraw, transform and outer clipping. The
        // clip is in this Window's local DIPs. No input, HWND showing or Clear()
        // occurs here; visible Windows cannot be rendered through this path.
        bool RenderPreview(RenderContext& destination, const Rect& clip);


        UIElement* Content() const noexcept
        {
            return m_content;
        }

        // Takes ownership on success; on failure the caller retains ownership.
        // Panels must be unattached. They remain alive until Window destruction;
        // Close()/Open() hide/reuse them without deleting event senders.
        FloatPanel* AddFloatPanel(FloatPanel* panel);
        // Ownership transfers only on success. Badge has no hit-test/focus surface.
        Badge* AddBadge(Badge* badge);
        LKT::usize BadgeCount() const noexcept;
        Badge* BadgeAt(LKT::usize index) const noexcept;
        void ArrangeBadges();
        // Internal lifetime/geometry service shared by attached floating containers.
        void DetachPlacementTarget(UIElement* target) noexcept;
        bool PlacementTargetViewport(UIElement* target, Rect& viewport, Rect& clip) const noexcept;
        LKT::usize FloatPanelCount() const noexcept;
        FloatPanel* FloatPanelAt(LKT::usize index) const noexcept;
        bool BringFloatPanelToFront(FloatPanel* panel);
        Rect FloatPanelViewport() const noexcept;
        UIElement* AutomationRootAt(LKT::usize index) const noexcept;
        LKT::usize AutomationRootCount() const noexcept;

        UIElement* FindName(const LKT::String& name) const;

        UIElement* FindName(const wchar_t* name) const
        {
            return FindName(LKT::String(name));
        }

        // All modal content is hosted by FloatPanel (Dialog/Drawer); no second modal layer.
        bool HasModal() const noexcept
        {
            return TopModalPanel() != nullptr;
        }

        FloatPanel* ActiveModalPanel() const noexcept
        {
            return TopModalPanel();
        }

        bool ShowPopup(UIElement* content,
                       const Rect& bounds,
                       UIElement* owner = nullptr,
                       bool preserveOwnerFocus = false);
        void ClosePopup();
        // Disconnect an owner that is being removed. Content is destroyed by a
        // generation-tagged posted close, never inside its own input callback.
        void DetachPopupOwner(UIElement* owner) noexcept;

        bool HasPopup() const noexcept
        {
            return m_popup != nullptr;
        }

        bool IsPopupOpenFor(const UIElement* owner) const noexcept
        {
            return m_popup != nullptr && m_popupOwner == owner;
        }

        UIElement* PopupContent() const noexcept
        {
            return m_popup;
        }

        HWND Handle() const noexcept
        {
            return m_hwnd;
        }

        HWND OwnerHandle() const noexcept
        {
            return m_owner;
        }

        void SetTitle(const LKT::String& title);

        // Update application-owned title text/buttons after title, native Window
        // state, theme/accent or caption composition changes. Install the handler
        // after constructing the caption and perform initial synchronization.
        typedef void (*CaptionChangedHandler)(Window& sender, void* context);
        void SetCaptionChangedHandler(CaptionChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_captionChanged = handler;
                m_captionChangedContext = context;
            }
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        float CaptionHeight() const noexcept
        {
            if (!m_customCaption)
                return 0.0f;
            const float nativeBottom = m_systemCaptionButtons
                                           ? m_systemCaptionButtonsBounds.y + m_systemCaptionButtonsBounds.height
                                           : 0.0f;
            return nativeBottom > m_captionHeight ? nativeBottom : m_captionHeight;
        }

        bool SystemCaptionButtons() const noexcept
        {
            return m_systemCaptionButtons;
        }

        // True when the Glass surface owns caption pixels and mouse tracking.
        // The HTMINBUTTON/HTMAXBUTTON/HTCLOSE and WM_SYSCOMMAND contracts remain
        // native, but these are not DWM-rendered button pixels in this mode.
        bool SystemCaptionButtonsComposited() const noexcept
        {
            return m_systemCaptionButtons && m_frostedGlassEnabled;
        }

        // Client DIP bounds. Native mode measures DWM and retains the last useful
        // measurement while hidden/minimized; Glass mode owns 46-DIP caption slots.
        Rect SystemCaptionButtonsBounds() const noexcept
        {
            return m_systemCaptionButtonsBounds;
        }

        // Reserved width includes the frame inset to the right of the buttons.
        // CaptionContent is arranged in the remaining left-hand client area.
        float SystemCaptionButtonsWidth() const noexcept
        {
            return m_systemCaptionButtons ? m_systemCaptionButtonsReservedWidth : 0.0f;
        }

        void SetTitle(const wchar_t* title)
        {
            SetTitle(LKT::String(title));
        }

        void SetBackColor(const Color& color) noexcept
        {
            if (!CheckAccess())
                return;
            m_backColor = color;
            m_backColorExplicit = true;
            Invalidate();
        }

        const Color& BackColor() const noexcept
        {
            return m_backColor;
        }

        // Compatibility aliases for pre-v1.17.3 code.
        void SetBackground(const Color& color) noexcept
        {
            SetBackColor(color);
        }

        const Color& Background() const noexcept
        {
            return BackColor();
        }

        // Automatic snapshots follow enable, client position/size changes and
        // Window activation. Background desktop/window activity is not monitored.
        void SetFrostedGlassEnabled(bool value) noexcept;

        bool FrostedGlassEnabled() const noexcept
        {
            return m_frostedGlassEnabled;
        }

        void SetFrostedGlassBlurRadius(float value) noexcept;

        float FrostedGlassBlurRadius() const noexcept
        {
            return m_frostedGlassBlurRadius;
        }

        void SetFrostedGlassQuality(FrostedGlassQuality value) noexcept;

        FrostedGlassQuality FrostedGlassQualityMode() const noexcept
        {
            return m_frostedGlassQuality;
        }

        void SetFrostedGlassCacheMargin(float value) noexcept;

        float FrostedGlassCacheMargin() const noexcept
        {
            return m_frostedGlassCacheMargin;
        }

        void SetFrostedGlassInteractiveFps(unsigned int value) noexcept;

        unsigned int FrostedGlassInteractiveFps() const noexcept
        {
            return m_frostedGlassInteractiveFps;
        }

        void SetFrostedGlassPreferGpu(bool value) noexcept;

        bool FrostedGlassPreferGpu() const noexcept
        {
            return m_frostedGlassPreferGpu;
        }

        void SetFrostedGlassMoveResizeMode(FrostedGlassMoveResizeMode value) noexcept;

        FrostedGlassMoveResizeMode FrostedGlassMoveResizeModeValue() const noexcept
        {
            return m_frostedGlassMoveResizeMode;
        }

        void SetFrostedGlassOutlineThickness(float value) noexcept;

        float FrostedGlassOutlineThickness() const noexcept
        {
            return m_frostedGlassOutlineThickness;
        }

        bool FrostedGlassGpuAccelerated() const noexcept;
        bool FrostedGlassWorkerActive() const noexcept;
        bool FrostedGlassWorkerBusy() const noexcept;
        void SetFrostedGlassTint(const Color& color) noexcept;
        void ClearFrostedGlassTint() noexcept;
        Color FrostedGlassTint() const noexcept;
        // Explicit one-shot refresh; does not start background monitoring.
        bool RefreshFrostedGlass();

        bool FrostedGlassCaptureExclusionActive() const noexcept
        {
            return m_frostCaptureExclusionActive;
        }

        void SetTheme(ThemeKind kind) noexcept;

        ThemeKind Theme() const noexcept
        {
            return m_theme.kind;
        }

        void SetThemeAccent(const Color& color) noexcept;
        void SetFpsOverlayEnabled(bool value) noexcept;

        bool FpsOverlayEnabled() const noexcept
        {
            return m_showFpsOverlay;
        }

        float CurrentFps() const noexcept
        {
            return m_currentFps;
        }

        float LastFrameMs() const noexcept
        {
            return m_lastFrameMs;
        }

        unsigned long long CurrentRenderPassId() const noexcept
        {
            return m_renderPassId;
        }

        void ClearThemeAccent() noexcept;

        bool HasThemeAccentOverride() const noexcept
        {
            return m_themeAccentExplicit;
        }

        const ThemePalette& ThemePaletteValue() const noexcept
        {
            return m_theme;
        }

        Color ThemeColorValue(ThemeColorRole role) const noexcept
        {
            return LUI::ThemeColor(m_theme, role);
        }

        // Elements with frame-based visuals register with the existing 10 ms master timer.
        void RegisterAnimationClient(UIElement* element);
        void UnregisterAnimationClient(UIElement* element);

        unsigned int Dpi() const noexcept
        {
            return m_dpi;
        }

        float DpiScale() const noexcept
        {
            return static_cast<float>(m_dpi) / 96.0f;
        }

        void SetQuitOnClose(bool value) noexcept
        {
            m_quitOnClose = value;
        }

        bool QuitOnClose() const noexcept
        {
            return m_quitOnClose;
        }

        bool IsVisible() const noexcept
        {
            return m_hwnd && ::IsWindowVisible(m_hwnd) != FALSE;
        }

        typedef void (*AcceleratorHandler)(Window& sender, unsigned int commandId, void* context);
        bool AddAccelerator(unsigned int commandId,
                            unsigned int virtualKey,
                            bool control,
                            bool alt,
                            bool shift,
                            AcceleratorHandler handler,
                            void* context = nullptr);
        void ClearAccelerators() noexcept;

        bool FocusElement(UIElement* element);
        // Hide a retained subtree safely: end capture/hover and close its popup,
        // moving keyboard focus to fallback only when focus was inside the subtree.
        void DeactivateSubtree(UIElement* root, UIElement* fallback = nullptr);
        bool FocusNext(bool reverse = false);

        UIElement* FocusedElement() const noexcept
        {
            return m_focused;
        }

        bool FocusTransitionAnimating() const noexcept
        {
            return false;
        } // compatibility: Window-level focus animation was removed in v1.15.4

        bool CheckAccess() const noexcept;

        ResourceDictionary& Resources() noexcept
        {
            return m_resources;
        }

        const ResourceDictionary& Resources() const noexcept
        {
            return m_resources;
        }

        void ReplaceResources(ResourceDictionary& resources)
        {
            m_resources.Swap(resources);
        }

        // Set before constructing/attaching content. Relative disk ImageControl
        // sources resolve here, never by changing the process current directory.
        void SetAssetBaseDirectory(const LKT::String& directory);
        const LKT::String& AssetBaseDirectory() const noexcept { return m_assetBaseDirectory; }
        LKT::String ResolveAssetPath(const LKT::String& source) const;

        ResourceArchive& AssetResources() noexcept
        {
            return m_assetResources;
        }

        const ResourceArchive& AssetResources() const noexcept
        {
            return m_assetResources;
        }

        BindingManager& Bindings() noexcept
        {
            return m_bindings;
        }

        AnimationManager& Animations() noexcept
        {
            return m_animations;
        }

        const AnimationManager& Animations() const noexcept
        {
            return m_animations;
        }

        int DipToPixelsValue(float dips) const noexcept
        {
            return DipToPixels(dips);
        }

        float PixelsToDipValue(float pixels) const noexcept
        {
            return PixelsToDip(pixels);
        }

        POINT ClientDipToScreen(Point point) const noexcept;
        Point ScreenPixelToClientDip(POINT point) const noexcept;
        RECT ElementScreenRect(const UIElement* element) const noexcept;
        UIElement* HitTestScreenPoint(POINT screenPoint) const noexcept;

    private:
        friend class Application;

        static constexpr const wchar_t* WindowClassName = L"LumaUI.NativeWindow.v12018";
        static constexpr UINT PopupCloseMessage = WM_APP + 0x314;
        static constexpr UINT PointerRefreshMessage = WM_APP + 0x319;
        static constexpr UINT FrostRefreshMessage = WM_APP + 0x315;
        static constexpr UINT FrostWorkerReadyMessage = WM_APP + 0x316;

        static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
        LRESULT WndProc(UINT message, WPARAM wParam, LPARAM lParam);
        bool RegisterWindowClass();
        bool CreateDeviceResources();
        void DiscardDeviceResources();
        friend class FloatPanel;
        FloatPanel* TopModalPanel() const noexcept;
        bool HandleFloatPanelEscape();
        void BeginModalPanelFocus(FloatPanel* panel);
        void FinishModalPanelFocus(FloatPanel* panel);
        bool IsInFloatingScope(const UIElement* element, const FloatPanel* root) const noexcept;
        FloatPanel* TopInteractivePopover() const noexcept;
        void UpdateFloatPanelPresentations(ULONGLONG now);
        void DismissOutsideFloatPopovers(Point point);
        FloatPanel* FindFloatPanelTrigger(UIElement* target) const noexcept;
        bool InvokeFloatPanelKey(WPARAM key, bool repeat, bool control, bool alt);
        FloatPanel* m_floatTriggerPressed = nullptr;
        unsigned long long m_floatTriggerGeneration = 0;
        void ArrangeFloatPanels();
        void UpdateFloatPanelAutoHide(ULONGLONG now);
        void RenderFloatPanels(RenderContext& context);
        UIElement* HitTestFloatPanels(Point point) const noexcept;
        void CollectFloatPanelFocus(LKT::PointerArray& elements) const;
        bool ProcessFloatPanelAccessKey(wchar_t key);
        void DeactivateFloatPanel(FloatPanel* panel);
        void ReleaseFloatPanelFocusOnPointerDown(UIElement* target);
        void ClearFloatPanels() noexcept;
        void ClearBadges() noexcept;
        void LayoutContent();
        void Paint();
        void UpdateDpi(unsigned int dpi = 0);
        float PixelsToDip(float pixels) const noexcept;
        int DipToPixels(float dips) const noexcept;
        Point ClientPointFromLParam(LPARAM lParam) const noexcept;
        void ProcessMouseMove(Point point, bool leftDown);
        void UpdatePointerCursor(Point point);
        void BeginPointerCapture(UIElement* target, Point point);
        void CancelPointerCapture();
        void RefreshPointerState();
        void ProcessMouseLeave();
        void ProcessMouseDown(Point point);
        void ProcessMouseUp(Point point);
        void ProcessMouseDoubleClick(Point point);
        void ProcessMouseWheel(Point point, int delta);
        bool ProcessKeyDown(WPARAM wParam, LPARAM lParam);
        bool ProcessKeyUp(WPARAM wParam, LPARAM lParam);
        bool ProcessContextMenu(Point clientPoint, bool keyboard);
        bool ProcessAccelerator(WPARAM wParam);
        bool ProcessAccessKey(wchar_t key);
        void ProcessTextInput(WPARAM wParam);
        void ProcessImeComposition(LPARAM lParam);
        void UpdateImeWindow();
        void ScheduleToolTip(UIElement* element, Point point);
        void CancelToolTip();
        void ShowScheduledToolTip();
        void OnMasterTimer(ULONGLONG now);
        UIElement* FindFocusableAncestor(UIElement* element) const noexcept;
        bool IsCaptionContentElement(const UIElement* element) const noexcept;
        void ClearInteractionState();
        void ClearPointerHoverState();
        UIElement* InputRoot() const noexcept;
        void ClosePopupNow(bool restoreOwnerFocus = true);
        UIElement* HitTestInput(Point point) const noexcept;
        void DrawCaption(RenderContext& context);
        bool RefreshSystemCaptionButtonsBounds() noexcept;
        bool UpdateSystemCaptionFrame() noexcept;
        void ClearSystemCaptionButtonSurface() noexcept;
        Rect CompositedCaptionButtonRect(int hit) const noexcept;
        int CompositedCaptionButtonAt(Point point) const noexcept;
        bool SystemCaptionButtonEnabled(int hit) const noexcept;
        void CancelCompositedCaptionTracking() noexcept;
        bool HandleCompositedCaptionMouse(UINT message, WPARAM wParam, LPARAM lParam) noexcept;
        void DrawCompositedCaptionButtons(RenderContext& context);
        void DrawWindowBack(RenderContext& context);
        void DrawFpsOverlay(RenderContext& context);
        void UpdateFpsStatistics(ULONGLONG now) noexcept;
        void UpdatePerformanceDiagnostics() noexcept;
        void CountVisualTree(UIElement* root, unsigned int& total, unsigned int& rendered) const noexcept;
        void ScheduleFrostedGlassRefresh(bool forceCapture = false);
        bool RefreshFrostedGlassNow(bool forceCapture = false, bool interactive = false);
        bool RequestFrostedGlassWorker(bool forceCapture, bool interactive);
        bool EnsureFrostedGlassWorker();
        void StopFrostedGlassWorker() noexcept;
        void ConsumeFrostedGlassWorkerResult();
        void QueueFrostedGeometryRefresh() noexcept;
        void EvaluateFrostedGlassGeometryChange();
        void UpdateFrostedGlassRegionBaseline() noexcept;
        void SetFrostedGeometryFallbackActive(bool value) noexcept;
        void UpdateFrostedOutlineRegion() noexcept;
        void ClearFrostedOutlineRegion() noexcept;
        float ResolveFrostedGlassScale(bool interactive) const noexcept;
        bool ApplyFrostCaptureExclusion(bool value) noexcept;
        RECT ClientScreenPixelRect() const noexcept;
        bool HandleCaptionMouseMove(Point point);
        bool HandleCaptionMouseDown(Point point);
        bool HandleCaptionMouseUp(Point point);
        bool HandleCaptionDoubleClick(Point point);
        int CaptionButtonAt(Point point) const noexcept;
        Rect CaptionButtonRect(int button) const noexcept;
        bool IsCaptionPoint(Point point) const noexcept;
        bool IsCaptionDragPoint(Point point) const noexcept;
        void NotifyCaptionChanged();
        LRESULT HitTestResizeBorder(LPARAM lParam) const noexcept;

        struct AcceleratorEntry
        {
            unsigned int commandId = 0;
            unsigned int virtualKey = 0;
            bool control = false;
            bool alt = false;
            bool shift = false;
            AcceleratorHandler handler = nullptr;
            void* context = nullptr;
        };

        HWND m_hwnd = nullptr;
        HWND m_owner = nullptr;
        ID2D1HwndRenderTarget* m_renderTarget = nullptr;
        UIElement* m_content = nullptr;
        UIElement* m_captionContent = nullptr;
        LKT::PointerArray m_floatPanels;
        LKT::PointerArray m_badges;
        UIElement* m_popup = nullptr;
        UIElement* m_popupOwner = nullptr;
        unsigned int m_popupGeneration = 0;
        Rect m_popupBounds{};
        UIElement* m_hovered = nullptr;
        UIElement* m_captured = nullptr;
        HCURSOR m_capturedCursor = nullptr;
        bool m_pointerRefreshPosted = false;
        UIElement* m_focused = nullptr;
        UIElement* m_toolTipTarget = nullptr;
        LKT::String m_toolTipText;
        ULONGLONG m_toolTipDueTick = 0;
        Point m_lastMousePoint{};
        Color m_backColor = Color::FromRgb(17, 24, 39);
        LKT::String m_title = L"LumaUI";
        bool m_customCaption = true;
        float m_captionHeight = 40.0f;
        bool m_systemCaptionButtons = false;
        bool m_systemCaptionButtonsMeasured = false;
        Rect m_systemCaptionButtonsBounds{};
        float m_systemCaptionButtonsReservedWidth = 0.0f;
        // Preserve unclipped measured size across small hidden preview layouts.
        Rect m_systemCaptionButtonsLastMeasuredBounds{};
        float m_systemCaptionButtonsLastMeasuredReservedWidth = 0.0f;
        // Native hit codes, independent of UIElement focus/capture and of the
        // legacy built-in caption's client-button state below.
        int m_compositedCaptionHover = 0;
        int m_compositedCaptionPressed = 0;
        int m_captionHoverButton = 0;
        int m_captionPressedButton = 0;
        CaptionChangedHandler m_captionChanged = nullptr;
        void* m_captionChangedContext = nullptr;
        bool m_notifyingCaptionChanged = false;
        unsigned int m_dpi = 96;
        bool m_trackingMouse = false;
        bool m_quitOnClose = true;
        bool m_closeOnDeactivate = false;
        bool m_closeOnEscape = false;
        ToolTip m_toolTip;
        LKT::String m_assetBaseDirectory;
        ResourceDictionary m_resources;
        ResourceArchive m_assetResources;
        BindingManager m_bindings;
        AnimationManager m_animations;
        LKT::PointerArray m_animationClients;
        LKT::PointerArray m_accelerators;
        ThemePalette m_theme = CreateThemePalette(ThemeKind::Dark);
        Color m_themeAccentOverride = Color::FromRgb(124, 58, 237);
        bool m_themeAccentExplicit = false;
        bool m_backColorExplicit = false;

        FrostedGlassBackdrop* m_frostedGlass = nullptr;
        FrostedGlassWorker* m_frostedGlassWorker = nullptr;
        bool m_frostedGlassEnabled = false;
        float m_frostedGlassBlurRadius = 18.0f;
        Color m_frostedGlassTint = Color::FromArgb(112, 17, 24, 39);
        bool m_frostedGlassTintExplicit = false;
        bool m_frostCaptureExclusionActive = false;
        bool m_frostRefreshPosted = false;
        bool m_frostRefreshForce = false;
        bool m_frostedGlassFrontInteractive = false;
        bool m_inSizeMove = false;
        FrostedGlassQuality m_frostedGlassQuality = FrostedGlassQuality::Auto;
        float m_frostedGlassCacheMargin = 192.0f;
        unsigned int m_frostedGlassInteractiveFps = 30;
        bool m_frostedGlassPreferGpu = true;
        FrostedGlassMoveResizeMode m_frostedGlassMoveResizeMode = FrostedGlassMoveResizeMode::SolidColor;
        float m_frostedGlassOutlineThickness = 4.0f;
        bool m_frostedOutlineRegionApplied = false;
        bool m_frostedOutlineLayoutPending = false;
        bool m_frostedGlassUseSolidBack = false;
        bool m_frostedGeometryPending = false;
        ULONGLONG m_frostedGeometryDueTick = 0;
        RECT m_frostedRegionBaseline{};
        bool m_frostedRegionBaselineValid = false;
        bool m_showFpsOverlay = false;
        ULONGLONG m_lastPaintTick = 0;
        ULONGLONG m_fpsSampleStartTick = 0;
        unsigned int m_fpsSampleFrames = 0;
        float m_currentFps = 0.0f;
        float m_lastFrameMs = 0.0f;
        unsigned int m_totalUiElements = 0;
        unsigned int m_renderedUiElements = 0;
        unsigned long long m_workingSetBytes = 0;
        unsigned long long m_privateBytes = 0;
        unsigned long long m_renderPassId = 0;
    };
}
