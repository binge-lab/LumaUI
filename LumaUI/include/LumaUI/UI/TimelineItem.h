#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class TimelineItem final : public Control
    {
    public:
        TimelineItem();

        void SetTitle(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_title = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetTitle(const wchar_t* value)
        {
            SetTitle(LKT::String(value));
        }

        void SetText(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_text = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetText(const wchar_t* value)
        {
            SetText(LKT::String(value));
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

        void SetDotColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_dotColor = value;
                m_dotColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetLoading(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_loading = value;
                InvalidateVisual();
            }
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        const LKT::String& Text() const noexcept
        {
            return m_text;
        }

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        bool Loading() const noexcept
        {
            return m_loading;
        }

        Color EffectiveDotColor() const noexcept;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        LKT::String m_title;
        LKT::String m_text = L"Timeline item";
        LKT::String m_icon;
        Color m_dotColor = Color::FromRgb(124, 58, 237);
        bool m_dotColorExplicit = false;
        bool m_loading = false;
    };
}
