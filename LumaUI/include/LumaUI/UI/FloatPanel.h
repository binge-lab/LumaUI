#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/Button.h>

namespace LUI
{
    enum class FloatPanelMode
    {
        Fixed,
        SnapEdges,
        Free,
        Drawer,
        Popover,
        Dialog
    };

    class FloatPanelContent;

    enum class FloatPanelPlacement
    {
        Top,
        TopLeft,
        TopRight,
        Bottom,
        BottomLeft,
        BottomRight,
        Left,
        LeftTop,
        LeftBottom,
        Right,
        RightTop,
        RightBottom
    };

    enum class FloatPanelTrigger
    {
        Manual,
        Click,
        Hover,
        Focus
    };

    enum class FloatPanelConfirmResult
    {
        Close,
        KeepOpen,
        Pending
    };

    enum class FloatPanelTone
    {
        Info,
        Success,
        Warning,
        Error,
        Loading
    };

    enum class FloatPanelDrawerPlacement
    {
        Left,
        Right,
        Top,
        Bottom
    };

    enum class FloatPanelAutoHideState
    {
        Expanded,
        Collapsing,
        Hidden,
        Revealing
    };

    enum class FloatPanelAnchor
    {
        TopLeft,
        Top,
        TopRight,
        Left,
        Center,
        Right,
        BottomLeft,
        Bottom,
        BottomRight
    };

    enum class FloatPanelEdge : unsigned int
    {
        None = 0,
        Left = 1,
        Right = 2,
        Top = 4,
        Bottom = 8,
        LeftRightBottom = 11,
        All = 15
    };

    inline FloatPanelEdge operator|(FloatPanelEdge left, FloatPanelEdge right) noexcept
    {
        return static_cast<FloatPanelEdge>(static_cast<unsigned int>(left) | static_cast<unsigned int>(right));
    }

    // Persistent, windowless floating container. Window owns hosted panels separately
    // from its normal content and from the transient PopupMenu layer.
    // Add children before Window::AddFloatPanel(), or call RequestLayout afterwards.
    class FloatPanel final : public Panel
    {
    public:
        typedef void (*OpenChangedHandler)(FloatPanel& sender, bool open, void* context);
        typedef void (*PositionChangedHandler)(FloatPanel& sender, Point position, FloatPanelEdge edge, void* context);

        FloatPanel();
        ~FloatPanel() override;
        // AnchorTarget positions a Popover OUTSIDE its trigger. PlacementTarget
        // remains the optional containing viewport for all modes; they are distinct.
        void SetAnchorTarget(UIElement* target);

        UIElement* AnchorTarget() const noexcept
        {
            return m_anchorTarget;
        }

        void SetAnchorTargetName(const LKT::String& name);

        const LKT::String& AnchorTargetName() const noexcept
        {
            return m_anchorTargetName;
        }

        void SetPlacement(FloatPanelPlacement value) noexcept;

        FloatPanelPlacement Placement() const noexcept
        {
            return m_placement;
        }

        FloatPanelPlacement ActualPlacement() const noexcept
        {
            return m_actualPlacement;
        }

        void SetTrigger(FloatPanelTrigger value) noexcept;

        FloatPanelTrigger Trigger() const noexcept
        {
            return m_trigger;
        }

        void SetArrow(bool value) noexcept;

        bool Arrow() const noexcept
        {
            return m_arrow;
        }

        void SetAutoAdjustOverflow(bool value) noexcept;

        bool AutoAdjustOverflow() const noexcept
        {
            return m_autoAdjust;
        }

        void SetCloseOnOutsideClick(bool value) noexcept;

        bool CloseOnOutsideClick() const noexcept
        {
            return m_closeOnOutside;
        }

        void SetTriggerDelays(unsigned int openDelay, unsigned int closeDelay) noexcept;
        void SetDisabled(bool value);

        bool Disabled() const noexcept
        {
            return m_disabled;
        }

        // Shared presentation controls. Drawer* methods remain source-compatible.
        bool IsModalPresentation() const noexcept;

        void SetMask(bool value) noexcept
        {
            SetDrawerMask(value);
        }

        bool Mask() const noexcept
        {
            return DrawerMask();
        }

        void SetMaskClosable(bool value) noexcept
        {
            SetDrawerMaskClosable(value);
        }

        bool MaskClosable() const noexcept
        {
            return DrawerMaskClosable();
        }

        void SetKeyboardDismiss(bool value) noexcept
        {
            SetDrawerKeyboard(value);
        }

        bool KeyboardDismiss() const noexcept
        {
            return DrawerKeyboard();
        }

        void SetClosable(bool value) noexcept;

        bool Closable() const noexcept
        {
            return DrawerClosable();
        }

        void SetMaskColor(const Color& value) noexcept
        {
            SetDrawerMaskColor(value);
        }

        void SetTransitionDuration(unsigned int value) noexcept
        {
            SetDrawerDuration(value);
        }

        unsigned int TransitionDuration() const noexcept
        {
            return DrawerDuration();
        }

        // Optional standard contents. Explicit child layouts take precedence.
        // No public Popover/ModalDialog class or duplicate floating layer exists.
        void SetDescription(const LKT::String& value);

        const LKT::String& Description() const noexcept
        {
            return m_description;
        }

        void SetConfirmation(bool value);

        bool Confirmation() const noexcept
        {
            return m_confirmation;
        }

        void SetOkText(const LKT::String& value);

        const LKT::String& OkText() const noexcept
        {
            return m_okText;
        }

        void SetCancelText(const LKT::String& value);

        const LKT::String& CancelText() const noexcept
        {
            return m_cancelText;
        }

        void SetShowCancel(bool value);

        bool ShowCancel() const noexcept
        {
            return m_showCancel;
        }

        void SetOkType(ButtonType value);

        ButtonType OkType() const noexcept
        {
            return m_okType;
        }

        void SetOkDanger(bool value);

        bool OkDanger() const noexcept
        {
            return m_okDanger;
        }

        void SetOkDisabled(bool value);

        bool OkDisabled() const noexcept
        {
            return m_okDisabled;
        }

        void SetCancelDisabled(bool value);

        bool CancelDisabled() const noexcept
        {
            return m_cancelDisabled;
        }

        void SetShowIcon(bool value);

        bool ShowIcon() const noexcept
        {
            return m_showIcon;
        }

        void SetIcon(const LKT::String& value);
        void SetIconColor(const Color& value);

        bool HasIconColor() const noexcept
        {
            return m_contentIconColorExplicit;
        }

        Color IconColor() const noexcept
        {
            return m_contentIconColor;
        }

        const LKT::String& IconName() const noexcept
        {
            return m_contentIcon;
        }

        void SetTone(FloatPanelTone value);

        FloatPanelTone Tone() const noexcept
        {
            return m_tone;
        }

        void SetActionText(const LKT::String& value);

        const LKT::String& ActionText() const noexcept
        {
            return m_actionText;
        }

        typedef bool (*OpeningHandler)(FloatPanel&, void* context);
        typedef FloatPanelConfirmResult (*ConfirmHandler)(FloatPanel&, void* context);
        typedef void (*CancelHandler)(FloatPanel&, void* context);
        typedef void (*ActionHandler)(FloatPanel&, void* context);
        void SetOpeningHandler(OpeningHandler handler, void* context = nullptr) noexcept;
        void SetConfirmHandler(ConfirmHandler handler, void* context = nullptr) noexcept;
        void SetCancelHandler(CancelHandler handler, void* context = nullptr) noexcept;
        void SetActionHandler(ActionHandler handler, void* context = nullptr) noexcept;
        bool Confirm();
        bool Cancel();
        void InvokeAction();

        bool IsConfirmPending() const noexcept
        {
            return m_confirmPending;
        }

        unsigned long long ConfirmationId() const noexcept
        {
            return m_confirmationId;
        }

        // UI-thread completion; stale tokens are rejected after close/reopen/retry.
        bool CompleteConfirm(unsigned long long token, bool close = true);

        // Reusable timed feedback for ordinary FloatPanels (milliseconds; 0 = pinned).
        // The Window's existing master clock handles this without a new timer.
        void SetAutoCloseDelay(unsigned int milliseconds) noexcept;

        unsigned int AutoCloseDelay() const noexcept
        {
            return m_autoCloseDelay;
        }

        void RestartAutoClose() noexcept;
        void SetPauseOnHover(bool value) noexcept;

        bool PauseOnHover() const noexcept
        {
            return m_pauseOnHover;
        }

        void SetShowAutoCloseProgress(bool value) noexcept;

        bool ShowAutoCloseProgress() const noexcept
        {
            return m_showAutoCloseProgress;
        }

        float AutoCloseRemaining() const noexcept;

        // Drawer mode is another presentation of this same container. Keep Width /
        // Height unset; DrawerSize specifies its depth, with the other axis stretched.
        void SetDrawerPlacement(FloatPanelDrawerPlacement value) noexcept;
        FloatPanelDrawerPlacement DrawerPlacement() const noexcept;
        void SetDrawerSize(float value) noexcept;
        float DrawerSize() const noexcept;
        void SetDrawerDuration(unsigned int value) noexcept;
        unsigned int DrawerDuration() const noexcept;
        void SetDrawerMask(bool value) noexcept;
        bool DrawerMask() const noexcept;
        void SetDrawerMaskClosable(bool value) noexcept;
        bool DrawerMaskClosable() const noexcept;
        void SetDrawerKeyboard(bool value) noexcept;
        bool DrawerKeyboard() const noexcept;
        void SetDrawerClosable(bool value) noexcept;
        bool DrawerClosable() const noexcept;
        void SetDrawerMaskColor(const Color& value) noexcept;
        Color DrawerMaskColor() const noexcept;
        typedef void (*AfterOpenChangedHandler)(FloatPanel&, bool open, void* context);
        void SetAfterOpenChangedHandler(AfterOpenChangedHandler handler, void* context = nullptr) noexcept;
        bool IsPresented() const noexcept;
        bool IsDrawerAnimating() const noexcept;
        float DrawerProgress() const noexcept;
        Rect DrawerCloseBounds() const noexcept;
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& radius) const noexcept override;
        float FocusVisualPadding() const noexcept override;

        // Named targets rebind after XAML loading. A missing/detached target hides
        // the panel; it never silently falls back to unrestricted Window movement.
        void SetPlacementTarget(UIElement* target);

        UIElement* PlacementTarget() const noexcept
        {
            return m_placementTarget;
        }

        void SetPlacementTargetName(const LKT::String& name);

        const LKT::String& PlacementTargetName() const noexcept
        {
            return m_placementTargetName;
        }

        void ClearPlacementTarget();

        bool HasPlacementTarget() const noexcept
        {
            return m_targetRequired;
        }

        bool PlacementTargetAvailable() const noexcept
        {
            return m_targetAvailable;
        }

        void SetMode(FloatPanelMode value) noexcept;
        FloatPanelMode Mode() const noexcept;
        void SetAnchor(FloatPanelAnchor value) noexcept;
        FloatPanelAnchor Anchor() const noexcept;
        void SetOffset(Point value) noexcept;
        Point Offset() const noexcept;
        // Coordinates are DIPs relative to the attached target, or the Window content viewport when unattached.
        // Setting an absolute position switches the anchor to TopLeft, not the mode.
        void SetPosition(Point value) noexcept;
        Point Position() const noexcept;
        void SetSnapEdges(FloatPanelEdge value) noexcept;
        FloatPanelEdge SnapEdges() const noexcept;
        FloatPanelEdge SnappedEdge() const noexcept;
        // Opt-in edge auto-hide. Only effective in SnapEdges with an allowed edge.
        // Auto-hide retains the expanded layout, contents, selection and open state.
        void SetAutoHide(bool value) noexcept;
        bool AutoHide() const noexcept;
        void SetAutoHideDelay(unsigned int milliseconds) noexcept;
        unsigned int AutoHideDelay() const noexcept;
        void SetAutoHideRevealDelay(unsigned int milliseconds) noexcept;
        unsigned int AutoHideRevealDelay() const noexcept;
        void SetAutoHideDuration(unsigned int milliseconds) noexcept;
        unsigned int AutoHideDuration() const noexcept;
        void SetAutoHideLineThickness(float value) noexcept;
        float AutoHideLineThickness() const noexcept;
        void SetAutoHideRevealDistance(float value) noexcept;
        float AutoHideRevealDistance() const noexcept;
        void SetAutoHideLineColor(const Color& value) noexcept;
        void ClearAutoHideLineColor() noexcept;
        Color AutoHideLineColor() const noexcept;
        FloatPanelAutoHideState AutoHideState() const noexcept;
        bool IsAutoHidden() const noexcept;
        // Expand immediately without stealing focus. Does not reopen a closed panel.
        void Reveal();
        Rect AutoHideStripRect() const noexcept;
        Rect PresentationBounds() const noexcept;
        void SetEdgeMargin(float value) noexcept;
        float EdgeMargin() const noexcept;
        void SetDragHandleVisible(bool value) noexcept;
        bool DragHandleVisible() const noexcept;
        void SetDragHandleHeight(float value) noexcept;
        float DragHandleHeight() const noexcept;
        void SetTitle(const LKT::String& value);
        const LKT::String& Title() const noexcept;
        void SetPadding(const Thickness& value) noexcept;
        const Thickness& Padding() const noexcept;
        void SetOrientation(Orientation value) noexcept;
        Orientation GetOrientation() const noexcept;
        void SetSpacing(float value) noexcept;
        float Spacing() const noexcept;
        void SetOpen(bool value);
        bool IsOpen() const noexcept;
        void Open();
        void Close();
        void Toggle();
        bool IsDragging() const noexcept;
        void CancelDrag();
        void BringToFront();
        void SetOpenChangedHandler(OpenChangedHandler handler, void* context = nullptr) noexcept;
        // Called once after a completed drag, not on every pointer move/resize.
        // Callbacks may change panel state, but must not delete sender synchronously.
        void SetPositionChangedHandler(PositionChangedHandler handler, void* context = nullptr) noexcept;

        void SetBorderColor(const Color& value) noexcept override;
        void SetBorderThickness(float value) noexcept override;
        float BorderThickness() const noexcept override;
        void SetCornerRadius(float value) noexcept override;
        float CornerRadius() const noexcept override;
        bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept override;
        bool IsInputEnabled() const noexcept override;
        void Render(RenderContext& context) override;
        UIElement* HitTest(Point point) override;
        bool AcceptsPointerAction(Point point) const noexcept override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        CursorKind QueryCursor(Point point) const noexcept override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;

    private:
        friend class Window;
        friend class FloatPanelContent;
        void EnsureStandardContent();
        void RefreshStandardContent();
        void InvalidateConfirmation();
        void SyncAnchorTarget();
        void ArrangePopoverInViewport(const Rect& viewport);
        void ArrangeDialogInViewport(const Rect& viewport);
        void DrawPopoverArrow(RenderContext& context);
        void TickPresentation(unsigned long long now,
                              bool pointerInPanel,
                              bool pointerInAnchor,
                              bool focusInPanel,
                              bool focusInAnchor,
                              bool protectedInput,
                              bool paused);
        bool AnchorContains(UIElement* element) const noexcept;
        bool AllowsOpen();
        bool m_opening = false;
        bool m_disabled = false;
        UIElement* m_anchorTarget = nullptr;
        LKT::String m_anchorTargetName;
        bool m_anchorAvailable = false;
        bool m_anchorDetached = false;
        Rect m_anchorRect{};
        FloatPanelPlacement m_placement = FloatPanelPlacement::Top;
        FloatPanelPlacement m_actualPlacement = FloatPanelPlacement::Top;
        FloatPanelTrigger m_trigger = FloatPanelTrigger::Manual;
        bool m_arrow = true;
        bool m_autoAdjust = true;
        bool m_closeOnOutside = true;
        bool m_triggerWasInside = false;
        bool m_triggerDismissed = false;
        unsigned int m_triggerOpenDelay = 100;
        unsigned int m_triggerCloseDelay = 180;
        unsigned long long m_triggerOpenDue = 0;
        unsigned long long m_triggerCloseDue = 0;
        UIElement* m_popoverRestoreFocus = nullptr;
        FloatPanelContent* m_standardContent = nullptr;
        bool m_refreshingContent = false;
        bool m_useStandardContent = false;
        LKT::String m_description;
        bool m_confirmation = false;
        bool m_showCancel = true;
        bool m_showIcon = false;
        bool m_okDanger = false;
        bool m_okDisabled = false;
        bool m_cancelDisabled = false;
        ButtonType m_okType = ButtonType::Primary;
        LKT::String m_okText = L"OK";
        LKT::String m_cancelText = L"Cancel";
        LKT::String m_contentIcon;
        Color m_contentIconColor{};
        bool m_contentIconColorExplicit = false;
        LKT::String m_actionText;
        FloatPanelTone m_tone = FloatPanelTone::Info;
        bool m_confirmPending = false;
        bool m_confirming = false;
        unsigned long long m_confirmationId = 0;
        OpeningHandler m_openingHandler = nullptr;
        void* m_openingContext = nullptr;
        ConfirmHandler m_confirmHandler = nullptr;
        void* m_confirmContext = nullptr;
        CancelHandler m_cancelHandler = nullptr;
        void* m_cancelContext = nullptr;
        ActionHandler m_actionHandler = nullptr;
        void* m_actionContext = nullptr;
        unsigned int m_autoCloseDelay = 0;
        unsigned long long m_autoCloseElapsed = 0;
        unsigned long long m_presentationTick = 0;
        bool m_pauseOnHover = true;
        bool m_showAutoCloseProgress = false;

        void SetDrawerOpen(bool value);
        void ArrangeDrawerInViewport(const Rect& viewport);
        float EvaluateDrawerProgress(unsigned long long now) const noexcept;
        void FinishDrawerTransition();
        void DrawDrawerMask(RenderContext& context);
        void DrawDrawerHeader(RenderContext& context);
        Rect DrawerMaskBounds() const noexcept;
        int DrawerPartAt(Point point) const noexcept;
        FloatPanelDrawerPlacement m_drawerPlacement = FloatPanelDrawerPlacement::Right;
        float m_drawerSize = 360.0f;
        unsigned int m_drawerDuration = 220;
        bool m_drawerMask = true;
        bool m_drawerMaskClosable = true;
        bool m_drawerKeyboard = true;
        bool m_drawerClosable = true;
        Color m_drawerMaskColor = Color::FromArgb(112, 0, 0, 0);
        bool m_drawerAnimating = false;
        float m_drawerProgress = 1.0f;
        float m_drawerFrom = 1.0f;
        unsigned long long m_drawerStart = 0;
        int m_drawerHotPart = 0;
        int m_drawerPressedPart = 0;
        UIElement* m_drawerRestoreFocus = nullptr;
        bool m_drawerFocusPending = false;
        AfterOpenChangedHandler m_afterOpenChanged = nullptr;
        void* m_afterOpenContext = nullptr;

        void ArrangeInViewport(const Rect& viewport);
        void SyncPlacementTarget();
        UIElement* m_placementTarget = nullptr;
        LKT::String m_placementTargetName;
        bool m_targetRequired = false;
        bool m_targetAvailable = true;
        Rect m_attachmentClip{};
        void RefreshPlacement();
        Rect WorkArea(const Rect& viewport) const noexcept;
        Rect DragHandleRect() const noexcept;
        void Snap(Rect& rectangle, const Rect& work, bool chooseEdge);
        void FinishDrag(bool commit);
        Thickness ContentInsets() const noexcept;
        bool AutoHideEffective() const noexcept;
        Rect AutoHideActivationRect() const noexcept;
        Rect AutoHideKeepOpenRect() const noexcept;
        Rect AutoHideContentClip() const noexcept;
        void ResetAutoHide();
        void ResetAutoHideDeadlines() noexcept;
        void SetAutoHideState(FloatPanelAutoHideState state);
        void BeginAutoHideTransition(bool reveal, unsigned long long now);
        void AdvanceAutoHideTransition(unsigned long long now);
        // Called once per existing Window master tick, not from synthetic MouseMove.
        void TickAutoHide(unsigned long long now, bool pointerNearPanel, bool protectedInput, bool paused);

        bool m_autoHide = false;
        unsigned int m_autoHideDelay = 800;
        unsigned int m_autoHideRevealDelay = 80;
        unsigned int m_autoHideDuration = 160;
        float m_autoHideLineThickness = 3.0f;
        float m_autoHideRevealDistance = 12.0f;
        Color m_autoHideLineColor{};
        bool m_autoHideLineColorExplicit = false;
        FloatPanelAutoHideState m_autoHideState = FloatPanelAutoHideState::Expanded;
        float m_revealProgress = 1.0f;
        float m_transitionFrom = 1.0f;
        unsigned long long m_transitionStart = 0;
        unsigned long long m_transitionDuration = 0;
        unsigned long long m_lastAutoHideTick = 0;
        unsigned long long m_hideDue = 0;
        unsigned long long m_revealDue = 0;

        FloatPanelMode m_mode = FloatPanelMode::Fixed;
        FloatPanelAnchor m_anchor = FloatPanelAnchor::BottomRight;
        FloatPanelEdge m_snapEdges = FloatPanelEdge::LeftRightBottom;
        FloatPanelEdge m_snappedEdge = FloatPanelEdge::None;
        Point m_offset{};
        Point m_dragPosition{};
        Point m_dragPointerStart{};
        Point m_dragOrigin{};
        float m_edgeFraction = 0.5f;
        float m_edgeMargin = 12.0f;
        float m_handleHeight = 24.0f;
        float m_spacing = 8.0f;
        float m_borderThickness = 1.0f;
        float m_cornerRadius = 10.0f;
        Thickness m_padding{10.0f};
        Orientation m_orientation = Orientation::Vertical;
        LKT::String m_title;
        Color m_borderColor{};
        bool m_borderColorExplicit = false;
        bool m_showDragHandle = true;
        bool m_open = true;
        bool m_dragging = false;
        bool m_arranging = false;
        bool m_hasViewport = false;
        Rect m_viewport{};
        Rect m_layoutRect{};
        OpenChangedHandler m_openChanged = nullptr;
        void* m_openContext = nullptr;
        PositionChangedHandler m_positionChanged = nullptr;
        void* m_positionContext = nullptr;
    };
}
