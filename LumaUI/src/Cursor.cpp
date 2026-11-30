#include <LumaUI/UI/UIElement.h>
#include <LumaUI/Window/Window.h>
#include <Windows.h>

namespace
{
    LUI::CursorKind ResolveCursor(LUI::UIElement* target, LUI::Point point) noexcept
    {
        // A disabled child/ancestor must not inherit a Hand override from a parent.
        for (LUI::UIElement* node = target; node; node = node->Parent())
            if (!node->IsInputEnabled())
                return LUI::CursorKind::Arrow;
        for (LUI::UIElement* node = target; node; node = node->Parent())
        {
            if (node->Cursor() != LUI::CursorKind::Auto)
                return node->Cursor();
            const LUI::CursorKind cursor = node->QueryCursor(point);
            if (cursor != LUI::CursorKind::Auto)
                return cursor;
        }
        return LUI::CursorKind::Arrow;
    }

    HCURSOR NativeCursor(LUI::CursorKind value) noexcept
    {
        LPCWSTR id = IDC_ARROW;
        switch (value)
        {
            case LUI::CursorKind::Hand:
                id = IDC_HAND;
                break;
            case LUI::CursorKind::IBeam:
                id = IDC_IBEAM;
                break;
            case LUI::CursorKind::SizeWE:
                id = IDC_SIZEWE;
                break;
            case LUI::CursorKind::SizeNS:
                id = IDC_SIZENS;
                break;
            case LUI::CursorKind::SizeNWSE:
                id = IDC_SIZENWSE;
                break;
            case LUI::CursorKind::SizeNESW:
                id = IDC_SIZENESW;
                break;
            case LUI::CursorKind::SizeAll:
                id = IDC_SIZEALL;
                break;
            case LUI::CursorKind::Cross:
                id = IDC_CROSS;
                break;
            case LUI::CursorKind::Wait:
                id = IDC_WAIT;
                break;
            case LUI::CursorKind::No:
                id = IDC_NO;
                break;
            default:
                break;
        }
        // Shared system cursors are cached by user32 and must not be destroyed.
        return ::LoadCursorW(nullptr, id);
    }
}

namespace LUI
{
    void Window::UpdatePointerCursor(Point point)
    {
        if (!m_hwnd)
            return;
        if (m_captured && ::GetCapture() == m_hwnd && m_capturedCursor)
        {
            // WM_SETCURSOR is not guaranteed during capture. Keep the original
            // hit-zone cursor throughout mouse-down/drag/up, including outside HWND.
            bool enabled = true;
            for (UIElement* node = m_captured; node; node = node->Parent())
                if (!node->IsInputEnabled())
                {
                    enabled = false;
                    break;
                }
            const CursorKind live = enabled ? m_captured->QueryCapturedCursor(point) : CursorKind::Arrow;
            ::SetCursor(live == CursorKind::Auto ? m_capturedCursor : NativeCursor(live));
            return;
        }
        const HWND capture = ::GetCapture();
        if (capture && capture != m_hwnd)
            return;
        if (capture == m_hwnd && m_captionPressedButton != 0)
        {
            ::SetCursor(NativeCursor(CursorKind::Hand));
            return;
        }
        if (!TopModalPanel() && m_customCaption && !m_captionContent && IsCaptionPoint(point))
        {
            ::SetCursor(NativeCursor(CaptionButtonAt(point) != 0 || m_captionPressedButton != 0 ? CursorKind::Hand
                                                                                                : CursorKind::Arrow));
            return;
        }
        ::SetCursor(NativeCursor(ResolveCursor(HitTestInput(point), point)));
    }

    void Window::BeginPointerCapture(UIElement* target, Point point)
    {
        if (!target)
            return;
        m_captured = target;
        m_capturedCursor = NativeCursor(ResolveCursor(target, point));
        target->SetPressedInternal(true);
        ::SetCapture(m_hwnd);
        UpdatePointerCursor(point);
    }

    void Window::CancelPointerCapture()
    {
        m_floatTriggerPressed = nullptr;
        UIElement* target = m_captured;
        m_captured = nullptr;
        m_capturedCursor = nullptr;
        m_captionPressedButton = 0;
        if (target)
        {
            target->SetPressedInternal(false);
            target->OnMouseCaptureLost();
        }
        Invalidate();
        RequestPointerRefresh();
    }

    void Window::RequestPointerRefresh() noexcept
    {
        if (!m_hwnd || m_pointerRefreshPosted)
            return;
        m_pointerRefreshPosted = ::PostMessageW(m_hwnd, PointerRefreshMessage, 0, 0) != FALSE;
    }

    void Window::RefreshPointerState()
    {
        // The posted-message flag is cleared by WndProc, not here: an inline
        // refresh after mouse-up must not disarm a refresh still in the queue.
        if (!m_hwnd || !IsVisible() || ::IsIconic(m_hwnd) || m_inSizeMove || m_frostedOutlineRegionApplied)
            return;
        const HWND capture = ::GetCapture();
        if (capture && capture != m_hwnd)
            return;
        POINT screen{};
        if (!::GetCursorPos(&screen))
            return;
        if (capture == m_hwnd && m_captured)
        {
            // Layout/cursor invalidation is NOT another drag input. Replaying
            // OnMouseMove here creates a self-posting layout -> refresh -> drag
            // loop which can starve both WM_LBUTTONUP and WM_PAINT.
            UpdatePointerCursor(ScreenPixelToClientDip(screen));
            return;
        }
        if (::WindowFromPoint(screen) != m_hwnd)
        {
            if (m_hovered)
                ProcessMouseLeave();
            return;
        }
        const Point point = ScreenPixelToClientDip(screen);
        RECT client{};
        ::GetClientRect(m_hwnd, &client);
        if (point.x < 0.0f || point.y < 0.0f || point.x >= PixelsToDip(static_cast<float>(client.right)) ||
            point.y >= PixelsToDip(static_cast<float>(client.bottom)))
            return;
        // Preserve native resize cursors in our custom nonclient resize hit zones.
        const LRESULT hit = ::SendMessageW(m_hwnd, WM_NCHITTEST, 0, MAKELPARAM(screen.x, screen.y));
        if (hit != HTCLIENT)
        {
            if (m_hovered)
                ProcessMouseLeave();
            return;
        }
        ProcessMouseMove(point, (::GetKeyState(VK_LBUTTON) & 0x8000) != 0);
    }
}
