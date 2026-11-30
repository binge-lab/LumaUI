#pragma once

#include <LumaUI/UI/Panel.h>

namespace LUI
{
    class Border final : public Panel
    {
    public:
        Border()
        {
            SetClipToBounds(true);
            SetClipCornerRadius(m_cornerRadius);
        }

        ~Border() override;

        void SetBorderColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_borderColor = value;
                m_borderColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetBorderThickness(float value) noexcept
        {
            if (CheckAccess())
            {
                m_borderThickness = value < 0.0f ? 0.0f : value;
                InvalidateLayout();
            }
        }

        void SetBorderStyle(StrokeStyle value) noexcept
        {
            if (CheckAccess())
            {
                m_borderStyle = value;
                InvalidateVisual();
            }
        }

        void SetCornerRadius(float value) noexcept
        {
            if (CheckAccess())
            {
                m_cornerRadius = value < 0.0f ? 0.0f : value;
                SetClipCornerRadius(m_cornerRadius);
                InvalidateVisual();
            }
        }

        void SetPadding(const Thickness& value) noexcept
        {
            if (CheckAccess())
            {
                m_padding = value;
                InvalidateLayout();
            }
        }

        void SetBorderBeam(bool value) noexcept;

        void SetBorderBeamColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_beamColor = value;
                m_beamColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetBorderBeamTailColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_beamTailColor = value;
                m_beamTailExplicit = true;
                InvalidateVisual();
            }
        }

        void SetBorderBeamDuration(unsigned int value) noexcept
        {
            if (CheckAccess())
                m_beamDuration = value < 200 ? 200u : value;
        }

        void SetBorderBeamSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_beamSize = value < 8.0f ? 8.0f : value;
                InvalidateVisual();
            }
        }

        void SetBorderBeamLineWidth(float value) noexcept
        {
            if (CheckAccess())
            {
                m_beamLineWidth = value < 0.5f ? 0.5f : value;
                InvalidateVisual();
            }
        }

        void SetBorderBeamReverse(bool value) noexcept
        {
            if (CheckAccess())
                m_beamReverse = value;
        }

        bool BorderBeam() const noexcept
        {
            return m_beamEnabled;
        }

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        Color m_borderColor = Color::FromRgb(71, 85, 105);
        bool m_borderColorExplicit = false;
        float m_borderThickness = 1.0f;
        StrokeStyle m_borderStyle = StrokeStyle::Solid;
        float m_cornerRadius = 8.0f;
        Thickness m_padding{};
        bool m_beamEnabled = false;
        bool m_beamReverse = false;
        Color m_beamColor = Color::FromRgb(124, 58, 237);
        Color m_beamTailColor = Color::Transparent();
        bool m_beamColorExplicit = false;
        bool m_beamTailExplicit = false;
        unsigned int m_beamDuration = 2600;
        float m_beamSize = 96.0f;
        float m_beamLineWidth = 2.0f;
        unsigned long long m_beamEpoch = 0;
    };
}
