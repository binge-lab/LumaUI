#include <LumaUI/UI/Grid.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaKit/Core/Utility.h>
#include <LumaUI/Graphics/RenderContext.h>

namespace
{
    void PushDefaultStar(LUI::GridLengthArray& values)
    {
        LUI::GridLength item{};
        item.value = 1.0f;
        item.unit = LUI::GridUnitType::Star;
        values.Add(item);
    }
}

namespace LUI
{
    bool GridLengthArray::Reserve(LKT::usize capacity)
    {
        if (capacity <= m_capacity)
            return true;
        GridLength* next = new GridLength[capacity];
        if (!next)
            return false;
        for (LKT::usize i = 0; i < m_count; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = capacity;
        return true;
    }

    bool GridLengthArray::Add(const GridLength& value)
    {
        if (m_count == m_capacity && !Reserve(m_capacity == 0 ? 4 : m_capacity * 2))
            return false;
        m_data[m_count++] = value;
        return true;
    }

    void GridLengthArray::Assign(const GridLengthArray& other)
    {
        m_count = 0;
        Reserve(other.m_count);
        for (LKT::usize i = 0; i < other.m_count; ++i)
            m_data[m_count++] = other.m_data[i];
    }

    bool Grid::ParseDefinitions(const LKT::String& text, GridLengthArray& definitions)
    {
        definitions.Clear();
        const LKT::StringArray parts = LKT::StringUtil::Split(text, L',');
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            const LKT::String token = LKT::StringUtil::Trim(parts[i]);
            if (token.IsEmpty())
                return false;

            GridLength item{};
            if (LKT::StringUtil::EqualsIgnoreCase(token, L"Auto"))
            {
                item.value = 1.0f;
                item.unit = GridUnitType::Auto;
                definitions.Add(item);
                continue;
            }

            if (token.Back() == L'*')
            {
                const LKT::String weightText = LKT::StringUtil::Trim(token.SubString(0, token.Length() - 1));
                float weight = 1.0f;
                if (!weightText.IsEmpty() && (!LKT::StringUtil::TryParseFloat(weightText, weight) || weight <= 0.0f))
                    return false;
                item.value = weight;
                item.unit = GridUnitType::Star;
                definitions.Add(item);
                continue;
            }

            float pixels = 0.0f;
            if (!LKT::StringUtil::TryParseFloat(token, pixels) || pixels < 0.0f)
                return false;
            item.value = pixels;
            item.unit = GridUnitType::Pixel;
            definitions.Add(item);
        }
        return !definitions.IsEmpty();
    }

    bool Grid::SetRowLength(int index, const GridLength& value)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_rows.Count()))
            return false;
        m_rows[static_cast<LKT::usize>(index)] = value;
        InvalidateLayout();
        return true;
    }

    bool Grid::SetColumnLength(int index, const GridLength& value)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_columns.Count()))
            return false;
        m_columns[static_cast<LKT::usize>(index)] = value;
        InvalidateLayout();
        return true;
    }

    GridLength Grid::RowLength(int index) const noexcept
    {
        return (index >= 0 && index < static_cast<int>(m_rows.Count())) ? m_rows[static_cast<LKT::usize>(index)]
                                                                        : GridLength{};
    }

    GridLength Grid::ColumnLength(int index) const noexcept
    {
        return (index >= 0 && index < static_cast<int>(m_columns.Count())) ? m_columns[static_cast<LKT::usize>(index)]
                                                                           : GridLength{};
    }

    float Grid::ActualRowSize(int index) const noexcept
    {
        return (index >= 0 && index < static_cast<int>(m_actualRows.Count()))
                   ? m_actualRows[static_cast<LKT::usize>(index)]
                   : 0.0f;
    }

    float Grid::ActualColumnSize(int index) const noexcept
    {
        return (index >= 0 && index < static_cast<int>(m_actualColumns.Count()))
                   ? m_actualColumns[static_cast<LKT::usize>(index)]
                   : 0.0f;
    }

    Size Grid::MeasureOverride(const Size& availableSize)
    {
        const Size inner = Deflate(availableSize, m_layoutPadding);
        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            if (child)
                child->Measure(inner);
        }

        LKT::FloatArray rowSizes = CalculateAxis(inner.height, true);
        LKT::FloatArray columnSizes = CalculateAxis(inner.width, false);
        SatisfySpanDesired(columnSizes, false);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            const int first = LKT::Clamp(child->GridColumn(), 0, static_cast<int>(columnSizes.Count()) - 1);
            const int end = LKT::Min(static_cast<int>(columnSizes.Count()), first + child->GridColumnSpan());
            float width = 0.0f;
            for (int c = first; c < end; ++c)
                width += columnSizes[static_cast<LKT::usize>(c)];
            child->Measure({width, inner.height});
        }
        rowSizes = CalculateAxis(inner.height, true);
        SatisfySpanDesired(rowSizes, true);
        float width = 0.0f;
        float height = 0.0f;
        for (LKT::usize i = 0; i < columnSizes.Count(); ++i)
            width += columnSizes[i];
        for (LKT::usize i = 0; i < rowSizes.Count(); ++i)
            height += rowSizes[i];
        return {width + m_layoutPadding.left + m_layoutPadding.right,
                height + m_layoutPadding.top + m_layoutPadding.bottom};
    }

    void Grid::ArrangeOverride(const Size& finalSize)
    {
        const Size inner = Deflate(finalSize, m_layoutPadding);
        LKT::FloatArray rowSizes = CalculateAxis(inner.height, true);
        LKT::FloatArray columnSizes = CalculateAxis(inner.width, false);
        SatisfySpanDesired(rowSizes, true);
        SatisfySpanDesired(columnSizes, false);
        m_actualRows = rowSizes;
        m_actualColumns = columnSizes;
        Rect bounds = Bounds();
        bounds.x += m_layoutPadding.left;
        bounds.y += m_layoutPadding.top;

        LKT::FloatArray rowOffsets(rowSizes.Count() + 1);
        LKT::FloatArray columnOffsets(columnSizes.Count() + 1);
        rowOffsets[0] = 0.0f;
        columnOffsets[0] = 0.0f;
        for (LKT::usize i = 0; i < rowSizes.Count(); ++i)
            rowOffsets[i + 1] = rowOffsets[i] + rowSizes[i];
        for (LKT::usize i = 0; i < columnSizes.Count(); ++i)
            columnOffsets[i + 1] = columnOffsets[i] + columnSizes[i];

        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            if (!child)
                continue;
            const int maxRow = static_cast<int>(rowSizes.Count()) - 1;
            const int maxColumn = static_cast<int>(columnSizes.Count()) - 1;
            const int row = LKT::Clamp(child->GridRow(), 0, maxRow);
            const int column = LKT::Clamp(child->GridColumn(), 0, maxColumn);
            const int rowEnd = LKT::Min(static_cast<int>(rowSizes.Count()), row + child->GridRowSpan());
            const int columnEnd = LKT::Min(static_cast<int>(columnSizes.Count()), column + child->GridColumnSpan());

            child->Arrange(
                {bounds.x + columnOffsets[static_cast<LKT::usize>(column)],
                 bounds.y + rowOffsets[static_cast<LKT::usize>(row)],
                 columnOffsets[static_cast<LKT::usize>(columnEnd)] - columnOffsets[static_cast<LKT::usize>(column)],
                 rowOffsets[static_cast<LKT::usize>(rowEnd)] - rowOffsets[static_cast<LKT::usize>(row)]});
        }
    }

    LKT::FloatArray Grid::CalculateAxis(float total, bool rows) const
    {
        GridLengthArray fallback;
        const GridLengthArray* definitions = rows ? &m_rows : &m_columns;
        if (definitions->IsEmpty())
        {
            PushDefaultStar(fallback);
            definitions = &fallback;
        }

        LKT::FloatArray sizes(definitions->Count());
        float fixed = 0.0f;
        float starWeight = 0.0f;

        for (LKT::usize i = 0; i < definitions->Count(); ++i)
        {
            const GridLength& definition = (*definitions)[i];
            if (definition.unit == GridUnitType::Pixel)
            {
                sizes[i] = definition.value;
                fixed += sizes[i];
            }
            else if (definition.unit == GridUnitType::Star)
            {
                starWeight += definition.value;
            }
        }

        for (LKT::usize childIndex = 0; childIndex < Children().Count(); ++childIndex)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(childIndex));
            if (!child)
                continue;
            const int index = rows ? child->GridRow() : child->GridColumn();
            const int span = rows ? child->GridRowSpan() : child->GridColumnSpan();
            if (span != 1 || index < 0 || index >= static_cast<int>(definitions->Count()))
                continue;
            if ((*definitions)[static_cast<LKT::usize>(index)].unit != GridUnitType::Auto)
                continue;

            const float desired = rows ? child->DesiredSize().height : child->DesiredSize().width;
            sizes[static_cast<LKT::usize>(index)] = LKT::Max(sizes[static_cast<LKT::usize>(index)], desired);
        }

        for (LKT::usize i = 0; i < definitions->Count(); ++i)
            if ((*definitions)[i].unit == GridUnitType::Auto)
                fixed += sizes[i];

        const float remaining = LKT::Max(0.0f, total - fixed);
        if (starWeight > 0.0f)
        {
            for (LKT::usize i = 0; i < definitions->Count(); ++i)
                if ((*definitions)[i].unit == GridUnitType::Star)
                    sizes[i] = remaining * (*definitions)[i].value / starWeight;
        }
        return sizes;
    }

    void Grid::SatisfySpanDesired(LKT::FloatArray& sizes, bool rows) const
    {
        const GridLengthArray& defs = rows ? m_rows : m_columns;
        if (defs.IsEmpty())
            return;
        for (LKT::usize childIndex = 0; childIndex < Children().Count(); ++childIndex)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(childIndex));
            if (!child)
                continue;
            const int start = rows ? child->GridRow() : child->GridColumn();
            const int span = rows ? child->GridRowSpan() : child->GridColumnSpan();
            if (span <= 1 || start < 0 || start >= static_cast<int>(sizes.Count()))
                continue;
            const int end = LKT::Min(static_cast<int>(sizes.Count()), start + span);
            float current = 0.0f;
            int flexible = 0;
            for (int i = start; i < end; ++i)
            {
                current += sizes[static_cast<LKT::usize>(i)];
                const GridUnitType unit = defs[static_cast<LKT::usize>(i)].unit;
                if (unit != GridUnitType::Pixel)
                    ++flexible;
            }
            const float desired = rows ? child->DesiredSize().height : child->DesiredSize().width;
            const float deficit = desired - current;
            if (deficit <= 0.5f)
                continue;
            if (flexible == 0)
                flexible = end - start;
            const float each = deficit / static_cast<float>(LKT::Max(1, flexible));
            for (int i = start; i < end; ++i)
            {
                if (defs[static_cast<LKT::usize>(i)].unit != GridUnitType::Pixel || flexible == end - start)
                    sizes[static_cast<LKT::usize>(i)] += each;
            }
        }
    }

}
