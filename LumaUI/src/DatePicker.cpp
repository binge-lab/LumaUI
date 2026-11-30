#include <LumaUI/UI/DatePicker.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <wchar.h>

namespace
{
    bool Leap(int y)
    {
        return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    }

    int Days(int y, int m)
    {
        static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return m == 2 ? (Leap(y) ? 29 : 28) : d[m - 1];
    }

    int Weekday(int y, int m, int d)
    {
        if (m < 3)
        {
            m += 12;
            --y;
        }
        int k = y % 100, j = y / 100;
        int h = (d + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
        return (h + 6) % 7;
    }

    void ShiftMonth(int& y, int& m, int delta)
    {
        m += delta;
        while (m < 1)
        {
            m += 12;
            --y;
        }
        while (m > 12)
        {
            m -= 12;
            ++y;
        }
    }

    class CalendarPopup final : public LUI::Control
    {
    public:
        CalendarPopup(LUI::DatePicker* owner, int year, int month) : m_owner(owner), m_year(year), m_month(month)
        {
            SetCornerRadius(10.0f);
            SetClipToBounds(true);
        }

        LUI::CursorKind QueryCursor(LUI::Point point) const noexcept override
        {
            const LUI::Rect b = Bounds();
            if (point.y < b.y + 48.0f && (point.x < b.x + 52.0f || point.x > b.x + b.width - 52.0f))
                return LUI::CursorKind::Hand;
            return HitDay(point) > 0 ? LUI::CursorKind::Hand : LUI::CursorKind::Arrow;
        }

        void OnMouseMove(LUI::MouseEventArgs& args) override
        {
            m_hover = HitDay(args.position);
            InvalidateVisual();
            args.handled = true;
        }

        void OnMouseLeave(LUI::MouseEventArgs& args) override
        {
            m_hover = 0;
            InvalidateVisual();
            args.handled = true;
        }

        void OnMouseDown(LUI::MouseEventArgs& args) override
        {
            const LUI::Rect b = Bounds();
            if (args.position.y < b.y + 48.0f)
            {
                if (args.position.x < b.x + 52.0f)
                {
                    ShiftMonth(m_year, m_month, -1);
                    InvalidateVisual();
                }
                else if (args.position.x > b.x + b.width - 52.0f)
                {
                    ShiftMonth(m_year, m_month, 1);
                    InvalidateVisual();
                }
                args.handled = true;
                return;
            }
            const int day = HitDay(args.position);
            if (day > 0 && m_owner)
            {
                LUI::DateValue v{m_year, m_month, day};
                m_owner->SetDate(v);
                m_owner->SetOpen(false);
            }
            args.handled = true;
        }

    protected:
        LUI::Size MeasureOverride(const LUI::Size& a) override
        {
            return {LKT::Min(a.width, 322.0f), LKT::Min(a.height, 310.0f)};
        }

        void OnRender(LUI::RenderContext& c) override
        {
            const LUI::Rect b = Bounds();
            const LUI::Color surface = ResolveThemeColor(LUI::ThemeColorRole::Surface, LUI::Color::FromRgb(15, 23, 42));
            const LUI::Color hover =
                ResolveThemeColor(LUI::ThemeColorRole::SurfaceHover, LUI::Color::FromRgb(30, 41, 59));
            const LUI::Color border = ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(71, 85, 105));
            const LUI::Color text = ResolveThemeColor(LUI::ThemeColorRole::Text, LUI::Color::FromRgb(226, 232, 240));
            const LUI::Color muted =
                ResolveThemeColor(LUI::ThemeColorRole::MutedText, LUI::Color::FromRgb(148, 163, 184));
            const LUI::Color selection =
                ResolveThemeColor(LUI::ThemeColorRole::Selection, LUI::Color::FromArgb(118, 124, 58, 237));
            c.FillRoundedRectangle(b, 10.0f, surface);
            c.DrawRoundedRectangle(b, 10.0f, border, 1.0f);
            LUI::Icon::DrawNamed(c, L"Left", {b.x + 17, b.y + 15, 18, 18}, text);
            LUI::Icon::DrawNamed(c, L"Right", {b.x + b.width - 35, b.y + 15, 18, 18}, text);
            wchar_t title[64]{};
            swprintf(title, 64, L"%04d-%02d", m_year, m_month);
            c.DrawText(LKT::String(title),
                       {b.x + 50, b.y + 8, b.width - 100, 30},
                       16,
                       text,
                       DWRITE_TEXT_ALIGNMENT_CENTER,
                       DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            const wchar_t* names[] = {L"Su", L"Mo", L"Tu", L"We", L"Th", L"Fr", L"Sa"};
            const float left = b.x + 12, top = b.y + 52, cell = (b.width - 24) / 7.0f;
            for (int i = 0; i < 7; ++i)
                c.DrawText(LKT::String(names[i]),
                           {left + i * cell, top, cell, 24},
                           12,
                           muted,
                           DWRITE_TEXT_ALIGNMENT_CENTER,
                           DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            const int first = Weekday(m_year, m_month, 1), count = Days(m_year, m_month);
            for (int day = 1; day <= count; ++day)
            {
                int slot = first + day - 1, row = slot / 7, col = slot % 7;
                LUI::Rect r{left + col * cell, top + 28 + row * 34.0f, cell, 30};
                if (day == m_hover)
                    c.FillRoundedRectangle({r.x + 4, r.y + 2, r.width - 8, r.height - 4}, 7, hover);
                if (m_owner && m_owner->Date().year == m_year && m_owner->Date().month == m_month &&
                    m_owner->Date().day == day)
                    c.FillRoundedRectangle({r.x + 5, r.y + 3, r.width - 10, r.height - 6}, 7, selection);
                wchar_t t[8]{};
                swprintf(t, 8, L"%d", day);
                c.DrawText(
                    LKT::String(t), r, 13, text, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }

    private:
        int HitDay(LUI::Point p) const
        {
            const LUI::Rect b = Bounds();
            const float left = b.x + 12, top = b.y + 80, cell = (b.width - 24) / 7.0f;
            if (p.x < left || p.x >= b.x + b.width - 12 || p.y < top)
                return 0;
            int col = static_cast<int>((p.x - left) / cell), row = static_cast<int>((p.y - top) / 34.0f);
            if (col < 0 || col > 6 || row < 0 || row > 5)
                return 0;
            const int day = row * 7 + col - Weekday(m_year, m_month, 1) + 1;
            return day >= 1 && day <= Days(m_year, m_month) ? day : 0;
        }

        LUI::DatePicker* m_owner = nullptr;
        int m_year = 0, m_month = 0, m_hover = 0;
    };
}

namespace LUI
{
    bool DateValue::IsValid() const noexcept
    {
        return year >= 1601 && month >= 1 && month <= 12 && day >= 1 && day <= Days(year, month);
    }

    DatePicker::DatePicker()
    {
        SetFocusable(true);
        SetCornerRadius(8);
        SetClipToBounds(true);
        SetPadding(Thickness(12, 6, 34, 6));
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        SetFocusBorderThickness(2.0f);
    }

    LKT::String DatePicker::Value() const
    {
        if (!m_date.IsValid())
            return LKT::String();
        wchar_t t[32]{};
        swprintf(t, 32, L"%04d-%02d-%02d", m_date.year, m_date.month, m_date.day);
        return LKT::String(t);
    }

    bool DatePicker::SetValue(const LKT::String& value)
    {
        int y = 0, m = 0, d = 0;
        if (swscanf_s(value.CStr(), L"%d-%d-%d", &y, &m, &d) != 3)
            return false;
        DateValue v{y, m, d};
        if (!v.IsValid())
            return false;
        SetDate(v);
        return true;
    }

    void DatePicker::SetDate(const DateValue& value)
    {
        if (!CheckAccess() || !value.IsValid())
            return;
        if (m_date.year == value.year && m_date.month == value.month && m_date.day == value.day)
            return;
        m_date = value;
        NotifyPropertyChanged(L"Date");
        NotifyPropertyChanged(L"Value");
        InvalidateVisual();
        if (m_changed)
            m_changed(*this, m_date, m_changedContext);
    }

    void DatePicker::Clear()
    {
        if (!CheckAccess())
            return;
        m_date = {};
        NotifyPropertyChanged(L"Date");
        NotifyPropertyChanged(L"Value");
        InvalidateVisual();
        if (m_changed)
            m_changed(*this, m_date, m_changedContext);
    }

    bool DatePicker::IsOpen() const noexcept
    {
        return OwningWindow() && OwningWindow()->IsPopupOpenFor(this);
    }

    void DatePicker::SetOpen(bool value)
    {
        if (!CheckAccess() || !OwningWindow())
            return;
        if (!value)
        {
            if (IsOpen())
                OwningWindow()->ClosePopup();
            return;
        }
        if (IsOpen())
            return;
        int y = m_date.year, m = m_date.month;
        if (!m_date.IsValid())
        {
            SYSTEMTIME st{};
            GetLocalTime(&st);
            y = st.wYear;
            m = st.wMonth;
        }
        CalendarPopup* popup = new CalendarPopup(this, y, m);
        Rect r{Bounds().x, Bounds().y + Bounds().height + 2.0f, 322.0f, 310.0f};
        OwningWindow()->ShowPopup(popup, r, this);
    }

    void DatePicker::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        SetOpen(!IsOpen());
        args.handled = true;
    }

    void DatePicker::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE || args.virtualKey == VK_F4)
        {
            SetOpen(!IsOpen());
            args.handled = true;
        }
        else if (args.virtualKey == VK_ESCAPE && IsOpen())
        {
            SetOpen(false);
            args.handled = true;
        }
        else if (args.virtualKey == VK_DELETE)
        {
            Clear();
            args.handled = true;
        }
    }

    bool DatePicker::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        if (!Focusable() || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return false;
        rect = Bounds();
        cornerRadius = CornerRadius();
        return true;
    }

    Size DatePicker::MeasureOverride(const Size& a)
    {
        return {LKT::Min(a.width, 230.0f), LKT::Min(a.height, 42.0f)};
    }

    void DatePicker::OnRender(RenderContext& c)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        const Color foreground = EffectiveForeground();
        const Rect b = Bounds();
        LKT::String text = Value();
        if (text.IsEmpty())
            text = LKT::String(L"Select date");
        c.DrawText(text,
                   {b.x + m_padding.left, b.y, b.width - m_padding.left - 38, b.height},
                   14,
                   m_date.IsValid() ? foreground : muted,
                   DWRITE_TEXT_ALIGNMENT_LEADING,
                   DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        Rect icon{b.x + b.width - 29, b.y + (b.height - 18) * 0.5f, 18, 18};
        Icon::DrawNamed(c, L"Calendar", icon, muted);
    }

    CursorKind DatePicker::QueryCursor(Point) const noexcept
    {
        return CursorKind::Hand;
    }

}
