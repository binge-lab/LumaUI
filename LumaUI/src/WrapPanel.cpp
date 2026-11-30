#include <LumaUI/UI/WrapPanel.h>
#include <LumaKit/Core/Utility.h>
#include <float.h>
#include <math.h>

namespace
{
    // Match ScrollViewer's unbounded measurement convention. The flow axis is
    // always measured against its real constraint; only the cross axis is open.
    constexpr float UnboundedMeasure = 100000.0f;

    bool IsFiniteDimension(float value) noexcept
    {
        return value >= -FLT_MAX && value <= FLT_MAX;
    }

    float NonNegative(float value) noexcept
    {
        return IsFiniteDimension(value) && value > 0.0f ? value : 0.0f;
    }

    float OptionalDimension(float value) noexcept
    {
        return IsFiniteDimension(value) && value >= 0.0f ? value : -1.0f;
    }

    float Constraint(float value) noexcept
    {
        if (value > FLT_MAX)
        {
            return UnboundedMeasure;
        }
        return NonNegative(value);
    }
}

namespace LUI
{
    WrapPanel::~WrapPanel()
    {
        delete[] m_slots;
        delete[] m_spaces;
    }

    void WrapPanel::LayoutPropertyChanged()
    {
        m_measuredFlowSize = -1.0f;
        m_layoutReady = false;
        InvalidateLayout();
        InvalidateVisual();
    }

    void WrapPanel::SetOrientation(Orientation value) noexcept
    {
        if (!CheckAccess() || m_orientation == value)
        {
            return;
        }
        m_orientation = value;
        LayoutPropertyChanged();
    }

    void WrapPanel::SetPadding(const Thickness& value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        const Thickness padding(NonNegative(value.left), NonNegative(value.top),
                                NonNegative(value.right), NonNegative(value.bottom));
        if (m_padding.left == padding.left && m_padding.top == padding.top &&
            m_padding.right == padding.right && m_padding.bottom == padding.bottom)
        {
            return;
        }
        m_padding = padding;
        LayoutPropertyChanged();
    }

    void WrapPanel::SetHorizontalSpacing(float value) noexcept
    {
        value = NonNegative(value);
        if (!CheckAccess() || m_horizontalSpacing == value)
        {
            return;
        }
        m_horizontalSpacing = value;
        LayoutPropertyChanged();
    }

    void WrapPanel::SetVerticalSpacing(float value) noexcept
    {
        value = NonNegative(value);
        if (!CheckAccess() || m_verticalSpacing == value)
        {
            return;
        }
        m_verticalSpacing = value;
        LayoutPropertyChanged();
    }

    void WrapPanel::SetItemWidth(float value) noexcept
    {
        value = OptionalDimension(value);
        if (!CheckAccess() || m_itemWidth == value)
        {
            return;
        }
        m_itemWidth = value;
        LayoutPropertyChanged();
    }

    void WrapPanel::SetItemHeight(float value) noexcept
    {
        value = OptionalDimension(value);
        if (!CheckAccess() || m_itemHeight == value)
        {
            return;
        }
        m_itemHeight = value;
        LayoutPropertyChanged();
    }

    Size WrapPanel::ItemSlot(const UIElement& child, const Size& innerSize) const noexcept
    {
        const Size desired = child.DesiredSize();
        Size slot{m_itemWidth >= 0.0f ? m_itemWidth : NonNegative(desired.width),
                  m_itemHeight >= 0.0f ? m_itemHeight : NonNegative(desired.height)};
        // Oversized children are constrained to the entire available flow axis.
        // A normal item is never shrunk just to force it into an existing hole.
        if (m_orientation == Orientation::Horizontal)
        {
            slot.width = LKT::Min(slot.width, innerSize.width);
        }
        else
        {
            slot.height = LKT::Min(slot.height, innerSize.height);
        }
        return slot;
    }

    Size WrapPanel::ChildConstraint(const Size& innerSize) const noexcept
    {
        const bool horizontal = m_orientation == Orientation::Horizontal;
        Size constraint{horizontal ? innerSize.width : UnboundedMeasure,
                        horizontal ? UnboundedMeasure : innerSize.height};
        if (m_itemWidth >= 0.0f)
        {
            constraint.width = horizontal ? LKT::Min(m_itemWidth, innerSize.width) : m_itemWidth;
        }
        if (m_itemHeight >= 0.0f)
        {
            constraint.height = horizontal ? m_itemHeight : LKT::Min(m_itemHeight, innerSize.height);
        }
        return constraint;
    }

    bool WrapPanel::ReserveSlots(LKT::usize count)
    {
        if (count <= m_slotCapacity)
        {
            return true;
        }
        const LKT::usize maximum = static_cast<LKT::usize>(-1) / sizeof(Rect);
        if (count > maximum)
        {
            return false;
        }
        const LKT::usize grown = m_slotCapacity <= maximum / 2 ? m_slotCapacity * 2 : maximum;
        const LKT::usize capacity = LKT::Max(count, LKT::Max(static_cast<LKT::usize>(16), grown));
        Rect* slots = new Rect[capacity];
        if (!slots)
        {
            return false;
        }
        delete[] m_slots;
        m_slots = slots;
        m_slotCapacity = capacity;
        return true;
    }

    bool WrapPanel::ReserveSpaces(LKT::usize count)
    {
        if (count <= m_spaceCapacity)
        {
            return true;
        }
        const LKT::usize maximum = static_cast<LKT::usize>(-1) / sizeof(PackingSpace);
        if (count > maximum)
        {
            return false;
        }
        const LKT::usize grown = m_spaceCapacity <= maximum / 2 ? m_spaceCapacity * 2 : maximum;
        const LKT::usize capacity = LKT::Max(count, LKT::Max(static_cast<LKT::usize>(16), grown));
        PackingSpace* spaces = new PackingSpace[capacity];
        if (!spaces)
        {
            return false;
        }
        for (LKT::usize index = 0; index < m_spaceCount; ++index)
        {
            spaces[index] = m_spaces[index];
        }
        delete[] m_spaces;
        m_spaces = spaces;
        m_spaceCapacity = capacity;
        return true;
    }

    void WrapPanel::AppendSpace(const PackingSpace& space) noexcept
    {
        // SplitSpaces reserves storage for all four fragments before calling here.
        if (space.right > space.left && space.bottom > space.top)
        {
            m_spaces[m_spaceCount++] = space;
        }
    }

    void WrapPanel::RemoveSpace(LKT::usize index) noexcept
    {
        // Array order is not a placement priority; PackDense compares coordinates.
        m_spaces[index] = m_spaces[--m_spaceCount];
    }

    void WrapPanel::PruneSpaces() noexcept
    {
        LKT::usize first = 0;
        while (first < m_spaceCount)
        {
            bool removedFirst = false;
            LKT::usize second = first + 1;
            while (second < m_spaceCount)
            {
                const PackingSpace a = m_spaces[first];
                const PackingSpace b = m_spaces[second];
                if (a.left >= b.left && a.top >= b.top && a.right <= b.right && a.bottom <= b.bottom)
                {
                    RemoveSpace(first);
                    removedFirst = true;
                    break;
                }
                if (b.left >= a.left && b.top >= a.top && b.right <= a.right && b.bottom <= a.bottom)
                {
                    RemoveSpace(second);
                }
                else
                {
                    ++second;
                }
            }
            if (!removedFirst)
            {
                ++first;
            }
        }
    }

    bool WrapPanel::SplitSpaces(const PackingSpace& occupied)
    {
        const LKT::usize count = m_spaceCount;
        if (count > static_cast<LKT::usize>(-1) / 5 || !ReserveSpaces(count * 5))
        {
            return false;
        }
        for (LKT::usize index = 0; index < count; ++index)
        {
            const PackingSpace space = m_spaces[index];
            if (occupied.left >= space.right || occupied.right <= space.left ||
                occupied.top >= space.bottom || occupied.bottom <= space.top)
            {
                continue;
            }

            // Split every intersecting free rectangle, not just the chosen one.
            // Overlapping free rectangles are intentional: they retain cavities
            // beneath a wide spanning item that a skyline-only algorithm loses.
            m_spaces[index].right = space.left;
            if (occupied.left > space.left)
            {
                AppendSpace({space.left, space.top, occupied.left, space.bottom});
            }
            if (occupied.right < space.right)
            {
                AppendSpace({occupied.right, space.top, space.right, space.bottom});
            }
            if (occupied.top > space.top)
            {
                AppendSpace({space.left, space.top, space.right, occupied.top});
            }
            if (occupied.bottom < space.bottom)
            {
                AppendSpace({space.left, occupied.bottom, space.right, space.bottom});
            }
        }
        LKT::usize retained = 0;
        for (LKT::usize index = 0; index < m_spaceCount; ++index)
        {
            const PackingSpace space = m_spaces[index];
            if (space.right > space.left && space.bottom > space.top)
            {
                m_spaces[retained++] = space;
            }
        }
        m_spaceCount = retained;
        PruneSpaces();
        return true;
    }

    bool WrapPanel::PackUniform(float flowLimit, float flowGap, float crossGap, float itemFlow)
    {
        const double stride = static_cast<double>(itemFlow) + flowGap;
        const double possible = floor((static_cast<double>(flowLimit) + flowGap) / stride);
        const LKT::usize columns = possible >= static_cast<double>(m_slotCount)
                                      ? m_slotCount
                                      : (possible >= 1.0 ? static_cast<LKT::usize>(possible) : 1);
        if (!m_columnEnds.Resize(columns))
        {
            return false;
        }
        for (LKT::usize column = 0; column < columns; ++column)
        {
            m_columnEnds[column] = 0.0f;
        }
        for (LKT::usize index = 0; index < m_slotCount; ++index)
        {
            Rect& slot = m_slots[index];
            if (slot.width <= 0.0f || slot.height <= 0.0f)
            {
                continue;
            }
            LKT::usize shortest = 0;
            for (LKT::usize column = 1; column < columns; ++column)
            {
                if (m_columnEnds[column] < m_columnEnds[shortest])
                {
                    shortest = column;
                }
            }
            slot.x = static_cast<float>(static_cast<double>(shortest) * stride);
            slot.y = m_columnEnds[shortest];
            m_columnEnds[shortest] = slot.y + slot.height + crossGap;
        }
        return true;
    }

    bool WrapPanel::PackDense(float flowLimit, float flowGap, float crossGap)
    {
        // A single-column stack is an upper bound for the growing axis. Use
        // double boundaries for free-space subtraction to avoid float drift.
        double crossLimit = 0.0;
        for (LKT::usize index = 0; index < m_slotCount; ++index)
        {
            const Rect& slot = m_slots[index];
            if (slot.width > 0.0f && slot.height > 0.0f)
            {
                crossLimit += static_cast<double>(slot.height) + crossGap;
            }
        }
        m_spaceCount = 0;
        if (!ReserveSpaces(1))
        {
            return false;
        }
        // Padding is external. A trailing gap in this virtual bin lets items
        // touch the far content edge; it is excluded from DesiredSize.
        AppendSpace({0.0, 0.0, static_cast<double>(flowLimit) + flowGap, crossLimit});
        for (LKT::usize index = 0; index < m_slotCount; ++index)
        {
            Rect& slot = m_slots[index];
            if (slot.width <= 0.0f || slot.height <= 0.0f)
            {
                continue;
            }
            const double width = static_cast<double>(slot.width) + flowGap;
            const double height = static_cast<double>(slot.height) + crossGap;
            LKT::usize best = m_spaceCount;
            for (LKT::usize candidate = 0; candidate < m_spaceCount; ++candidate)
            {
                const PackingSpace& space = m_spaces[candidate];
                if (space.left + width > space.right || space.top + height > space.bottom)
                {
                    continue;
                }
                if (best == m_spaceCount || space.top < m_spaces[best].top ||
                    (space.top == m_spaces[best].top && space.left < m_spaces[best].left))
                {
                    best = candidate;
                }
            }
            if (best == m_spaceCount)
            {
                return false;
            }
            const PackingSpace space = m_spaces[best];
            slot.x = static_cast<float>(space.left);
            slot.y = static_cast<float>(space.top);
            if (!SplitSpaces({space.left, space.top, space.left + width, space.top + height}))
            {
                return false;
            }
        }
        return true;
    }

    Size WrapPanel::FallbackLayout(const Size& innerSize, bool measureChildren, bool arrangeChildren)
    {
        // A conservative single-column/row fallback has no scratch allocations.
        // Never use a partial packing result or overlap items after a failure.
        const bool horizontal = m_orientation == Orientation::Horizontal;
        const float gap = horizontal ? m_verticalSpacing : m_horizontalSpacing;
        const Size constraint = ChildConstraint(innerSize);
        const Rect bounds = Bounds();
        float usedCross = 0.0f;
        float usedFlow = 0.0f;
        bool hasItem = false;
        for (LKT::usize index = 0; index < ChildCount(); ++index)
        {
            UIElement* child = ChildAt(index);
            if (!child)
            {
                continue;
            }
            if (measureChildren)
            {
                child->Measure(constraint);
            }
            const Size slot = ItemSlot(*child, innerSize);
            const bool empty = slot.width <= 0.0f || slot.height <= 0.0f;
            if (!empty && hasItem)
            {
                usedCross += gap;
            }
            if (arrangeChildren)
            {
                child->Arrange({bounds.x + m_padding.left + (horizontal || empty ? 0.0f : usedCross),
                                bounds.y + m_padding.top + (horizontal && !empty ? usedCross : 0.0f),
                                empty ? 0.0f : slot.width,
                                empty ? 0.0f : slot.height});
            }
            if (!empty)
            {
                usedFlow = LKT::Max(usedFlow, horizontal ? slot.width : slot.height);
                usedCross += horizontal ? slot.height : slot.width;
                hasItem = true;
            }
        }
        return horizontal ? Size{usedFlow, usedCross} : Size{usedCross, usedFlow};
    }

    Size WrapPanel::LayoutChildren(const Size& innerSize, bool measureChildren, bool arrangeChildren)
    {
        const bool horizontal = m_orientation == Orientation::Horizontal;
        const float flowLimit = horizontal ? innerSize.width : innerSize.height;
        const float flowGap = horizontal ? m_horizontalSpacing : m_verticalSpacing;
        const float crossGap = horizontal ? m_verticalSpacing : m_horizontalSpacing;
        if (measureChildren || !m_layoutReady || m_slotCount != ChildCount())
        {
            m_layoutReady = false;
            if (!ReserveSlots(ChildCount()))
            {
                return FallbackLayout(innerSize, measureChildren, arrangeChildren);
            }
            m_slotCount = ChildCount();
            const Size constraint = ChildConstraint(innerSize);
            float commonFlow = -1.0f;
            bool uniform = true;
            for (LKT::usize index = 0; index < m_slotCount; ++index)
            {
                m_slots[index] = {};
                UIElement* child = ChildAt(index);
                if (!child)
                {
                    continue;
                }
                if (measureChildren)
                {
                    child->Measure(constraint);
                }
                const Size slot = ItemSlot(*child, innerSize);
                if (slot.width <= 0.0f || slot.height <= 0.0f)
                {
                    continue;
                }
                const float flow = horizontal ? slot.width : slot.height;
                m_slots[index] = {0.0f, 0.0f, flow, horizontal ? slot.height : slot.width};
                if (commonFlow < 0.0f)
                {
                    commonFlow = flow;
                }
                else if (commonFlow != flow)
                {
                    uniform = false;
                }
            }
            if (commonFlow > 0.0f)
            {
                const bool packed = uniform ? PackUniform(flowLimit, flowGap, crossGap, commonFlow)
                                            : PackDense(flowLimit, flowGap, crossGap);
                if (!packed)
                {
                    return FallbackLayout(innerSize, false, arrangeChildren);
                }
            }
            float usedFlow = 0.0f;
            float usedCross = 0.0f;
            for (LKT::usize index = 0; index < m_slotCount; ++index)
            {
                const Rect& slot = m_slots[index];
                usedFlow = LKT::Max(usedFlow, slot.x + slot.width);
                usedCross = LKT::Max(usedCross, slot.y + slot.height);
            }
            m_packedSize = horizontal ? Size{usedFlow, usedCross} : Size{usedCross, usedFlow};
            m_layoutReady = true;
        }

        if (arrangeChildren)
        {
            const Rect bounds = Bounds();
            for (LKT::usize index = 0; index < m_slotCount; ++index)
            {
                UIElement* child = ChildAt(index);
                if (child)
                {
                    const Rect& slot = m_slots[index];
                    child->Arrange({bounds.x + m_padding.left + (horizontal ? slot.x : slot.y),
                                    bounds.y + m_padding.top + (horizontal ? slot.y : slot.x),
                                    horizontal ? slot.width : slot.height,
                                    horizontal ? slot.height : slot.width});
                }
            }
        }
        return m_packedSize;
    }

    Size WrapPanel::MeasureOverride(const Size& availableSize)
    {
        const Size available{Constraint(availableSize.width), Constraint(availableSize.height)};
        const Size inner = Deflate(available, m_padding);
        const Size desired = LayoutChildren(inner, true, false);
        m_measuredFlowSize = m_orientation == Orientation::Horizontal ? inner.width : inner.height;
        return {desired.width + m_padding.left + m_padding.right,
                desired.height + m_padding.top + m_padding.bottom};
    }

    void WrapPanel::ArrangeOverride(const Size& finalSize)
    {
        const Size available{Constraint(finalSize.width), Constraint(finalSize.height)};
        const Size inner = Deflate(available, m_padding);
        const float flowSize = m_orientation == Orientation::Horizontal ? inner.width : inner.height;
        // Scroll-only Arrange reuses cached local positions. A changed constraint
        // remeasures the children and repacks once; no recursive invalidation.
        const bool measureChildren = flowSize != m_measuredFlowSize || m_slotCount != ChildCount();
        LayoutChildren(inner, measureChildren, true);
        m_measuredFlowSize = flowSize;
    }
}
