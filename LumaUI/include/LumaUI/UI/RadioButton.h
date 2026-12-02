#pragma once

#include <LumaUI/UI/ToggleButton.h>
#include <LumaUI/UI/RadioTypes.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class RadioButton final : public ToggleButton
    {
    public:
        RadioButton();

        void SetGroupName(const LKT::String& value)
        {
            if (CheckAccess())
                m_groupName = value;
        }

        void SetGroupName(const wchar_t* value)
        {
            SetGroupName(LKT::String(value));
        }

        void SetRadioVariant(RadioVariant value) noexcept
        {
            if (CheckAccess())
            {
                m_variant = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetRadioButtonStyle(RadioButtonStyle value) noexcept
        {
            if (CheckAccess())
            {
                m_buttonStyle = value;
                InvalidateVisual();
            }
        }

        const LKT::String& GroupName() const noexcept
        {
            return m_groupName;
        }

        RadioVariant VariantMode() const noexcept
        {
            return m_variant;
        }

        RadioButtonStyle RadioStyle() const noexcept
        {
            return m_buttonStyle;
        }

        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;
        void OnClick() override;

        bool UsesFocusBorder() const noexcept override
        {
            return m_variant == RadioVariant::Radio;
        }

    private:
        LKT::String m_groupName;
        RadioVariant m_variant = RadioVariant::Radio;
        RadioButtonStyle m_buttonStyle = RadioButtonStyle::Outline;
    };
}
