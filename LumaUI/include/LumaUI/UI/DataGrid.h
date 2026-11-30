#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class DataGrid;

    // DataGrid does not own an IDataGridSource unless SetDataSource(..., true) is used.
    // Implementations can expose millions of rows without materializing them as UI objects.
    class IDataGridSource
    {
    public:
        virtual ~IDataGridSource() = default;
        virtual int RowCount() const noexcept = 0;
        virtual bool GetCellText(int row, int column, LKT::String& text) const = 0;
    };

    class DataGridColumn final
    {
    public:
        DataGridColumn(const LKT::String& header, float width)
            : m_header(header), m_width(width < 24.0f ? 24.0f : width)
        {
        }

        const LKT::String& Header() const noexcept
        {
            return m_header;
        }

        float Width() const noexcept
        {
            return m_width;
        }

        void SetWidth(float value) noexcept
        {
            m_width = value < 24.0f ? 24.0f : value;
        }

    private:
        LKT::String m_header;
        float m_width = 120.0f;
    };

    // A reusable visual row container. DataGrid keeps only enough instances for the viewport.
    class DataGridRow final : public FrameworkElement
    {
    public:
        explicit DataGridRow(DataGrid* owner) noexcept : m_owner(owner)
        {
        }

        void BindDataIndex(int value) noexcept
        {
            m_dataIndex = value;
        }

        int DataIndex() const noexcept
        {
            return m_dataIndex;
        }

    protected:
        void OnRender(RenderContext& context) override;

    private:
        DataGrid* m_owner = nullptr;
        int m_dataIndex = -1;
    };

    class DataGrid final : public Control
    {
    public:
        void OnMouseCaptureLost() override;
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*SelectionChangedHandler)(DataGrid& sender, int oldIndex, int newIndex, void* context);
        typedef void (*RowEventHandler)(DataGrid& sender, int rowIndex, void* context);
        typedef void (*ColumnHeaderClickHandler)(DataGrid& sender, int columnIndex, void* context);
        typedef void (*ColumnWidthChangedHandler)(
            DataGrid& sender, int columnIndex, float oldWidth, float newWidth, void* context);

        DataGrid();
        ~DataGrid() override;

        void AddColumn(const LKT::String& header, float width = 120.0f);

        void AddColumn(const wchar_t* header, float width = 120.0f)
        {
            AddColumn(LKT::String(header), width);
        }

        void ClearColumns();

        LKT::usize ColumnCount() const noexcept
        {
            return m_columns.Count();
        }

        const DataGridColumn* ColumnAt(LKT::usize index) const noexcept;
        bool SetColumnWidth(int columnIndex, float width);
        float ColumnWidth(int columnIndex) const noexcept;

        void SetColumnResizable(bool value) noexcept
        {
            if (CheckAccess())
                m_columnResizable = value;
        }

        bool ColumnResizable() const noexcept
        {
            return m_columnResizable;
        }

        void SetDataSource(IDataGridSource* source, bool takeOwnership = false);
        // Call on the UI thread after mutating the attached source. Indices are
        // source row indices; re-sorting the source is the application's concern.
        void RefreshDataSource();
        bool GetCellText(int row, int column, LKT::String& text) const;

        IDataGridSource* DataSource() const noexcept
        {
            return m_source;
        }

        int RowCount() const noexcept
        {
            const int count = m_source ? m_source->RowCount() : 0;
            return count > 0 ? count : 0;
        }

        void SetRowHeight(float value) noexcept;
        void SetHeaderHeight(float value) noexcept;
        void SetFontSize(float value) noexcept;

        void SetGridLinesVisible(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_gridLines = value;
                InvalidateVisual();
            }
        }

        void SetAlternatingRows(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_alternatingRows = value;
                InvalidateVisual();
            }
        }

        void SetSelectedIndex(int value);

        int SelectedIndex() const noexcept
        {
            return m_selectedIndex;
        }

        float RowHeight() const noexcept
        {
            return m_rowHeight;
        }

        float HeaderHeight() const noexcept
        {
            return m_headerHeight;
        }

        float FontSize() const noexcept
        {
            return m_fontSize;
        }

        float VerticalOffset() const noexcept
        {
            return m_vertical.Offset();
        }

        float HorizontalOffset() const noexcept
        {
            return m_horizontal.Offset();
        }

        LKT::usize RealizedRowCount() const noexcept
        {
            return m_rows.Count();
        }

        int FirstRealizedDataIndex() const noexcept
        {
            return m_firstRealized;
        }

        float SelectionIndicatorY() const noexcept
        {
            return m_selectionIndicatorY;
        }

        void SetSelectionIndicatorY(float value) noexcept
        {
            m_selectionIndicatorY = value;
            InvalidateVisual();
        }

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_selectionChanged = handler;
                m_selectionContext = context;
            }
        }

        void SetRowClickHandler(RowEventHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_rowClick = handler;
                m_rowClickContext = context;
            }
        }

        void SetRowDoubleClickHandler(RowEventHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_rowDoubleClick = handler;
                m_rowDoubleClickContext = context;
            }
        }

        void SetColumnHeaderClickHandler(ColumnHeaderClickHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_headerClick = handler;
                m_headerClickContext = context;
            }
        }

        void SetColumnWidthChangedHandler(ColumnWidthChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_columnWidthChanged = handler;
                m_columnWidthContext = context;
            }
        }

        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void AttachToWindow(Window* window) override;

        void RenderVirtualRow(DataGridRow& row, RenderContext& context);

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void UpdateMetrics();
        void SyncOverlay() noexcept;
        void EnsureRealizedRows();
        void RebindRows();
        void ClearRealizedRows();
        float TotalColumnWidth() const noexcept;
        int RowAtPoint(Point point) const noexcept;
        int HeaderColumnAtPoint(Point point) const noexcept;
        int HeaderSeparatorAtPoint(Point point) const noexcept;
        void EnsureSelectionVisible();
        void UpdateHeaderCursor(Point point) noexcept;
        DataGridColumn* MutableColumnAt(int index) const noexcept;

        LKT::PointerArray m_columns;
        LKT::PointerArray m_rows;
        IDataGridSource* m_source = nullptr;
        bool m_ownsSource = false;
        ScrollState m_horizontal;
        ScrollState m_vertical;
        OverlayScrollBars m_overlay;
        float m_rowHeight = 30.0f;
        float m_headerHeight = 34.0f;
        float m_fontSize = 13.0f;
        int m_selectedIndex = -1;
        int m_firstRealized = 0;
        bool m_gridLines = true;
        bool m_alternatingRows = true;
        bool m_columnResizable = true;
        int m_hoverHeader = -1;
        int m_pressedHeader = -1;
        int m_pressedRow = -1;
        int m_hoverRow = -1;
        float m_selectionIndicatorY = 0.0f;
        bool m_selectionIndicatorValid = false;
        int m_resizingColumn = -1;
        float m_resizeStartX = 0.0f;
        float m_resizeStartWidth = 0.0f;
        SelectionChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
        RowEventHandler m_rowClick = nullptr;
        void* m_rowClickContext = nullptr;
        RowEventHandler m_rowDoubleClick = nullptr;
        void* m_rowDoubleClickContext = nullptr;
        ColumnHeaderClickHandler m_headerClick = nullptr;
        void* m_headerClickContext = nullptr;
        ColumnWidthChangedHandler m_columnWidthChanged = nullptr;
        void* m_columnWidthContext = nullptr;
    };
}
