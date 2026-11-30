#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>
#include <LumaKit/Collections/FloatArray.h>

namespace LUI
{
    enum class SliderTooltipMode
    {
        Auto,
        Always,
        Never
    };

    class Slider final : public Control
    {
    public:
        bool IsInputEnabled() const noexcept override
        {
            return m_enabled;
        }

        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ValueChangedHandler)(Slider& sender, double oldValue, double newValue, void* context);
        typedef void (*ValuesChangedHandler)(Slider& sender, int activeHandle, void* context);
        typedef void (*ChangeCompleteHandler)(Slider& sender, int activeHandle, void* context);
        typedef void (*TooltipFormatter)(
            Slider& sender, int handleIndex, double value, LKT::String& text, void* context);

        Slider();

        void SetMinimum(double value) noexcept;
        void SetMaximum(double value) noexcept;
        void SetValue(double value) noexcept;
        void SetStep(double value) noexcept;

        void SetStepToMarksOnly(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_stepToMarksOnly = value;
                InvalidateVisual();
            }
        }

        void SetOrientation(Orientation value) noexcept
        {
            if (CheckAccess())
            {
                m_orientation = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetReverse(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_reverse = value;
                InvalidateVisual();
            }
        }

        void SetKeyboardEnabled(bool value) noexcept
        {
            if (CheckAccess())
                m_keyboardEnabled = value;
        }

        void SetDots(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_dots = value;
                InvalidateVisual();
            }
        }

        void SetIncluded(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_included = value;
                InvalidateVisual();
            }
        }

        void SetRange(bool value) noexcept;

        void SetEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_enabled = value;
                SetFocusable(value);
                if (!value)
                {
                    m_dragMode = DragMode::None;
                    m_hoverHandle = -1;
                }
                InvalidateVisual();
            }
        }

        void SetDraggableTrack(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_draggableTrack = value;
                m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
                InvalidateVisual();
            }
        }

        void SetEditable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_editableRequested = value;
                m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
                InvalidateVisual();
            }
        }

        void SetMinimumHandleCount(int value) noexcept
        {
            if (CheckAccess())
            {
                m_minimumHandleCount = value < 0 ? 0 : value;
                if (m_maximumHandleCount < m_minimumHandleCount)
                    m_maximumHandleCount = m_minimumHandleCount;
            }
        }

        void SetMaximumHandleCount(int value) noexcept
        {
            if (CheckAccess())
            {
                m_maximumHandleCount = value < 1 ? 1 : value;
                if (m_minimumHandleCount > m_maximumHandleCount)
                    m_minimumHandleCount = m_maximumHandleCount;
            }
        }

        void SetTooltipMode(SliderTooltipMode value) noexcept
        {
            if (CheckAccess())
            {
                m_tooltipMode = value;
                InvalidateVisual();
            }
        }

        void SetTooltipAutoAdjustOverflow(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_tooltipAutoAdjustOverflow = value;
                InvalidateVisual();
            }
        }

        void SetTooltipPlacement(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_tooltipPlacement = value;
                InvalidateVisual();
            }
        }

        void SetTooltipPlacement(const wchar_t* value)
        {
            SetTooltipPlacement(LKT::String(value));
        }

        void SetTooltipFormatter(TooltipFormatter handler, void* context = nullptr) noexcept
        {
            m_tooltipFormatter = handler;
            m_tooltipContext = context;
        }

        void ClearMarks();
        bool AddMark(double value, const LKT::String& label);
        bool SetMarks(const LKT::String& specification);

        int MarkCount() const noexcept
        {
            return static_cast<int>(m_markValues.Count());
        }

        void ClearHandles();
        bool AddHandle(double value, bool disabled = false);
        bool RemoveHandle(int index);
        bool SetHandleValue(int index, double value);
        void SetHandleDisabled(int index, bool disabled) noexcept;
        bool HandleDisabled(int index) const noexcept;
        double HandleValue(int index) const noexcept;

        int HandleCount() const noexcept
        {
            return static_cast<int>(m_values.Count());
        }

        int ActiveHandle() const noexcept
        {
            return m_activeHandle;
        }

        bool SetValues(const LKT::String& specification);
        bool SetDisabledHandles(const LKT::String& specification);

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
            return m_values.IsEmpty() ? m_minimum : static_cast<double>(m_values[0]);
        }

        double Step() const noexcept
        {
            return m_step;
        }

        bool StepToMarksOnly() const noexcept
        {
            return m_stepToMarksOnly;
        }

        Orientation GetOrientation() const noexcept
        {
            return m_orientation;
        }

        bool Reverse() const noexcept
        {
            return m_reverse;
        }

        bool KeyboardEnabled() const noexcept
        {
            return m_keyboardEnabled;
        }

        bool Dots() const noexcept
        {
            return m_dots;
        }

        bool Included() const noexcept
        {
            return m_included;
        }

        bool Range() const noexcept
        {
            return m_range;
        }

        bool IsEnabled() const noexcept
        {
            return m_enabled;
        }

        bool DraggableTrack() const noexcept
        {
            return m_draggableTrack;
        }

        bool Editable() const noexcept
        {
            return m_editable;
        }

        int MinimumHandleCount() const noexcept
        {
            return m_minimumHandleCount;
        }

        int MaximumHandleCount() const noexcept
        {
            return m_maximumHandleCount;
        }

        SliderTooltipMode TooltipMode() const noexcept
        {
            return m_tooltipMode;
        }

        bool TooltipAutoAdjustOverflow() const noexcept
        {
            return m_tooltipAutoAdjustOverflow;
        }

        const LKT::String& TooltipPlacement() const noexcept
        {
            return m_tooltipPlacement;
        }

        bool Blur();
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

        void SetValueChangedHandler(ValueChangedHandler handler, void* context = nullptr) noexcept
        {
            m_changed = handler;
            m_context = context;
        }

        void SetValuesChangedHandler(ValuesChangedHandler handler, void* context = nullptr) noexcept
        {
            m_valuesChanged = handler;
            m_valuesContext = context;
        }

        void SetChangeCompleteHandler(ChangeCompleteHandler handler, void* context = nullptr) noexcept
        {
            m_changeComplete = handler;
            m_changeCompleteContext = context;
        }

        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

        // Slider Back is the rail fill, not a control-shell fill.
        void RenderBack(RenderContext&, const ControlAppearanceState&) override
        {
        }

    private:
        enum class DragMode
        {
            None,
            Handle,
            Track
        };
        Rect RailRect() const noexcept;
        Point PointForValue(double value) const noexcept;
        double ValueFromPoint(Point point) const noexcept;
        double SnapValue(double value) const noexcept;
        int HandleAt(Point point, bool includeDisabled) const noexcept;
        int NearestHandle(double value, bool includeDisabled) const noexcept;
        bool IsPointOnActiveTrack(Point point) const noexcept;
        void BeginHandleDrag(int index, Point point);
        void BeginTrackDrag(Point point);
        void MoveTrack(Point point);
        void SortHandles();
        bool AnyHandleDisabled() const noexcept;
        void NotifyValuesChanged(double oldPrimary);
        void NotifyChangeComplete();
        void EnsurePrimaryHandle();
        void DrawTooltip(RenderContext& context,
                         int handleIndex,
                         const Point& point,
                         const Color& background,
                         const Color& textColor);
        void FormatTooltip(int handleIndex, LKT::String& text);

        bool IsEditableActive() const noexcept
        {
            return m_editable && !AnyHandleDisabled();
        }

        double m_minimum = 0.0;
        double m_maximum = 100.0;
        double m_step = 1.0;
        Orientation m_orientation = Orientation::Horizontal;
        bool m_reverse = false;
        bool m_keyboardEnabled = true;
        bool m_dots = false;
        bool m_included = true;
        bool m_range = false;
        bool m_enabled = true;
        bool m_draggableTrack = false;
        bool m_editableRequested = false;
        bool m_editable = false;
        bool m_stepToMarksOnly = false;
        int m_minimumHandleCount = 0;
        int m_maximumHandleCount = 1000000;
        SliderTooltipMode m_tooltipMode = SliderTooltipMode::Auto;
        bool m_tooltipAutoAdjustOverflow = true;
        LKT::String m_tooltipPlacement = L"Top";

        LKT::FloatArray m_values;
        LKT::FloatArray m_disabledHandles;
        LKT::FloatArray m_markValues;
        LKT::StringArray m_markLabels;
        LKT::FloatArray m_dragStartValues;

        int m_activeHandle = 0;
        int m_hoverHandle = -1;
        DragMode m_dragMode = DragMode::None;
        Point m_dragStart{};
        double m_dragStartValue = 0.0;

        ValueChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
        ValuesChangedHandler m_valuesChanged = nullptr;
        void* m_valuesContext = nullptr;
        ChangeCompleteHandler m_changeComplete = nullptr;
        void* m_changeCompleteContext = nullptr;
        TooltipFormatter m_tooltipFormatter = nullptr;
        void* m_tooltipContext = nullptr;
    };
}
