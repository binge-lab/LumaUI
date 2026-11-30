#include <LumaUI/UI/Rate.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Rate::Rate()
    {
        SetFocusable(true);
    }

    void Rate::SetValue(double value) noexcept
    {
        if (!CheckAccess())
            return;
        if (value < 0.0)
            value = 0.0;
        if (value > static_cast<double>(m_count))
            value = static_cast<double>(m_count);
        if (m_allowHalf)
        {
            const int half = static_cast<int>(value * 2.0 + 0.5);
            value = static_cast<double>(half) * 0.5;
        }
        else
            value = static_cast<double>(static_cast<int>(value + 0.5));
        if (value == m_value)
            return;
        m_value = value;
        NotifyPropertyChanged(L"Value");
        InvalidateVisual();
        if (m_changed)
            m_changed(*this, m_value, m_context);
    }

    double Rate::ValueAt(Point point) const noexcept
    {
        const float x = point.x - Bounds().x;
        const float step = m_iconSize + m_gap;
        int index = static_cast<int>(x / step);
        if (index < 0)
            return 0.0;
        if (index >= m_count)
            return static_cast<double>(m_count);
        const float within = x - static_cast<float>(index) * step;
        if (m_allowHalf && within < m_iconSize * 0.5f)
            return static_cast<double>(index) + 0.5;
        return static_cast<double>(index + 1);
    }

    void Rate::OnMouseMove(MouseEventArgs& args)
    {
        if (!m_enabled)
            return;
        const double v = ValueAt(args.position);
        if (v != m_hoverValue)
        {
            m_hoverValue = v;
            InvalidateVisual();
        }
    }

    void Rate::OnMouseLeave(MouseEventArgs&)
    {
        if (m_hoverValue >= 0.0)
        {
            m_hoverValue = -1.0;
            InvalidateVisual();
        }
    }

    void Rate::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_enabled)
            return;
        double v = ValueAt(args.position);
        if (m_allowClear && v == m_value)
            v = 0.0;
        SetValue(v);
        args.handled = true;
    }

    void Rate::OnKeyDown(KeyEventArgs& args)
    {
        if (!m_enabled)
            return;
        const double step = m_allowHalf ? 0.5 : 1.0;
        if (args.virtualKey == VK_LEFT || args.virtualKey == VK_DOWN)
        {
            SetValue(m_value - step);
            args.handled = true;
        }
        else if (args.virtualKey == VK_RIGHT || args.virtualKey == VK_UP)
        {
            SetValue(m_value + step);
            args.handled = true;
        }
    }

    Size Rate::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width,
                         static_cast<float>(m_count) * m_iconSize + static_cast<float>(m_count - 1) * m_gap),
                LKT::Min(availableSize.height, m_iconSize + 4.0f)};
    }

    void Rate::OnRender(RenderContext& context)
    {
        const double display = m_hoverValue >= 0.0 ? m_hoverValue : m_value;
        Color active = ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(250, 173, 20));
        Color empty = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        empty.a = 0.45f;
        if (!m_enabled)
        {
            active.a *= 0.45f;
            empty.a *= 0.45f;
        }
        float x = Bounds().x;
        for (int i = 0; i < m_count; ++i)
        {
            Rect r{x, Bounds().y + (Bounds().height - m_iconSize) * 0.5f, m_iconSize, m_iconSize};
            Icon::DrawNamed(context, m_icon, r, empty);
            const double fill = display - static_cast<double>(i);
            if (fill >= 1.0)
                Icon::DrawNamed(context, m_icon, r, active);
            else if (fill > 0.0)
            {
                Rect clip = r;
                clip.width *= static_cast<float>(fill);
                context.PushClip(clip);
                Icon::DrawNamed(context, m_icon, r, active);
                context.PopClip();
            }
            x += m_iconSize + m_gap;
        }
    }

    CursorKind Rate::QueryCursor(Point) const noexcept
    {
        return m_enabled ? CursorKind::Hand : CursorKind::Arrow;
    }

}
