#include <LumaUI/UI/Popover.h>
#include "PopoverPopup.h"
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <math.h>

namespace
{
    bool Top(LUI::PopoverPlacement p) noexcept
    {
        return p <= LUI::PopoverPlacement::TopRight;
    }

    bool Bottom(LUI::PopoverPlacement p) noexcept
    {
        return p >= LUI::PopoverPlacement::Bottom && p <= LUI::PopoverPlacement::BottomRight;
    }

    bool Left(LUI::PopoverPlacement p) noexcept
    {
        return p >= LUI::PopoverPlacement::Left && p <= LUI::PopoverPlacement::LeftBottom;
    }

    LUI::PopoverPlacement Opposite(LUI::PopoverPlacement p) noexcept
    {
        const int n = static_cast<int>(p);
        return static_cast<LUI::PopoverPlacement>((n / 3) % 2 == 0 ? n + 3 : n - 3);
    }

    LUI::Rect At(LUI::PopoverPlacement p, LUI::Rect b, LUI::Size s, float gap) noexcept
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
    Popover::Popover()
    {
        SetFocusable(true);
    }

    Popover::~Popover()
    {
        DetachPopup();
    }

    bool Popover::IsOpen() const noexcept
    {
        return OwningWindow() && OwningWindow()->IsPopupOpenFor(this);
    }

    void Popover::DetachPopup()
    {
        if (m_presenter)
            m_presenter->DetachOwner();
        if (OwningWindow())
            OwningWindow()->DetachPopupOwner(this);
        m_presenter = nullptr;
        m_openNotified = false;
        m_pending = false;
        m_closeRequested = false;
        ++m_confirmationId;
    }

    void Popover::AttachToWindow(Window* window)
    {
        if (OwningWindow() != window)
            DetachPopup();
        Panel::AttachToWindow(window);
    }

    bool Popover::IsInputEnabled() const noexcept
    {
        return !m_disabled && (!TriggerChild() || TriggerChild()->IsInputEnabled());
    }

    void Popover::SetMode(PopoverMode value)
    {
        if (!CheckAccess() || m_mode == value)
            return;
        Close();
        m_mode = value;
        InvalidateVisual();
    }

    void Popover::SetTitle(const LKT::String& value)
    {
        if (CheckAccess() && m_title != value)
        {
            m_title = value;
            RefreshPopup();
        }
    }

    void Popover::SetContentText(const LKT::String& value)
    {
        if (CheckAccess() && m_content != value)
        {
            m_content = value;
            RefreshPopup();
        }
    }

    void Popover::SetPlacement(PopoverPlacement value) noexcept
    {
        if (CheckAccess() && m_placement != value)
        {
            m_placement = value;
            RefreshPopup();
        }
    }

    void Popover::SetTrigger(PopoverTrigger value) noexcept
    {
        if (CheckAccess())
        {
            m_trigger = value;
            SetFocusable(!m_disabled);
        }
    }

    void Popover::SetArrow(bool value) noexcept
    {
        if (CheckAccess() && m_arrow != value)
        {
            m_arrow = value;
            RefreshPopup();
        }
    }

    void Popover::SetAutoAdjustOverflow(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_autoAdjust = value;
            RefreshPopup();
        }
    }

    void Popover::SetPopupWidth(float value) noexcept
    {
        if (CheckAccess() && isfinite(value))
        {
            m_popupWidth = LKT::Max(140.0f, value);
            RefreshPopup();
        }
    }

    void Popover::SetPopupHeight(float value) noexcept
    {
        if (CheckAccess() && isfinite(value))
        {
            m_popupHeight = value > 0.0f ? LKT::Max(80.0f, value) : 0.0f;
            RefreshPopup();
        }
    }

    void Popover::SetDisabled(bool value)
    {
        if (!CheckAccess() || m_disabled == value)
            return;
        m_disabled = value;
        SetFocusable(!value);
        ClearTriggerPress();
        if (value)
            Close();
        InvalidateCursor();
        InvalidateVisual();
    }

    void Popover::SetOkText(const LKT::String& value)
    {
        if (CheckAccess() && m_okText != value)
        {
            m_okText = value;
            RefreshPopup();
        }
    }

    void Popover::SetCancelText(const LKT::String& value)
    {
        if (CheckAccess() && m_cancelText != value)
        {
            m_cancelText = value;
            RefreshPopup();
        }
    }

    void Popover::SetShowCancel(bool value)
    {
        if (CheckAccess() && m_showCancel != value)
        {
            m_showCancel = value;
            RefreshPopup();
        }
    }

    void Popover::SetShowIcon(bool value)
    {
        if (CheckAccess() && m_showIcon != value)
        {
            m_showIcon = value;
            RefreshPopup();
        }
    }

    void Popover::SetIcon(const LKT::String& value)
    {
        if (CheckAccess() && m_icon != value)
        {
            m_icon = value;
            RefreshPopup();
        }
    }

    void Popover::SetIconColor(const Color& value)
    {
        if (CheckAccess())
        {
            m_iconColor = value;
            m_iconColorExplicit = true;
            RefreshPopup(false);
        }
    }

    Color Popover::IconColor() const noexcept
    {
        return m_iconColorExplicit ? m_iconColor
                                   : ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(250, 173, 20));
    }

    void Popover::SetOkType(ButtonType value)
    {
        if (CheckAccess())
        {
            m_okType = value;
            RefreshPopup();
        }
    }

    void Popover::SetOkDanger(bool value)
    {
        if (CheckAccess())
        {
            m_okDanger = value;
            RefreshPopup(false);
        }
    }

    void Popover::SetOkDisabled(bool value)
    {
        if (CheckAccess())
        {
            m_okDisabled = value;
            RefreshPopup(false);
        }
    }

    void Popover::SetCancelDisabled(bool value)
    {
        if (CheckAccess())
        {
            m_cancelDisabled = value;
            RefreshPopup(false);
        }
    }

    void Popover::SetContentFactory(ContentFactory f, void* c) noexcept
    {
        if (CheckAccess())
        {
            m_factory = f;
            m_factoryContext = c;
        }
    }

    void Popover::SetOpenChangedHandler(OpenChangedHandler f, void* c) noexcept
    {
        if (CheckAccess())
        {
            m_openChanged = f;
            m_openContext = c;
        }
    }

    void Popover::SetOpeningHandler(OpeningHandler f, void* c) noexcept
    {
        if (CheckAccess())
        {
            m_onOpening = f;
            m_openingContext = c;
        }
    }

    void Popover::SetConfirmHandler(ConfirmHandler f, void* c) noexcept
    {
        if (CheckAccess())
        {
            m_onConfirm = f;
            m_confirmContext = c;
        }
    }

    void Popover::SetCancelHandler(CancelHandler f, void* c) noexcept
    {
        if (CheckAccess())
        {
            m_onCancel = f;
            m_cancelContext = c;
        }
    }

    void Popover::RefreshPopup(bool layout)
    {
        if (!m_presenter || !IsOpen() || m_refreshing)
            return;
        m_refreshing = true;
        if (layout)
            m_presenter->UpdateContent();
        else
            m_presenter->UpdateActions();
        UIElement* focused = OwningWindow()->FocusedElement();
        if (focused && !focused->IsInputEnabled())
            OwningWindow()->FocusElement(m_presenter->InitialFocus());
        if (layout)
            OwningWindow()->RequestLayout();
        OwningWindow()->Invalidate();
        m_refreshing = false;
    }

    Rect Popover::AvailablePopupRect() const noexcept
    {
        if (!OwningWindow())
            return {};
        RECT rc{};
        if (!::GetClientRect(OwningWindow()->Handle(), &rc))
            return {};
        const float w = OwningWindow()->PixelsToDipValue(static_cast<float>(rc.right - rc.left));
        const float h = OwningWindow()->PixelsToDipValue(static_cast<float>(rc.bottom - rc.top));
        const float top = OwningWindow()->CaptionHeight();
        return {4.0f, top + 4.0f, LKT::Max(0.0f, w - 8.0f), LKT::Max(0.0f, h - top - 8.0f)};
    }

    Rect Popover::ResolvePopupRect(const Size& size, const Rect& available) noexcept
    {
        m_actualPlacement = m_placement;
        const float gap = m_arrow ? 2.0f : 6.0f;
        Rect rect = At(m_placement, Bounds(), size, gap);
        if (m_autoAdjust)
        {
            const PopoverPlacement flipped = Opposite(m_placement);
            const Rect alternative = At(flipped, Bounds(), size, gap);
            if (OutsideArea(alternative, available) < OutsideArea(rect, available))
            {
                rect = alternative;
                m_actualPlacement = flipped;
            }
        }
        // Windowless popups cannot extend beyond their HWND. Unlike browser DOM,
        // even edge-aligned placements are clamped as a final containment fallback.
        rect.x = LKT::Clamp(rect.x, available.x, available.x + LKT::Max(0.0f, available.width - size.width));
        rect.y = LKT::Clamp(rect.y, available.y, available.y + LKT::Max(0.0f, available.height - size.height));
        return rect;
    }

    bool Popover::GetOwnedPopupBounds(Rect& bounds)
    {
        if (!CheckAccess() || !OwningWindow())
            return false;
        const Rect available = AvailablePopupRect();
        Size size{LKT::Min(m_popupWidth, available.width),
                  LKT::Min(m_popupHeight > 0 ? m_popupHeight : 128.0f, available.height)};
        if (m_presenter)
        {
            m_presenter->SetPlacement(m_placement);
            m_presenter->Measure({size.width, available.height});
            size = m_presenter->DesiredSize();
        }
        bounds = ResolvePopupRect(size, available);
        if (m_presenter)
            m_presenter->SetPlacement(m_actualPlacement);
        return true;
    }

    void Popover::Open()
    {
        if (!CheckAccess() || !OwningWindow() || !IsInputEnabled() || IsOpen() || m_opening)
            return;
        m_opening = true;
        const bool allowed = !m_onOpening || m_onOpening(*this, m_openingContext);
        m_opening = false;
        if (!allowed || !OwningWindow() || !IsInputEnabled() || IsOpen())
            return;
        m_pending = false;
        m_closeRequested = false;
        ++m_confirmationId;
        m_opening = true;
        UIElement* popup = nullptr;
        if (m_mode == PopoverMode::Normal && m_factory)
            popup = m_factory(*this, m_factoryContext);
        else
        {
            m_presenter = new PopoverPopup(*this);
            popup = m_presenter;
        }
        if (!popup)
        {
            m_opening = false;
            return;
        }
        Rect bounds{};
        GetOwnedPopupBounds(bounds);
        if (bounds.width <= 0.0f || bounds.height <= 0.0f)
        {
            delete popup;
            m_presenter = nullptr;
            m_opening = false;
            return;
        }
        if (!OwningWindow()->ShowPopup(popup, bounds, this, m_trigger == PopoverTrigger::Focus))
        {
            m_presenter = nullptr;
            m_opening = false;
            return;
        }
        m_openNotified = true;
        m_opening = false;
        if (m_mode == PopoverMode::Confirm && m_presenter)
        {
            Button* focus = m_presenter->InitialFocus();
            if (focus)
                OwningWindow()->FocusElement(focus);
        }
        if (m_openChanged)
            m_openChanged(*this, true, m_openContext);
    }

    void Popover::Close()
    {
        if (!CheckAccess() || !IsOpen() || m_closeRequested)
            return;
        m_closeRequested = true;
        m_pending = false;
        ++m_confirmationId;
        if (m_presenter)
            m_presenter->UpdateActions();
        OwningWindow()->ClosePopup();
    }

    void Popover::OnOwnedPopupClosed()
    {
        const bool notify = m_openNotified;
        m_presenter = nullptr;
        m_pending = false;
        m_closeRequested = false;
        m_confirming = false;
        m_openNotified = false;
        ++m_confirmationId;
        ClearTriggerPress();
        if (notify && m_openChanged)
            m_openChanged(*this, false, m_openContext);
    }

    bool Popover::Confirm()
    {
        if (!CheckAccess() || m_mode != PopoverMode::Confirm || !IsOpen() || m_closeRequested || m_pending ||
            m_confirming || m_okDisabled || !IsInputEnabled())
            return false;
        const unsigned long long operation = ++m_confirmationId;
        m_confirming = true;
        const PopoverConfirmResult result =
            m_onConfirm ? m_onConfirm(*this, m_confirmContext) : PopoverConfirmResult::Close;
        m_confirming = false;
        if (operation != m_confirmationId || !IsOpen() || m_closeRequested)
            return true;
        if (result == PopoverConfirmResult::Close)
            Close();
        else if (result == PopoverConfirmResult::Pending)
        {
            m_pending = true;
            RefreshPopup();
        }
        return true;
    }

    bool Popover::Cancel()
    {
        if (!CheckAccess() || m_mode != PopoverMode::Confirm || !IsOpen() || m_closeRequested || m_pending ||
            m_confirming || !m_showCancel || m_cancelDisabled)
            return false;
        Close();
        if (m_onCancel)
            m_onCancel(*this, m_cancelContext);
        return true;
    }

    bool Popover::CompleteConfirm(unsigned long long id, bool closePopup)
    {
        if (!CheckAccess() || !m_pending || m_closeRequested || !IsOpen() || id != m_confirmationId)
            return false;
        m_pending = false;
        if (closePopup)
            Close();
        else
        {
            RefreshPopup();
            if (m_presenter && m_presenter->InitialFocus())
                OwningWindow()->FocusElement(m_presenter->InitialFocus());
        }
        return true;
    }

    CursorKind Popover::QueryCursor(Point) const noexcept
    {
        return IsInputEnabled() && m_trigger == PopoverTrigger::Click ? CursorKind::Hand : CursorKind::Arrow;
    }

    bool Popover::AcceptsPointerAction(Point) const noexcept
    {
        return IsInputEnabled();
    }

    UIElement* Popover::HitTest(Point point)
    {
        return Opacity() > 0.001f && IsPointInsideVisualClip(point) ? this : nullptr;
    }

    void Popover::CollectFocusable(LKT::PointerArray& elements)
    {
        if (IsInputEnabled() && Opacity() > 0.001f)
            FrameworkElement::CollectFocusable(elements);
    }

    bool Popover::ProcessAccessKey(wchar_t key)
    {
        if (!IsInputEnabled())
            return false;
        const Button* button = dynamic_cast<const Button*>(TriggerChild());
        if (!button || !key)
            return false;
        wchar_t upper = key >= L'a' && key <= L'z' ? key - L'a' + L'A' : key;
        const LKT::String& text = button->Text();
        for (LKT::usize i = 0; i + 1 < text.Length(); ++i)
        {
            if (text.CStr()[i] != L'&')
                continue;
            wchar_t c = text.CStr()[++i];
            if (c == L'&')
                continue;
            if (c >= L'a' && c <= L'z')
                c = c - L'a' + L'A';
            if (c == upper)
            {
                Open();
                return true;
            }
        }
        return false;
    }

    void Popover::ClearTriggerPress()
    {
        m_pressed = false;
        if (TriggerChild())
            TriggerChild()->OnMouseCaptureLost();
        InvalidateVisual();
    }

    void Popover::OnMouseEnter(MouseEventArgs& args)
    {
        m_hovered = true;
        if (TriggerChild())
            TriggerChild()->OnMouseEnter(args);
        if (IsInputEnabled() && m_trigger == PopoverTrigger::Hover)
            Open();
    }

    void Popover::OnMouseLeave(MouseEventArgs& args)
    {
        m_hovered = false;
        if (TriggerChild())
            TriggerChild()->OnMouseLeave(args);
        InvalidateVisual();
    }

    void Popover::OnMouseMove(MouseEventArgs& args)
    {
        if (!m_pressed || !TriggerChild())
            return;
        if (Bounds().Contains(args.position) && IsInputEnabled())
            TriggerChild()->OnMouseDown(args);
        else
            TriggerChild()->OnMouseCaptureLost();
    }

    void Popover::OnMouseDown(MouseEventArgs& args)
    {
        if (!IsInputEnabled() || m_trigger != PopoverTrigger::Click || !args.leftButtonDown)
            return;
        m_pressed = true;
        if (TriggerChild())
            TriggerChild()->OnMouseDown(args);
        args.handled = true;
    }

    void Popover::OnMouseUp(MouseEventArgs& args)
    {
        const bool activate = m_pressed && Bounds().Contains(args.position) && IsInputEnabled();
        ClearTriggerPress();
        args.handled = true;
        if (activate)
        {
            if (IsOpen())
                Close();
            else
                Open();
        }
    }

    void Popover::OnMouseCaptureLost()
    {
        ClearTriggerPress();
    }

    void Popover::OnGotFocus(FocusEventArgs&)
    {
        if (IsInputEnabled() && m_trigger == PopoverTrigger::Focus && !m_openNotified && !m_opening)
            Open();
        InvalidateVisual();
    }

    void Popover::OnLostFocus(FocusEventArgs& args)
    {
        ClearTriggerPress();
        // Moving focus into the confirmation's buttons is not a dismissal.
        if (m_mode == PopoverMode::Normal && m_trigger == PopoverTrigger::Focus && IsOpen())
        {
            for (UIElement* e = args.relatedElement; e; e = e->Parent())
                if (e == OwningWindow()->PopupContent())
                    return;
            Close();
        }
    }

    void Popover::OnKeyDown(KeyEventArgs& args)
    {
        if (!IsInputEnabled())
            return;
        if (args.virtualKey == VK_ESCAPE && IsOpen())
        {
            Close();
            args.handled = true;
        }
        else if ((args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE) && !args.repeat)
        {
            if (IsOpen())
                Close();
            else
                Open();
            args.handled = true;
        }
    }

    Size Popover::MeasureOverride(const Size& size)
    {
        if (!TriggerChild())
            return {LKT::Min(size.width, 120.0f), LKT::Min(size.height, 40.0f)};
        TriggerChild()->Measure(size);
        return TriggerChild()->DesiredSize();
    }

    void Popover::ArrangeOverride(const Size&)
    {
        if (TriggerChild())
            TriggerChild()->Arrange(Bounds());
    }

    void Popover::OnRender(RenderContext& context)
    {
        if (TriggerChild())
            TriggerChild()->Render(context);
        else
        {
            Color back = ResolveThemeColor(m_hovered ? ThemeColorRole::SurfaceHover : ThemeColorRole::Surface,
                                           Color::FromRgb(30, 41, 59));
            context.FillRoundedRectangle(Bounds(), 8.0f, back);
            context.DrawText(m_mode == PopoverMode::Confirm ? LKT::String(L"Confirm") : LKT::String(L"Popover"),
                             Bounds(),
                             14.0f,
                             ResolveThemeColor(ThemeColorRole::Text, Color::White()),
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }
}
