#pragma once
#include <LumaUI/UI/Panel.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class Watermark final : public Panel
    {
    public:
        Watermark();

        void SetContent(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_content = value;
                InvalidateVisual();
            }
        }

        void SetContent(const wchar_t* value)
        {
            SetContent(LKT::String(value));
        }

        void SetFontSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_fontSize = value < 8.0f ? 8.0f : value;
                InvalidateVisual();
            }
        }

        void SetRotate(float value) noexcept
        {
            if (CheckAccess())
            {
                m_rotate = value;
                InvalidateVisual();
            }
        }

        void SetGapX(float value) noexcept
        {
            if (CheckAccess())
            {
                m_gapX = value < 16.0f ? 16.0f : value;
                InvalidateVisual();
            }
        }

        void SetGapY(float value) noexcept
        {
            if (CheckAccess())
            {
                m_gapY = value < 16.0f ? 16.0f : value;
                InvalidateVisual();
            }
        }

        void SetOffsetX(float value) noexcept
        {
            if (CheckAccess())
            {
                m_offsetX = value;
                InvalidateVisual();
            }
        }

        void SetOffsetY(float value) noexcept
        {
            if (CheckAccess())
            {
                m_offsetY = value;
                InvalidateVisual();
            }
        }

        void SetWatermarkColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_color = value;
                m_colorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetInherit(bool value) noexcept
        {
            if (CheckAccess())
                m_inherit = value;
        }

        bool Inherit() const noexcept
        {
            return m_inherit;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        LKT::String m_content = L"LumaUI";
        float m_fontSize = 16.0f, m_rotate = -22.0f, m_gapX = 100.0f, m_gapY = 100.0f, m_offsetX = 0.0f,
              m_offsetY = 0.0f;
        Color m_color = Color::FromArgb(36, 128, 128, 128);
        bool m_colorExplicit = false, m_inherit = true;
    };
}
