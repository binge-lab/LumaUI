#pragma once

#include <LumaUI/UI/Control.h>

namespace LUI
{
    enum class ProgressBarType
    {
        Line,
        Circle,
        Dashboard
    };

    enum class ProgressGapPlacement
    {
        Bottom,
        Top,
        Left,
        Right
    };

    enum class ProgressStatus
    {
        Normal,
        Success,
        Exception
    };

    class ProgressBar final : public Control
    {
    public:
        ProgressBar();
        ~ProgressBar() override;
        void SetMinimum(double value) noexcept;
        void SetMaximum(double value) noexcept;
        void SetValue(double value) noexcept;
        double Minimum() const noexcept
        {
            return m_minimum;
        }
        double Maximum() const noexcept
        {
            return m_maximum;
        }
        double Value() const noexcept
        {
            return m_value;
        }
        double DisplayedValue() const noexcept;
        bool IsAnimating() const noexcept
        {
            return m_animating;
        }

        void SetProgressType(ProgressBarType value) noexcept;
        ProgressBarType ProgressType() const noexcept
        {
            return m_type;
        }
        void SetSteps(unsigned int value) noexcept;
        unsigned int Steps() const noexcept
        {
            return m_steps;
        }
        void SetStepGap(float value) noexcept;
        float StepGap() const noexcept
        {
            return m_stepGap;
        }
        void SetStrokeWidth(float value) noexcept;
        float StrokeWidth() const noexcept
        {
            return m_strokeWidth;
        }
        void SetRoundCaps(bool value) noexcept;
        bool RoundCaps() const noexcept
        {
            return m_roundCaps;
        }
        void SetGapDegree(float value) noexcept;
        float GapDegree() const noexcept
        {
            return m_gapDegree;
        }
        void SetGapPlacement(ProgressGapPlacement value) noexcept;
        ProgressGapPlacement GapPlacement() const noexcept
        {
            return m_gapPlacement;
        }
        void SetTrackColor(const Color& value) noexcept;
        void ClearTrackColor() noexcept;
        void SetStatus(ProgressStatus value) noexcept;
        ProgressStatus Status() const noexcept
        {
            return m_status;
        }
        void SetShowValue(bool value) noexcept;
        bool ShowValue() const noexcept
        {
            return m_showValue;
        }
        void SetAnimationEnabled(bool value) noexcept;
        bool AnimationEnabled() const noexcept
        {
            return m_animationEnabled;
        }
        void SetAnimationDuration(unsigned int milliseconds) noexcept;
        unsigned int AnimationDuration() const noexcept
        {
            return m_animationDuration;
        }

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        bool ProvidesOpaqueCoverage(Rect&) const noexcept override
        {
            return false;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;
        // Back is the unfilled track, never a solid rectangle behind a ring.
        void RenderBack(RenderContext&, const ControlAppearanceState&) override
        {
        }

    private:
        double ClampValue(double value) const noexcept;
        double EvaluateDisplay(unsigned long long now) const noexcept;
        void StopAnimation() noexcept;
        void RangeChanged() noexcept;
        Color TrackColor() const noexcept;
        Color ActiveColor() const noexcept;
        void PaintLine(RenderContext& context, const Rect& bounds, float ratio);
        void PaintRing(RenderContext& context, const Rect& bounds, float ratio);
        void PaintArc(RenderContext& context, const Rect& circle, float start, float sweep,
                      float stroke, const Color& color, bool round);
        void PaintValue(RenderContext& context, const Rect& rect, float ratio, float fontSize);

        double m_minimum = 0.0;
        double m_maximum = 100.0;
        double m_value = 65.0;
        double m_displayValue = 65.0;
        double m_animationFrom = 65.0;
        unsigned long long m_animationStart = 0;
        unsigned int m_animationDuration = 300;
        bool m_animationEnabled = true;
        bool m_animating = false;
        bool m_showValue = false;
        ProgressBarType m_type = ProgressBarType::Line;
        ProgressStatus m_status = ProgressStatus::Normal;
        unsigned int m_steps = 0;
        float m_stepGap = 3.0f;
        float m_strokeWidth = 0.0f;
        float m_gapDegree = 180.0f;
        ProgressGapPlacement m_gapPlacement = ProgressGapPlacement::Bottom;
        bool m_roundCaps = true;
        Color m_trackColor{};
        bool m_trackColorExplicit = false;
    };
}
