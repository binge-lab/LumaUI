#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class GroupBox final : public Panel
    {
    public:
        void SetHeader(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_header = value;
                InvalidateVisual();
                InvalidateLayout();
            }
        }

        void SetHeader(const wchar_t* value)
        {
            SetHeader(LKT::String(value));
        }

        void SetHeaderFontSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_headerFontSize = value > 0.0f ? value : 1.0f;
                InvalidateLayout();
            }
        }

        const LKT::String& Header() const noexcept
        {
            return m_header;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        LKT::String m_header = L"Group";
        float m_headerFontSize = 14.0f;
    };
}
