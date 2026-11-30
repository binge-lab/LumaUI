#include <LumaUI/UI/Slider.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Slider::Slider()
    {
        SetFocusable(true);
        m_values.Add(0.0f);
        m_disabledHandles.Add(0.0f);
    }

    bool Slider::Blur()
    {
        Window* window = OwningWindow();
        if (!window)
            return false;
        if (window->FocusedElement() != this)
            return true;
        return window->FocusElement(nullptr);
    }

    bool Slider::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        (void)rect;
        (void)cornerRadius;
        return false;
    }

    void Slider::EnsurePrimaryHandle()
    {
        if (!m_values.IsEmpty())
            return;
        m_values.Add(static_cast<float>(m_minimum));
        m_disabledHandles.Add(0.0f);
        m_activeHandle = 0;
    }

    bool Slider::AnyHandleDisabled() const noexcept
    {
        for (LKT::usize i = 0; i < m_disabledHandles.Count(); ++i)
            if (m_disabledHandles[i] > 0.5f)
                return true;
        return false;
    }

    void Slider::SetMinimum(double value) noexcept
    {
        if (!CheckAccess())
            return;
        m_minimum = value;
        if (m_maximum < m_minimum)
            m_maximum = m_minimum;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetMaximum(double value) noexcept
    {
        if (!CheckAccess())
            return;
        m_maximum = value < m_minimum ? m_minimum : value;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetStep(double value) noexcept
    {
        if (!CheckAccess())
            return;
        m_step = value <= 0.0 ? 1.0 : value;
        m_stepToMarksOnly = false;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            m_values[i] = static_cast<float>(SnapValue(m_values[i]));
        SortHandles();
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetValue(double value) noexcept
    {
        if (!CheckAccess())
            return;
        EnsurePrimaryHandle();
        if (m_range && m_values.Count() > 1)
        {
            SetHandleValue(
                m_activeHandle >= 0 && m_activeHandle < static_cast<int>(m_values.Count()) ? m_activeHandle : 0, value);
            return;
        }
        const double oldPrimary = Value();
        m_values[0] = static_cast<float>(SnapValue(value));
        m_activeHandle = 0;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::SetRange(bool value) noexcept
    {
        if (!CheckAccess() || m_range == value)
            return;
        const double oldPrimary = Value();
        m_range = value;
        EnsurePrimaryHandle();
        if (m_range && m_values.Count() == 1)
        {
            const float current = m_values[0];
            m_values.Add(current);
            m_disabledHandles.Add(0.0f);
            m_values[0] = static_cast<float>(m_minimum);
            SortHandles();
            m_activeHandle = static_cast<int>(m_values.Count()) - 1;
        }
        else if (!m_range && m_values.Count() > 1)
        {
            const float keep = m_values[static_cast<LKT::usize>(
                LKT::Clamp(m_activeHandle, 0, static_cast<int>(m_values.Count()) - 1))];
            m_values.Clear();
            m_disabledHandles.Clear();
            m_values.Add(keep);
            m_disabledHandles.Add(0.0f);
            m_activeHandle = 0;
        }
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::ClearMarks()
    {
        if (!CheckAccess())
            return;
        m_markValues.Clear();
        m_markLabels.Clear();
        InvalidateVisual();
    }

    bool Slider::AddMark(double value, const LKT::String& label)
    {
        if (!CheckAccess() || value < m_minimum || value > m_maximum)
            return false;
        if (!m_markValues.Add(static_cast<float>(value)))
            return false;
        if (!m_markLabels.Add(label))
            return false;
        for (LKT::usize i = 0; i + 1 < m_markValues.Count(); ++i)
        {
            for (LKT::usize j = i + 1; j < m_markValues.Count(); ++j)
            {
                if (m_markValues[j] < m_markValues[i])
                {
                    const float v = m_markValues[i];
                    m_markValues[i] = m_markValues[j];
                    m_markValues[j] = v;
                    const LKT::String t = m_markLabels[i];
                    m_markLabels[i] = m_markLabels[j];
                    m_markLabels[j] = t;
                }
            }
        }
        InvalidateVisual();
        return true;
    }

    bool Slider::SetMarks(const LKT::String& specification)
    {
        if (!CheckAccess())
            return false;
        ClearMarks();
        if (specification.IsEmpty())
            return true;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            const LKT::String token = LKT::StringUtil::Trim(parts[i]);
            if (token.IsEmpty())
                continue;
            const wchar_t* raw = token.CStr();
            LKT::usize colon = token.Length();
            for (LKT::usize c = 0; c < token.Length(); ++c)
                if (raw[c] == L':')
                {
                    colon = c;
                    break;
                }
            const LKT::String valueText = LKT::StringUtil::Trim(token.SubString(0, colon));
            float parsed = 0.0f;
            if (!LKT::StringUtil::TryParseFloat(valueText, parsed))
                return false;
            LKT::String label = colon < token.Length()
                                    ? LKT::StringUtil::Trim(token.SubString(colon + 1, token.Length() - colon - 1))
                                    : valueText;
            if (!AddMark(parsed, label))
                return false;
        }
        return true;
    }

    void Slider::ClearHandles()
    {
        if (!CheckAccess())
            return;
        const double oldPrimary = Value();
        m_values.Clear();
        m_disabledHandles.Clear();
        m_activeHandle = -1;
        m_hoverHandle = -1;
        m_editable = m_editableRequested && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    bool Slider::AddHandle(double value, bool disabled)
    {
        if (!CheckAccess() || static_cast<int>(m_values.Count()) >= m_maximumHandleCount)
            return false;
        const double oldPrimary = Value();
        if (!m_values.Add(static_cast<float>(SnapValue(value))))
            return false;
        if (!m_disabledHandles.Add(disabled ? 1.0f : 0.0f))
            return false;
        SortHandles();
        m_range = m_values.Count() > 1 || m_range;
        m_activeHandle = NearestHandle(value, true);
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::RemoveHandle(int index)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_values.Count()))
            return false;
        if (HandleDisabled(index))
            return false;
        const int floorCount = m_range ? m_minimumHandleCount : 1;
        if (static_cast<int>(m_values.Count()) <= floorCount)
            return false;
        const double oldPrimary = Value();
        LKT::FloatArray nextValues;
        LKT::FloatArray nextDisabled;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (i == index)
                continue;
            nextValues.Add(m_values[static_cast<LKT::usize>(i)]);
            nextDisabled.Add(m_disabledHandles[static_cast<LKT::usize>(i)]);
        }
        m_values.Swap(nextValues);
        m_disabledHandles.Swap(nextDisabled);
        if (m_values.IsEmpty())
            m_activeHandle = -1;
        else
            m_activeHandle = LKT::Clamp(index, 0, static_cast<int>(m_values.Count()) - 1);
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    void Slider::SetHandleDisabled(int index, bool disabled) noexcept
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_disabledHandles.Count()))
            return;
        m_disabledHandles[static_cast<LKT::usize>(index)] = disabled ? 1.0f : 0.0f;
        if (disabled && m_activeHandle == index)
            m_dragMode = DragMode::None;
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        InvalidateVisual();
    }

    bool Slider::HandleDisabled(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(m_disabledHandles.Count()) &&
               m_disabledHandles[static_cast<LKT::usize>(index)] > 0.5f;
    }

    double Slider::HandleValue(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(m_values.Count())
                   ? static_cast<double>(m_values[static_cast<LKT::usize>(index)])
                   : m_minimum;
    }

    bool Slider::SetHandleValue(int index, double value)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_values.Count()) || HandleDisabled(index))
            return false;
        const double oldPrimary = Value();
        double next = SnapValue(value);
        const double current = m_values[static_cast<LKT::usize>(index)];
        for (int i = index - 1; i >= 0; --i)
        {
            if (HandleDisabled(i))
            {
                if (next < m_values[static_cast<LKT::usize>(i)])
                    next = m_values[static_cast<LKT::usize>(i)];
                break;
            }
        }
        for (int i = index + 1; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (HandleDisabled(i))
            {
                if (next > m_values[static_cast<LKT::usize>(i)])
                    next = m_values[static_cast<LKT::usize>(i)];
                break;
            }
        }
        m_values[static_cast<LKT::usize>(index)] = static_cast<float>(next);
        m_activeHandle = index;
        SortHandles();
        m_activeHandle = NearestHandle(next, true);
        if (current == next)
            return true;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::SetValues(const LKT::String& specification)
    {
        if (!CheckAccess())
            return false;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        if (parts.IsEmpty())
            return false;
        LKT::FloatArray values;
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            float parsed = 0.0f;
            if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[i]), parsed))
                return false;
            values.Add(static_cast<float>(SnapValue(parsed)));
        }
        if (static_cast<int>(values.Count()) > m_maximumHandleCount)
            return false;
        const double oldPrimary = Value();
        m_values = values;
        m_disabledHandles.Resize(m_values.Count());
        for (LKT::usize i = 0; i < m_disabledHandles.Count(); ++i)
            m_disabledHandles[i] = 0.0f;
        m_range = m_values.Count() > 1;
        m_editable = m_editableRequested && !m_draggableTrack;
        SortHandles();
        m_activeHandle = m_values.IsEmpty() ? -1 : 0;
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
        return true;
    }

    bool Slider::SetDisabledHandles(const LKT::String& specification)
    {
        if (!CheckAccess())
            return false;
        if (m_values.IsEmpty())
            return true;
        const LKT::StringArray parts = LKT::StringUtil::Split(specification, L'|');
        m_disabledHandles.Resize(m_values.Count());
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
        {
            bool disabled = false;
            if (i < parts.Count())
            {
                const LKT::String token = LKT::StringUtil::Trim(parts[i]);
                disabled = LKT::StringUtil::EqualsIgnoreCase(token, L"True") ||
                           LKT::StringUtil::EqualsIgnoreCase(token, L"1") ||
                           LKT::StringUtil::EqualsIgnoreCase(token, L"Yes");
            }
            m_disabledHandles[i] = disabled ? 1.0f : 0.0f;
        }
        m_editable = m_editableRequested && !AnyHandleDisabled() && !m_draggableTrack;
        InvalidateVisual();
        return true;
    }

    void Slider::SortHandles()
    {
        while (m_disabledHandles.Count() < m_values.Count())
            m_disabledHandles.Add(0.0f);
        for (LKT::usize i = 0; i + 1 < m_values.Count(); ++i)
        {
            for (LKT::usize j = i + 1; j < m_values.Count(); ++j)
            {
                if (m_values[j] < m_values[i])
                {
                    const float value = m_values[i];
                    m_values[i] = m_values[j];
                    m_values[j] = value;
                    const float disabled = m_disabledHandles[i];
                    m_disabledHandles[i] = m_disabledHandles[j];
                    m_disabledHandles[j] = disabled;
                }
            }
        }
    }

    void Slider::NotifyValuesChanged(double oldPrimary)
    {
        const double primary = Value();
        NotifyPropertyChanged(L"Value");
        NotifyPropertyChanged(L"Values");
        if (m_changed && oldPrimary != primary)
            m_changed(*this, oldPrimary, primary, m_context);
        if (m_valuesChanged)
            m_valuesChanged(*this, m_activeHandle, m_valuesContext);
    }

    void Slider::NotifyChangeComplete()
    {
        if (m_changeComplete)
            m_changeComplete(*this, m_activeHandle, m_changeCompleteContext);
    }

    double Slider::SnapValue(double value) const noexcept
    {
        double next = LKT::Clamp(value, m_minimum, m_maximum);
        if (m_stepToMarksOnly && !m_markValues.IsEmpty())
        {
            double best = m_minimum;
            double bestDistance = next >= m_minimum ? next - m_minimum : m_minimum - next;
            const double maxDistance = next >= m_maximum ? next - m_maximum : m_maximum - next;
            if (maxDistance < bestDistance)
            {
                best = m_maximum;
                bestDistance = maxDistance;
            }
            for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
            {
                const double mark = m_markValues[i];
                const double distance = next >= mark ? next - mark : mark - next;
                if (distance < bestDistance)
                {
                    best = mark;
                    bestDistance = distance;
                }
            }
            return best;
        }
        if (m_step > 0.0)
        {
            const double scaled = (next - m_minimum) / m_step;
            const long steps = static_cast<long>(scaled + 0.5);
            next = m_minimum + static_cast<double>(steps) * m_step;
        }
        return LKT::Clamp(next, m_minimum, m_maximum);
    }

    Rect Slider::RailRect() const noexcept
    {
        const Rect b = Bounds();
        if (m_orientation == Orientation::Horizontal)
            return {b.x + 10.0f, b.y + b.height * 0.5f - 2.0f, LKT::Max(1.0f, b.width - 20.0f), 4.0f};
        return {b.x + b.width * 0.5f - 2.0f, b.y + 10.0f, 4.0f, LKT::Max(1.0f, b.height - 20.0f)};
    }

    Point Slider::PointForValue(double value) const noexcept
    {
        const Rect rail = RailRect();
        const double span = m_maximum - m_minimum;
        double ratio = span <= 0.0 ? 0.0 : (LKT::Clamp(value, m_minimum, m_maximum) - m_minimum) / span;
        if (m_reverse)
            ratio = 1.0 - ratio;
        if (m_orientation == Orientation::Horizontal)
            return {rail.x + rail.width * static_cast<float>(ratio), rail.y + rail.height * 0.5f};
        return {rail.x + rail.width * 0.5f, rail.y + rail.height * static_cast<float>(1.0 - ratio)};
    }

    double Slider::ValueFromPoint(Point point) const noexcept
    {
        const Rect rail = RailRect();
        double ratio = 0.0;
        if (m_orientation == Orientation::Horizontal)
            ratio = (point.x - rail.x) / LKT::Max(1.0f, rail.width);
        else
            ratio = 1.0 - (point.y - rail.y) / LKT::Max(1.0f, rail.height);
        ratio = LKT::Clamp(ratio, 0.0, 1.0);
        if (m_reverse)
            ratio = 1.0 - ratio;
        return SnapValue(m_minimum + (m_maximum - m_minimum) * ratio);
    }

    int Slider::HandleAt(Point point, bool includeDisabled) const noexcept
    {
        int best = -1;
        float bestDistance = 1000000.0f;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (!includeDisabled && HandleDisabled(i))
                continue;
            const Point p = PointForValue(m_values[static_cast<LKT::usize>(i)]);
            const float dx = point.x - p.x;
            const float dy = point.y - p.y;
            const float distance = dx * dx + dy * dy;
            if (distance <= 14.0f * 14.0f && distance < bestDistance)
            {
                best = i;
                bestDistance = distance;
            }
        }
        return best;
    }

    int Slider::NearestHandle(double value, bool includeDisabled) const noexcept
    {
        int best = -1;
        double bestDistance = 1.0e100;
        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            if (!includeDisabled && HandleDisabled(i))
                continue;
            const double v = m_values[static_cast<LKT::usize>(i)];
            const double distance = value >= v ? value - v : v - value;
            if (distance < bestDistance)
            {
                best = i;
                bestDistance = distance;
            }
        }
        return best;
    }

    bool Slider::IsPointOnActiveTrack(Point point) const noexcept
    {
        if (!m_range || m_values.Count() < 2)
            return false;
        const Point first = PointForValue(m_values[0]);
        const Point last = PointForValue(m_values[m_values.Count() - 1]);
        if (m_orientation == Orientation::Horizontal)
        {
            const float left = LKT::Min(first.x, last.x), right = LKT::Max(first.x, last.x);
            return point.x >= left && point.x <= right && point.y >= first.y - 10.0f && point.y <= first.y + 10.0f;
        }
        const float top = LKT::Min(first.y, last.y), bottom = LKT::Max(first.y, last.y);
        return point.y >= top && point.y <= bottom && point.x >= first.x - 10.0f && point.x <= first.x + 10.0f;
    }

    void Slider::BeginHandleDrag(int index, Point point)
    {
        if (index < 0 || HandleDisabled(index))
            return;
        m_activeHandle = index;
        m_dragMode = DragMode::Handle;
        m_dragStart = point;
        m_dragStartValue = HandleValue(index);
    }

    void Slider::BeginTrackDrag(Point point)
    {
        if (!m_draggableTrack || AnyHandleDisabled() || m_values.Count() < 2)
            return;
        m_dragMode = DragMode::Track;
        m_dragStart = point;
        m_dragStartValue = ValueFromPoint(point);
        m_dragStartValues = m_values;
    }

    void Slider::MoveTrack(Point point)
    {
        if (m_dragMode != DragMode::Track || m_dragStartValues.IsEmpty())
            return;
        double delta = ValueFromPoint(point) - m_dragStartValue;
        const double low = m_dragStartValues[0];
        const double high = m_dragStartValues[m_dragStartValues.Count() - 1];
        if (low + delta < m_minimum)
            delta = m_minimum - low;
        if (high + delta > m_maximum)
            delta = m_maximum - high;
        const double oldPrimary = Value();
        for (LKT::usize i = 0; i < m_values.Count() && i < m_dragStartValues.Count(); ++i)
            m_values[i] =
                static_cast<float>(LKT::Clamp(static_cast<double>(m_dragStartValues[i]) + delta, m_minimum, m_maximum));
        NotifyValuesChanged(oldPrimary);
        InvalidateVisual();
    }

    void Slider::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_enabled)
        {
            args.handled = true;
            return;
        }
        Focus();
        EnsurePrimaryHandle();
        const int direct = HandleAt(args.position, true);
        if (direct >= 0)
        {
            m_activeHandle = direct;
            if (!HandleDisabled(direct))
                BeginHandleDrag(direct, args.position);
            args.handled = true;
            InvalidateVisual();
            return;
        }
        // A disabled handle is a hard movement boundary. Do not translate the
        // whole active track through it; individual enabled handles can still move.
        if (m_draggableTrack && !AnyHandleDisabled() && IsPointOnActiveTrack(args.position))
        {
            BeginTrackDrag(args.position);
            args.handled = true;
            InvalidateVisual();
            return;
        }
        const double value = ValueFromPoint(args.position);
        if (IsEditableActive() && static_cast<int>(m_values.Count()) < m_maximumHandleCount)
        {
            AddHandle(value, false);
            BeginHandleDrag(m_activeHandle, args.position);
            args.handled = true;
            return;
        }
        const int nearest = NearestHandle(value, false);
        if (nearest >= 0)
        {
            BeginHandleDrag(nearest, args.position);
            SetHandleValue(nearest, value);
        }
        args.handled = true;
    }

    void Slider::OnMouseMove(MouseEventArgs& args)
    {
        if (!m_enabled)
            return;
        const int hover = HandleAt(args.position, true);
        if (hover != m_hoverHandle)
        {
            m_hoverHandle = hover;
            InvalidateVisual();
        }
        if (!args.leftButtonDown || m_dragMode == DragMode::None)
            return;
        if (m_dragMode == DragMode::Handle && m_activeHandle >= 0)
            SetHandleValue(m_activeHandle, ValueFromPoint(args.position));
        else if (m_dragMode == DragMode::Track)
            MoveTrack(args.position);
        args.handled = true;
    }

    void Slider::OnMouseLeave(MouseEventArgs&)
    {
        if (m_hoverHandle != -1)
        {
            m_hoverHandle = -1;
            InvalidateVisual();
        }
    }

    void Slider::OnMouseUp(MouseEventArgs& args)
    {
        if (!m_enabled)
        {
            m_dragMode = DragMode::None;
            return;
        }
        if (m_dragMode == DragMode::None)
            return;
        if (m_dragMode == DragMode::Handle && IsEditableActive() && m_activeHandle >= 0)
        {
            const Rect rail = RailRect();
            bool remove = false;
            if (m_orientation == Orientation::Horizontal)
                remove = args.position.y < rail.y - 28.0f || args.position.y > rail.y + rail.height + 28.0f;
            else
                remove = args.position.x < rail.x - 28.0f || args.position.x > rail.x + rail.width + 28.0f;
            if (remove)
                RemoveHandle(m_activeHandle);
        }
        m_dragMode = DragMode::None;
        NotifyChangeComplete();
        args.handled = true;
        InvalidateVisual();
    }

    void Slider::OnKeyDown(KeyEventArgs& args)
    {
        if (!m_enabled || !m_keyboardEnabled)
            return;
        EnsurePrimaryHandle();
        if (m_activeHandle < 0 || m_activeHandle >= static_cast<int>(m_values.Count()))
            m_activeHandle = 0;
        if (HandleDisabled(m_activeHandle))
            return;
        const double ordinaryStep = m_step > 0.0 ? m_step : 1.0;
        bool handled = false;
        const bool backwardKey = args.virtualKey == VK_LEFT || args.virtualKey == VK_DOWN;
        const bool forwardKey = args.virtualKey == VK_RIGHT || args.virtualKey == VK_UP;
        if (backwardKey || forwardKey)
        {
            bool increase = forwardKey;
            if (m_reverse)
                increase = !increase;
            const double current = HandleValue(m_activeHandle);
            double target = current;
            if (m_stepToMarksOnly)
            {
                bool found = false;
                const double boundary = increase ? m_maximum : m_minimum;
                if ((increase && boundary > current) || (!increase && boundary < current))
                {
                    target = boundary;
                    found = true;
                }
                for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
                {
                    const double mark = m_markValues[i];
                    if (increase && mark > current && (!found || mark < target))
                    {
                        target = mark;
                        found = true;
                    }
                    else if (!increase && mark < current && (!found || mark > target))
                    {
                        target = mark;
                        found = true;
                    }
                }
                if (found)
                    SetHandleValue(m_activeHandle, target);
            }
            else
                SetHandleValue(m_activeHandle, current + (increase ? ordinaryStep : -ordinaryStep));
            handled = true;
        }
        else if (args.virtualKey == VK_HOME)
        {
            SetHandleValue(m_activeHandle, m_minimum);
            handled = true;
        }
        else if (args.virtualKey == VK_END)
        {
            SetHandleValue(m_activeHandle, m_maximum);
            handled = true;
        }
        else if ((args.virtualKey == VK_DELETE || args.virtualKey == VK_BACK) && IsEditableActive())
        {
            handled = RemoveHandle(m_activeHandle);
        }
        else if (args.virtualKey == VK_TAB && m_values.Count() > 1)
        {
            int next = m_activeHandle;
            for (int step = 0; step < static_cast<int>(m_values.Count()); ++step)
            {
                next = args.shift ? (next <= 0 ? static_cast<int>(m_values.Count()) - 1 : next - 1)
                                  : (next + 1) % static_cast<int>(m_values.Count());
                if (!HandleDisabled(next))
                {
                    m_activeHandle = next;
                    handled = true;
                    InvalidateVisual();
                    break;
                }
            }
        }
        if (handled)
        {
            NotifyChangeComplete();
            args.handled = true;
        }
    }

    Size Slider::MeasureOverride(const Size& availableSize)
    {
        return m_orientation == Orientation::Horizontal
                   ? Size{LKT::Min(availableSize.width, 220.0f),
                          LKT::Min(availableSize.height, m_markValues.IsEmpty() ? 32.0f : 54.0f)}
                   : Size{LKT::Min(availableSize.width, m_markValues.IsEmpty() ? 32.0f : 72.0f),
                          LKT::Min(availableSize.height, 220.0f)};
    }

    void Slider::FormatTooltip(int handleIndex, LKT::String& text)
    {
        text.Clear();
        if (handleIndex < 0 || handleIndex >= static_cast<int>(m_values.Count()))
            return;
        if (m_tooltipFormatter)
        {
            m_tooltipFormatter(*this, handleIndex, HandleValue(handleIndex), text, m_tooltipContext);
            return;
        }
        wchar_t buffer[64]{};
        swprintf_s(buffer, 64, L"%.8g", HandleValue(handleIndex));
        text = buffer;
    }

    void Slider::DrawTooltip(
        RenderContext& context, int handleIndex, const Point& point, const Color& background, const Color& textColor)
    {
        LKT::String text;
        FormatTooltip(handleIndex, text);
        if (text.IsEmpty())
            return;
        const float width = LKT::Max(40.0f, 14.0f + static_cast<float>(text.Length()) * 7.6f);
        const float height = 28.0f;
        Rect bubble{};
        const bool right = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"Right");
        const bool rightTop = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"RightTop");
        const bool rightBottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"RightBottom");
        const bool left = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"Left");
        const bool leftTop = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"LeftTop");
        const bool leftBottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"LeftBottom");
        const bool bottom = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"Bottom");
        const bool bottomLeft = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"BottomLeft");
        const bool bottomRight = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"BottomRight");
        const bool topLeft = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"TopLeft");
        const bool topRight = LKT::StringUtil::EqualsIgnoreCase(m_tooltipPlacement, L"TopRight");
        if (right || rightTop || rightBottom)
        {
            float y = point.y - height * 0.5f;
            if (rightTop)
                y = point.y - height + 7.0f;
            else if (rightBottom)
                y = point.y - 7.0f;
            bubble = {point.x + 14.0f, y, width, height};
        }
        else if (left || leftTop || leftBottom)
        {
            float y = point.y - height * 0.5f;
            if (leftTop)
                y = point.y - height + 7.0f;
            else if (leftBottom)
                y = point.y - 7.0f;
            bubble = {point.x - width - 14.0f, y, width, height};
        }
        else if (bottom || bottomLeft || bottomRight)
        {
            float x = point.x - width * 0.5f;
            if (bottomLeft)
                x = point.x - width + 7.0f;
            else if (bottomRight)
                x = point.x - 7.0f;
            bubble = {x, point.y + 14.0f, width, height};
        }
        else
        {
            float x = point.x - width * 0.5f;
            if (topLeft)
                x = point.x - width + 7.0f;
            else if (topRight)
                x = point.x - 7.0f;
            bubble = {x, point.y - height - 14.0f, width, height};
        }
        if (m_tooltipAutoAdjustOverflow && OwningWindow() && OwningWindow()->Handle())
        {
            RECT nativeClient{};
            if (::GetClientRect(OwningWindow()->Handle(), &nativeClient))
            {
                const float scale = LKT::Max(0.01f, OwningWindow()->DpiScale());
                const float clientWidth = static_cast<float>(nativeClient.right - nativeClient.left) / scale;
                const float clientHeight = static_cast<float>(nativeClient.bottom - nativeClient.top) / scale;
                if (bubble.x < 2.0f)
                    bubble.x = 2.0f;
                if (bubble.y < 2.0f)
                    bubble.y = 2.0f;
                if (bubble.x + bubble.width > clientWidth - 2.0f)
                    bubble.x = LKT::Max(2.0f, clientWidth - bubble.width - 2.0f);
                if (bubble.y + bubble.height > clientHeight - 2.0f)
                    bubble.y = LKT::Max(2.0f, clientHeight - bubble.height - 2.0f);
            }
        }
        context.FillRoundedRectangle(bubble, 6.0f, background);
        context.DrawText(
            text, bubble, 12.0f, textColor, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void Slider::OnRender(RenderContext& context)
    {
        const Rect rail = RailRect();
        const Color railColor = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color activeColor = m_foregroundExplicit
                                      ? m_foreground
                                      : ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        const Color surfaceColor = ResolveThemeColor(ThemeColorRole::Surface, Color::White());
        const Color hoverColor = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        Color mutedColor = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        Color textColor = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        Color effectiveRail = railColor;
        Color effectiveActive = activeColor;
        Color effectiveSurface = surfaceColor;
        if (!m_enabled)
        {
            effectiveRail.a *= 0.55f;
            effectiveActive.a *= 0.42f;
            effectiveSurface.a *= 0.72f;
            mutedColor.a *= 0.62f;
            textColor.a *= 0.55f;
        }
        if (m_backBrush)
            context.FillRoundedRectangle(rail, 2.0f, *m_backBrush);
        else
            context.FillRoundedRectangle(rail, 2.0f, effectiveRail);

        if (m_dots && !m_stepToMarksOnly && m_step > 0.0 && m_maximum > m_minimum)
        {
            const int count = static_cast<int>((m_maximum - m_minimum) / m_step + 0.5);
            if (count <= 1000)
            {
                for (int i = 0; i <= count; ++i)
                {
                    const Point p = PointForValue(m_minimum + static_cast<double>(i) * m_step);
                    context.FillRoundedRectangle({p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f}, 3.0f, effectiveSurface);
                    context.DrawRoundedRectangle({p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f}, 3.0f, effectiveRail, 1.0f);
                }
            }
        }

        if (!m_values.IsEmpty() && m_included)
        {
            Point start = PointForValue(m_range && m_values.Count() > 1 ? m_values[0] : m_minimum);
            Point end = PointForValue(m_range && m_values.Count() > 1 ? m_values[m_values.Count() - 1] : m_values[0]);
            if (m_orientation == Orientation::Horizontal)
            {
                const float x = LKT::Min(start.x, end.x);
                context.FillRoundedRectangle(
                    {x, rail.y, LKT::Max(0.0f, (start.x > end.x ? start.x - end.x : end.x - start.x)), rail.height},
                    2.0f,
                    effectiveActive);
            }
            else
            {
                const float y = LKT::Min(start.y, end.y);
                context.FillRoundedRectangle(
                    {rail.x, y, rail.width, LKT::Max(0.0f, (start.y > end.y ? start.y - end.y : end.y - start.y))},
                    2.0f,
                    effectiveActive);
            }
        }

        for (LKT::usize i = 0; i < m_markValues.Count(); ++i)
        {
            const double markValue = m_markValues[i];
            const Point p = PointForValue(markValue);
            bool active = false;
            if (m_included && !m_values.IsEmpty())
            {
                if (m_range && m_values.Count() > 1)
                    active = markValue >= m_values[0] && markValue <= m_values[m_values.Count() - 1];
                else
                    active = markValue >= m_minimum && markValue <= m_values[0];
            }
            const Color dotColor = active ? effectiveActive : effectiveRail;
            context.FillRoundedRectangle({p.x - 4.0f, p.y - 4.0f, 8.0f, 8.0f}, 4.0f, effectiveSurface);
            context.DrawRoundedRectangle({p.x - 4.0f, p.y - 4.0f, 8.0f, 8.0f}, 4.0f, dotColor, 1.5f);
            if (i < m_markLabels.Count() && !m_markLabels[i].IsEmpty())
            {
                if (m_orientation == Orientation::Horizontal)
                    context.DrawText(m_markLabels[i],
                                     {p.x - 42.0f, p.y + 10.0f, 84.0f, 24.0f},
                                     11.0f,
                                     mutedColor,
                                     DWRITE_TEXT_ALIGNMENT_CENTER,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                else
                    context.DrawText(m_markLabels[i],
                                     {p.x + 12.0f, p.y - 12.0f, 70.0f, 24.0f},
                                     11.0f,
                                     mutedColor,
                                     DWRITE_TEXT_ALIGNMENT_LEADING,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }

        for (int i = 0; i < static_cast<int>(m_values.Count()); ++i)
        {
            const Point p = PointForValue(m_values[static_cast<LKT::usize>(i)]);
            const bool disabled = HandleDisabled(i);
            const bool hot = i == m_hoverHandle || (IsFocused() && i == m_activeHandle) ||
                             (m_dragMode == DragMode::Handle && i == m_activeHandle);
            const float size = hot ? 12.0f : 10.0f;
            const Rect handle{p.x - size * 0.5f, p.y - size * 0.5f, size, size};
            const Color outline = disabled ? mutedColor : effectiveActive;
            context.FillRoundedRectangle(handle, size * 0.5f, effectiveSurface);
            context.DrawRoundedRectangle(handle, size * 0.5f, outline, hot ? 2.5f : 2.0f);
            if (hot && !disabled)
            {
                Color halo = effectiveActive;
                halo.a *= 0.18f;
                context.DrawRoundedRectangle(
                    {handle.x - 4.0f, handle.y - 4.0f, handle.width + 8.0f, handle.height + 8.0f},
                    (size + 8.0f) * 0.5f,
                    halo,
                    4.0f);
            }
        }

        int tooltipHandle = -1;
        if (!m_enabled)
            return;
        if (m_tooltipMode == SliderTooltipMode::Always)
            tooltipHandle = m_activeHandle >= 0 ? m_activeHandle : (m_values.IsEmpty() ? -1 : 0);
        else if (m_tooltipMode == SliderTooltipMode::Auto)
            tooltipHandle = m_dragMode != DragMode::None ? m_activeHandle : m_hoverHandle;
        if (tooltipHandle >= 0 && tooltipHandle < static_cast<int>(m_values.Count()))
            DrawTooltip(context,
                        tooltipHandle,
                        PointForValue(m_values[static_cast<LKT::usize>(tooltipHandle)]),
                        hoverColor,
                        textColor);
    }

    CursorKind Slider::QueryCursor(Point) const noexcept
    {
        return m_enabled ? CursorKind::Hand : CursorKind::Arrow;
    }

}
