#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/StackPanel.h> // Shared Orientation enum.
#include <LumaKit/Collections/FloatArray.h>

namespace LUI
{
    // A retained, dense layout. Equal flow extents use shortest-column masonry;
    // mixed extents fill the earliest free rectangle that can fit the next item.
    // Child collection / focus order stays unchanged; visual rows need not follow it.
    class WrapPanel final : public Panel
    {
    public:
        WrapPanel() = default;
        ~WrapPanel() override;
        WrapPanel(const WrapPanel&) = delete;
        WrapPanel& operator=(const WrapPanel&) = delete;

        void SetOrientation(Orientation value) noexcept;
        Orientation GetOrientation() const noexcept
        {
            return m_orientation;
        }

        void SetPadding(const Thickness& value) noexcept;
        const Thickness& Padding() const noexcept
        {
            return m_padding;
        }

        void SetHorizontalSpacing(float value) noexcept;
        float HorizontalSpacing() const noexcept
        {
            return m_horizontalSpacing;
        }

        void SetVerticalSpacing(float value) noexcept;
        float VerticalSpacing() const noexcept
        {
            return m_verticalSpacing;
        }

        // Optional uniform allocation, INCLUDING each child's Margin. A negative
        // value selects Auto. Child Width/Height and Alignment still apply inside
        // the slot; children are never rewritten or recreated by this container.
        void SetItemWidth(float value) noexcept;
        float ItemWidth() const noexcept
        {
            return m_itemWidth;
        }

        void SetItemHeight(float value) noexcept;
        float ItemHeight() const noexcept
        {
            return m_itemHeight;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;

    private:
        // Coordinates below are normalized: x/width is the constrained flow axis,
        // y/height is the growing axis. Vertical mode transposes them at Arrange.
        struct PackingSpace
        {
            double left = 0.0;
            double top = 0.0;
            double right = 0.0;
            double bottom = 0.0;
        };

        Size LayoutChildren(const Size& innerSize, bool measureChildren, bool arrangeChildren);
        Size FallbackLayout(const Size& innerSize, bool measureChildren, bool arrangeChildren);
        Size ChildConstraint(const Size& innerSize) const noexcept;
        bool ReserveSlots(LKT::usize count);
        bool ReserveSpaces(LKT::usize count);
        bool PackUniform(float flowLimit, float flowGap, float crossGap, float itemFlow);
        bool PackDense(float flowLimit, float flowGap, float crossGap);
        bool SplitSpaces(const PackingSpace& occupied);
        void AppendSpace(const PackingSpace& space) noexcept;
        void RemoveSpace(LKT::usize index) noexcept;
        void PruneSpaces() noexcept;
        Size ItemSlot(const UIElement& child, const Size& innerSize) const noexcept;
        void LayoutPropertyChanged();

        Thickness m_padding{};
        Orientation m_orientation = Orientation::Horizontal;
        float m_horizontalSpacing = 0.0f;
        float m_verticalSpacing = 0.0f;
        float m_itemWidth = -1.0f;
        float m_itemHeight = -1.0f;
        float m_measuredFlowSize = -1.0f;
        Rect* m_slots = nullptr;
        LKT::usize m_slotCapacity = 0;
        LKT::usize m_slotCount = 0;
        PackingSpace* m_spaces = nullptr;
        LKT::usize m_spaceCapacity = 0;
        LKT::usize m_spaceCount = 0;
        LKT::FloatArray m_columnEnds;
        Size m_packedSize{};
        bool m_layoutReady = false;
    };
}
