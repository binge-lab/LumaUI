#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class Rate final : public Control
    {
    public:
        bool IsInputEnabled() const noexcept override
        {
            return m_enabled;
        }

        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ValueChangedHandler)(Rate& sender, double value, void* context);
        Rate();

        void SetCount(int value) noexcept
        {
            if (CheckAccess())
            {
                m_count = value < 1 ? 1 : value;
                if (m_value > m_count)
                    m_value = static_cast<double>(m_count);
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetValue(double value) noexcept;

        void SetAllowHalf(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_allowHalf = value;
                InvalidateVisual();
            }
        }

        void SetAllowClear(bool value) noexcept
        {
            if (CheckAccess())
                m_allowClear = value;
        }

        void SetEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_enabled = value;
                SetFocusable(value);
                InvalidateVisual();
            }
        }

        void SetIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_icon = value;
                InvalidateVisual();
            }
        }

        void SetIcon(const wchar_t* value)
        {
            SetIcon(LKT::String(value));
        }

        void SetIconSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_iconSize = value < 12.0f ? 12.0f : value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        double Value() const noexcept
        {
            return m_value;
        }

        int Count() const noexcept
        {
            return m_count;
        }

        void SetValueChangedHandler(ValueChangedHandler handler, void* context = nullptr) noexcept
        {
            m_changed = handler;
            m_context = context;
        }

        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        double ValueAt(Point point) const noexcept;
        double m_value = 0.0;
        double m_hoverValue = -1.0;
        int m_count = 5;
        bool m_allowHalf = false;
        bool m_allowClear = true;
        bool m_enabled = true;
        float m_iconSize = 24.0f;
        float m_gap = 6.0f;
        LKT::String m_icon = L"Star";
        ValueChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
    };
}
