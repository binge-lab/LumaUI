#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/Button.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class PopoverPopup;
    enum class PopoverTrigger
    {
        Click,
        Hover,
        Focus
    };
    enum class PopoverMode
    {
        Normal,
        Confirm
    };
    enum class PopoverConfirmResult
    {
        Close,
        KeepOpen,
        Pending
    };
    enum class PopoverPlacement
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

    // Normal popover and lightweight confirmation share the same owner/popup layer.
    // Children describe the trigger only. No independent public Popconfirm widget.
    class Popover final : public Panel
    {
    public:
        typedef UIElement* (*ContentFactory)(Popover& sender, void* context);
        typedef void (*OpenChangedHandler)(Popover& sender, bool open, void* context);
        typedef bool (*OpeningHandler)(Popover& sender, void* context);
        typedef PopoverConfirmResult (*ConfirmHandler)(Popover& sender, void* context);
        typedef void (*CancelHandler)(Popover& sender, void* context);

        Popover();
        ~Popover() override;
        void SetMode(PopoverMode value);

        PopoverMode Mode() const noexcept
        {
            return m_mode;
        }

        void SetTitle(const LKT::String& value);

        void SetTitle(const wchar_t* value)
        {
            SetTitle(LKT::String(value));
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        void SetContentText(const LKT::String& value);

        void SetContentText(const wchar_t* value)
        {
            SetContentText(LKT::String(value));
        }

        const LKT::String& ContentText() const noexcept
        {
            return m_content;
        }

        void SetDescription(const LKT::String& value)
        {
            SetContentText(value);
        }

        const LKT::String& Description() const noexcept
        {
            return m_content;
        }

        void SetPlacement(PopoverPlacement value) noexcept;

        PopoverPlacement Placement() const noexcept
        {
            return m_placement;
        }

        PopoverPlacement ActualPlacement() const noexcept
        {
            return m_actualPlacement;
        }

        void SetTrigger(PopoverTrigger value) noexcept;

        PopoverTrigger Trigger() const noexcept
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

        void SetPopupWidth(float value) noexcept;

        float PopupWidth() const noexcept
        {
            return m_popupWidth;
        }

        // Confirm mode measures content automatically unless a height is supplied.
        // A nonpositive height restores automatic sizing (normal mode minimum: 128).
        void SetPopupHeight(float value) noexcept;

        float PopupHeight() const noexcept
        {
            return m_popupHeight;
        }

        void SetDisabled(bool value);

        bool Disabled() const noexcept
        {
            return m_disabled;
        }

        bool IsInputEnabled() const noexcept override;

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

        void SetShowIcon(bool value);

        bool ShowIcon() const noexcept
        {
            return m_showIcon;
        }

        void SetIcon(const LKT::String& value);

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        void SetIconColor(const Color& value);
        Color IconColor() const noexcept;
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

        void SetContentFactory(ContentFactory factory, void* context = nullptr) noexcept;
        void SetOpenChangedHandler(OpenChangedHandler handler, void* context = nullptr) noexcept;
        void SetOpeningHandler(OpeningHandler handler, void* context = nullptr) noexcept;
        void SetConfirmHandler(ConfirmHandler handler, void* context = nullptr) noexcept;
        void SetCancelHandler(CancelHandler handler, void* context = nullptr) noexcept;
        bool IsOpen() const noexcept;
        void Open();
        void Close();
        bool Confirm();
        bool Cancel();

        bool IsConfirmPending() const noexcept
        {
            return m_pending;
        }

        // Read inside ConfirmHandler; pass this token back on the UI thread.
        // A result from an old attempt or a dismissed popup is ignored.
        unsigned long long ConfirmationId() const noexcept
        {
            return m_confirmationId;
        }

        bool CompleteConfirm(unsigned long long confirmationId, bool closePopup = true);

        CursorKind QueryCursor(Point point) const noexcept override;
        bool AcceptsPointerAction(Point point) const noexcept override;
        UIElement* HitTest(Point point) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        void AttachToWindow(Window* window) override;
        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnOwnedPopupClosed() override;
        bool GetOwnedPopupBounds(Rect& bounds) override;

        bool WantsPopupOwnerPointerRouting() const noexcept override
        {
            return true;
        }

        bool KeepOwnedPopupOnPointerDown() const noexcept override
        {
            return true;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        friend class PopoverPopup;
        Rect AvailablePopupRect() const noexcept;
        Rect ResolvePopupRect(const Size& popupSize, const Rect& available) noexcept;
        void RefreshPopup(bool layout = true);
        void DetachPopup();

        UIElement* TriggerChild() const noexcept
        {
            return ChildCount() ? ChildAt(0) : nullptr;
        }

        void ClearTriggerPress();
        LKT::String m_title = L"Popover";
        LKT::String m_content = L"Additional information or actions.";
        LKT::String m_okText = L"OK", m_cancelText = L"Cancel", m_icon = L"AlertWarning";
        PopoverMode m_mode = PopoverMode::Normal;
        PopoverTrigger m_trigger = PopoverTrigger::Click;
        PopoverPlacement m_placement = PopoverPlacement::Top;
        PopoverPlacement m_actualPlacement = PopoverPlacement::Top;
        ButtonType m_okType = ButtonType::Primary;
        bool m_arrow = true, m_autoAdjust = true, m_disabled = false;
        bool m_showCancel = true, m_showIcon = true, m_okDanger = false;
        bool m_okDisabled = false, m_cancelDisabled = false, m_iconColorExplicit = false;
        Color m_iconColor{};
        bool m_hovered = false, m_pressed = false, m_opening = false;
        bool m_openNotified = false, m_closeRequested = false, m_confirming = false;
        bool m_pending = false, m_refreshing = false;
        unsigned long long m_confirmationId = 0;
        float m_popupWidth = 300.0f, m_popupHeight = 0.0f;
        PopoverPopup* m_presenter = nullptr; // Owned by Window's popup layer.
        ContentFactory m_factory = nullptr;
        OpenChangedHandler m_openChanged = nullptr;
        OpeningHandler m_onOpening = nullptr;
        ConfirmHandler m_onConfirm = nullptr;
        CancelHandler m_onCancel = nullptr;
        void* m_factoryContext = nullptr;
        void* m_openContext = nullptr;
        void* m_openingContext = nullptr;
        void* m_confirmContext = nullptr;
        void* m_cancelContext = nullptr;
    };
}
