#pragma once

#include <LumaUI/UI/ToggleButton.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class ToggleSwitch final : public ToggleButton
    {
    public:
        ToggleSwitch();
        ~ToggleSwitch() override;

        void SetCheckedText(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_checkedText = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetUncheckedText(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_uncheckedText = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetCheckedIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_checkedIcon = value;
                InvalidateVisual();
            }
        }

        void SetUncheckedIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_uncheckedIcon = value;
                InvalidateVisual();
            }
        }

        void SetRotateIcon(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_rotateIcon = value;
                InvalidateVisual();
            }
        }

        const LKT::String& CheckedText() const noexcept
        {
            return m_checkedText;
        }

        const LKT::String& UncheckedText() const noexcept
        {
            return m_uncheckedText;
        }

        bool RotateIcon() const noexcept
        {
            return m_rotateIcon;
        }

        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;
        void OnClick() override;

        bool UsesFocusBorder() const noexcept override
        {
            return true;
        }

    private:
        void StartToggleAnimation();
        LKT::String m_checkedText;
        LKT::String m_uncheckedText;
        LKT::String m_checkedIcon;
        LKT::String m_uncheckedIcon;
        bool m_rotateIcon = false;
        bool m_animating = false;
        float m_visualState = 0.0f;
        float m_animationFrom = 0.0f;
        float m_animationTo = 0.0f;
        unsigned long long m_animationStart = 0;
        unsigned int m_animationDuration = 180;
    };
}
