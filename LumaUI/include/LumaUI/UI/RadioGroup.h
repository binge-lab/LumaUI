#pragma once
#include <LumaUI/UI/StackPanel.h>

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/RadioButton.h>

namespace LUI
{
    class RadioGroup final : public Panel
    {
    public:
        RadioGroup();

        void SetBlock(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_block = value;
                InvalidateLayout();
            }
        }

        void SetOrientation(Orientation value) noexcept
        {
            if (CheckAccess())
            {
                m_orientation = value;
                InvalidateLayout();
            }
        }

        void SetRadioVariant(RadioVariant value) noexcept
        {
            if (CheckAccess())
            {
                m_variant = value;
                m_variantExplicit = true;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetRadioButtonStyle(RadioButtonStyle value) noexcept
        {
            if (CheckAccess())
            {
                m_buttonStyle = value;
                m_buttonStyleExplicit = true;
                InvalidateVisual();
            }
        }

        void SetRadioSize(ButtonSize value) noexcept
        {
            if (CheckAccess())
            {
                m_size = value;
                m_sizeExplicit = true;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetCornerRadius(float value) noexcept
        {
            if (CheckAccess())
            {
                m_cornerRadius = value < 0.0f ? 0.0f : value;
                InvalidateVisual();
            }
        }

        bool Block() const noexcept
        {
            return m_block;
        }

        Orientation GetOrientation() const noexcept
        {
            return m_orientation;
        }

        float CornerRadius() const noexcept
        {
            return m_cornerRadius;
        }

        bool UsesButtonPresentation() const noexcept;
        bool IsFirstRadio(const RadioButton* radio) const noexcept;
        bool IsLastRadio(const RadioButton* radio) const noexcept;
        void SelectRadio(RadioButton* radio);

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void ApplyChildSettings();
        LKT::usize RadioCount() const noexcept;
        bool m_block = false;
        Orientation m_orientation = Orientation::Horizontal;
        RadioVariant m_variant = RadioVariant::Radio;
        RadioButtonStyle m_buttonStyle = RadioButtonStyle::Outline;
        ButtonSize m_size = ButtonSize::Middle;
        float m_cornerRadius = 7.0f;
        Rect m_contentBounds{};
        bool m_variantExplicit = false;
        bool m_buttonStyleExplicit = false;
        bool m_sizeExplicit = false;
    };
}
