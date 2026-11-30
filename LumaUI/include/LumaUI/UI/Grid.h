#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaKit/Collections/FloatArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    enum class GridUnitType
    {
        Pixel,
        Auto,
        Star
    };

    struct GridLength
    {
        float value = 1.0f;
        GridUnitType unit = GridUnitType::Star;
    };

    class GridLengthArray final
    {
    public:
        GridLengthArray() noexcept = default;

        GridLengthArray(const GridLengthArray& other)
        {
            Assign(other);
        }

        ~GridLengthArray()
        {
            delete[] m_data;
        }

        GridLengthArray& operator=(const GridLengthArray& other)
        {
            if (this != &other)
                Assign(other);
            return *this;
        }

        LKT::usize Count() const noexcept
        {
            return m_count;
        }

        bool IsEmpty() const noexcept
        {
            return m_count == 0;
        }

        GridLength& operator[](LKT::usize index) noexcept
        {
            return m_data[index];
        }

        const GridLength& operator[](LKT::usize index) const noexcept
        {
            return m_data[index];
        }

        void Clear() noexcept
        {
            m_count = 0;
        }

        bool Add(const GridLength& value);
        bool Reserve(LKT::usize capacity);

    private:
        void Assign(const GridLengthArray& other);
        GridLength* m_data = nullptr;
        LKT::usize m_count = 0;
        LKT::usize m_capacity = 0;
    };

    class Grid : public Panel
    {
    public:
        void SetPadding(const Thickness& value) noexcept
        {
            if (!CheckAccess())
                return;
            m_layoutPadding = value;
            InvalidateLayout();
            InvalidateVisual();
        }

        const Thickness& Padding() const noexcept
        {
            return m_layoutPadding;
        }

        void SetRows(const GridLengthArray& rows)
        {
            if (CheckAccess())
                m_rows = rows;
        }

        void SetColumns(const GridLengthArray& columns)
        {
            if (CheckAccess())
                m_columns = columns;
        }

        const GridLengthArray& Rows() const noexcept
        {
            return m_rows;
        }

        const GridLengthArray& Columns() const noexcept
        {
            return m_columns;
        }

        static bool ParseDefinitions(const LKT::String& text, GridLengthArray& definitions);
        bool SetRowLength(int index, const GridLength& value);
        bool SetColumnLength(int index, const GridLength& value);
        GridLength RowLength(int index) const noexcept;
        GridLength ColumnLength(int index) const noexcept;
        float ActualRowSize(int index) const noexcept;
        float ActualColumnSize(int index) const noexcept;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;

    private:
        Thickness m_layoutPadding{};
        LKT::FloatArray CalculateAxis(float total, bool rows) const;
        void SatisfySpanDesired(LKT::FloatArray& sizes, bool rows) const;

        GridLengthArray m_rows;
        GridLengthArray m_columns;
        mutable LKT::FloatArray m_actualRows;
        mutable LKT::FloatArray m_actualColumns;
    };

}
