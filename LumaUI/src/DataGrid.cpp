#include <LumaUI/UI/DataGrid.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>

namespace LUI
{
    void DataGridRow::OnRender(RenderContext& context)
    {
        if (m_owner && m_dataIndex >= 0)
            m_owner->RenderVirtualRow(*this, context);
    }

    DataGrid::DataGrid()
    {
        SetFocusable(true);
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        m_overlay.SetStates(&m_horizontal, &m_vertical);
    }

    DataGrid::~DataGrid()
    {
        ClearRealizedRows();
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
            delete static_cast<DataGridColumn*>(m_columns.At(i));
        m_columns.Clear();
        if (m_ownsSource)
            delete m_source;
        m_source = nullptr;
    }

    void DataGrid::AddColumn(const LKT::String& header, float width)
    {
        if (!CheckAccess())
            return;
        DataGridColumn* column = new DataGridColumn(header, width);
        if (!column || !m_columns.Add(column))
        {
            delete column;
            return;
        }
        InvalidateLayout();
    }

    void DataGrid::ClearColumns()
    {
        if (!CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
            delete static_cast<DataGridColumn*>(m_columns.At(i));
        m_columns.Clear();
        InvalidateLayout();
    }

    const DataGridColumn* DataGrid::ColumnAt(LKT::usize index) const noexcept
    {
        return static_cast<const DataGridColumn*>(m_columns.At(index));
    }

    DataGridColumn* DataGrid::MutableColumnAt(int index) const noexcept
    {
        if (index < 0 || static_cast<LKT::usize>(index) >= m_columns.Count())
            return nullptr;
        return static_cast<DataGridColumn*>(m_columns.At(static_cast<LKT::usize>(index)));
    }

    bool DataGrid::SetColumnWidth(int columnIndex, float width)
    {
        if (!CheckAccess())
            return false;
        DataGridColumn* column = MutableColumnAt(columnIndex);
        if (!column)
            return false;
        column->SetWidth(width);
        UpdateMetrics();
        SyncOverlay();
        RebindRows();
        InvalidateVisual();
        return true;
    }

    float DataGrid::ColumnWidth(int columnIndex) const noexcept
    {
        if (columnIndex < 0 || static_cast<LKT::usize>(columnIndex) >= m_columns.Count())
            return 0.0f;
        const DataGridColumn* column = ColumnAt(static_cast<LKT::usize>(columnIndex));
        return column ? column->Width() : 0.0f;
    }

    void DataGrid::SetDataSource(IDataGridSource* source, bool takeOwnership)
    {
        if (!CheckAccess())
        {
            if (takeOwnership)
                delete source;
            return;
        }
        if (m_ownsSource && m_source != source)
            delete m_source;
        m_source = source;
        m_ownsSource = takeOwnership;
        SetSelectedIndex(-1);
        m_vertical.SetOffset(0.0f);
        UpdateMetrics();
        EnsureRealizedRows();
        RebindRows();
        InvalidateVisual();
    }

    bool DataGrid::GetCellText(int row, int column, LKT::String& text) const
    {
        text.Clear();
        if (!CheckAccess() || !m_source || row < 0 || row >= RowCount() || column < 0 ||
            static_cast<LKT::usize>(column) >= ColumnCount())
            return false;
        if (m_source->GetCellText(row, column, text))
            return true;
        text.Clear();
        return false;
    }

    void DataGrid::RefreshDataSource()
    {
        if (!CheckAccess())
            return;
        // A removed row clears selection, rather than silently selecting another record.
        if (m_selectedIndex >= RowCount())
            SetSelectedIndex(-1);
        UpdateMetrics();
        EnsureRealizedRows();
        RebindRows();
        SyncOverlay();
        NotifyPropertyChanged(L"RowCount");
        InvalidateVisual();
    }

    void DataGrid::SetRowHeight(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_rowHeight = value < 18.0f ? 18.0f : value;
        InvalidateLayout();
    }

    void DataGrid::SetHeaderHeight(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_headerHeight = value < 20.0f ? 20.0f : value;
        InvalidateLayout();
    }

    void DataGrid::SetFontSize(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_fontSize = value < 8.0f ? 8.0f : value;
        InvalidateVisual();
    }

    void DataGrid::SetSelectedIndex(int value)
    {
        if (!CheckAccess())
            return;
        const int count = RowCount();
        if (count <= 0)
            value = -1;
        else
            value = LKT::Clamp(value, -1, count - 1);
        if (value == m_selectedIndex)
            return;
        const int old = m_selectedIndex;
        m_selectedIndex = value;
        EnsureSelectionVisible();
        if (m_selectedIndex >= 0)
        {
            const float target = static_cast<float>(m_selectedIndex) * m_rowHeight;
            if (!m_selectionIndicatorValid || old < 0 || !OwningWindow())
            {
                m_selectionIndicatorY = target;
                m_selectionIndicatorValid = true;
            }
            else
            {
                OwningWindow()->Animations().Begin(
                    this, L"SelectionIndicatorY", m_selectionIndicatorY, target, 180, EasingMode::EaseOut, false);
            }
        }
        else
            m_selectionIndicatorValid = false;
        NotifyPropertyChanged(L"SelectedIndex");
        if (m_selectionChanged)
            m_selectionChanged(*this, old, value, m_selectionContext);
        InvalidateVisual();
    }

    float DataGrid::TotalColumnWidth() const noexcept
    {
        float width = 0.0f;
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
        {
            const DataGridColumn* column = static_cast<const DataGridColumn*>(m_columns.At(i));
            if (column)
                width += column->Width();
        }
        return width;
    }

    void DataGrid::UpdateMetrics()
    {
        const float viewportHeight = LKT::Max(0.0f, Bounds().height - m_headerHeight);
        const float extentHeight = static_cast<float>(LKT::Max(0, RowCount())) * m_rowHeight;
        m_vertical.SetMetrics(viewportHeight, extentHeight);
        m_horizontal.SetMetrics(Bounds().width, TotalColumnWidth());
    }

    void DataGrid::SyncOverlay() noexcept
    {
        Rect area = Bounds();
        area.y += m_headerHeight;
        area.height = LKT::Max(0.0f, area.height - m_headerHeight);
        m_overlay.SetBounds(area);
    }

    void DataGrid::ClearRealizedRows()
    {
        for (LKT::usize i = 0; i < m_rows.Count(); ++i)
            delete static_cast<DataGridRow*>(m_rows.At(i));
        m_rows.Clear();
    }

    void DataGrid::EnsureRealizedRows()
    {
        const float viewport = LKT::Max(0.0f, Bounds().height - m_headerHeight);
        int required = static_cast<int>(viewport / m_rowHeight) + 3;
        if (required < 1)
            required = 1;
        const int rows = RowCount();
        if (required > rows && rows > 0)
            required = rows;
        if (rows <= 0)
            required = 0;

        while (static_cast<int>(m_rows.Count()) < required)
        {
            DataGridRow* row = new DataGridRow(this);
            if (!row || !m_rows.Add(row))
            {
                delete row;
                break;
            }
            row->SetParent(this);
            if (OwningWindow())
                row->AttachToWindow(OwningWindow());
        }
        while (static_cast<int>(m_rows.Count()) > required)
        {
            const LKT::usize index = m_rows.Count() - 1;
            delete static_cast<DataGridRow*>(m_rows.At(index));
            m_rows.RemoveAt(index);
        }
    }

    void DataGrid::RebindRows()
    {
        if (m_rowHeight <= 0.0f)
            return;
        m_firstRealized = static_cast<int>(m_vertical.Offset() / m_rowHeight);
        const float fractional = m_vertical.Offset() - static_cast<float>(m_firstRealized) * m_rowHeight;
        for (LKT::usize slot = 0; slot < m_rows.Count(); ++slot)
        {
            DataGridRow* row = static_cast<DataGridRow*>(m_rows.At(slot));
            if (!row)
                continue;
            const int dataIndex = m_firstRealized + static_cast<int>(slot);
            row->BindDataIndex(dataIndex < RowCount() ? dataIndex : -1);
            row->Arrange({Bounds().x,
                          Bounds().y + m_headerHeight + static_cast<float>(slot) * m_rowHeight - fractional,
                          Bounds().width,
                          m_rowHeight});
        }
    }

    void DataGrid::EnsureSelectionVisible()
    {
        if (m_selectedIndex < 0)
            return;
        UpdateMetrics();
        const float top = static_cast<float>(m_selectedIndex) * m_rowHeight;
        const float bottom = top + m_rowHeight;
        if (top < m_vertical.Offset())
            m_vertical.SetOffset(top);
        else if (bottom > m_vertical.Offset() + m_vertical.Viewport())
            m_vertical.SetOffset(bottom - m_vertical.Viewport());
        RebindRows();
    }

    int DataGrid::RowAtPoint(Point point) const noexcept
    {
        if (point.y < Bounds().y + m_headerHeight || point.y >= Bounds().y + Bounds().height)
            return -1;
        const float local = point.y - Bounds().y - m_headerHeight + m_vertical.Offset();
        const int row = static_cast<int>(local / m_rowHeight);
        return row >= 0 && row < RowCount() ? row : -1;
    }

    int DataGrid::HeaderColumnAtPoint(Point point) const noexcept
    {
        if (point.y < Bounds().y || point.y >= Bounds().y + m_headerHeight || point.x < Bounds().x ||
            point.x >= Bounds().x + Bounds().width)
            return -1;

        float x = Bounds().x - m_horizontal.Offset();
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
        {
            const DataGridColumn* column = static_cast<const DataGridColumn*>(m_columns.At(i));
            if (!column)
                continue;
            const float right = x + column->Width();
            if (point.x >= x && point.x < right)
                return static_cast<int>(i);
            x = right;
        }
        return -1;
    }

    int DataGrid::HeaderSeparatorAtPoint(Point point) const noexcept
    {
        if (!m_columnResizable || point.y < Bounds().y || point.y >= Bounds().y + m_headerHeight ||
            point.x < Bounds().x || point.x >= Bounds().x + Bounds().width)
            return -1;

        float x = Bounds().x - m_horizontal.Offset();
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
        {
            const DataGridColumn* column = static_cast<const DataGridColumn*>(m_columns.At(i));
            if (!column)
                continue;
            x += column->Width();
            float delta = point.x - x;
            if (delta < 0.0f)
                delta = -delta;
            if (delta <= 5.0f)
                return static_cast<int>(i);
        }
        return -1;
    }

    void DataGrid::UpdateHeaderCursor(Point point) noexcept
    {
        (void)point; // Window resolves QueryCursor after input dispatch.
    }

    void DataGrid::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        if (!value && m_resizingColumn < 0)
        {
            m_hoverHeader = -1;
            m_hoverRow = -1;
        }
        InvalidateVisual();
    }

    void DataGrid::OnMouseMove(MouseEventArgs& args)
    {
        if (m_resizingColumn >= 0)
        {
            DataGridColumn* column = MutableColumnAt(m_resizingColumn);
            if (column)
            {
                column->SetWidth(m_resizeStartWidth + (args.position.x - m_resizeStartX));
                UpdateMetrics();
                SyncOverlay();
                RebindRows();
                InvalidateVisual();
            }
            UpdateHeaderCursor(args.position);
            args.handled = true;
            return;
        }

        if (m_overlay.OnMouseMove(args.position))
        {
            RebindRows();
            InvalidateVisual();
            args.handled = true;
            return;
        }

        const int hover = HeaderColumnAtPoint(args.position);
        const int hoverRow = hover >= 0 ? -1 : RowAtPoint(args.position);
        if (hover != m_hoverHeader || hoverRow != m_hoverRow)
        {
            m_hoverHeader = hover;
            m_hoverRow = hoverRow;
            InvalidateVisual();
        }
        UpdateHeaderCursor(args.position);
    }

    void DataGrid::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        UpdateMetrics();
        SyncOverlay();
        if (m_overlay.OnMouseDown(args.position))
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }

        const int separator = HeaderSeparatorAtPoint(args.position);
        if (separator >= 0)
        {
            DataGridColumn* column = MutableColumnAt(separator);
            if (column)
            {
                m_resizingColumn = separator;
                m_resizeStartX = args.position.x;
                m_resizeStartWidth = column->Width();
                m_pressedHeader = -1;
                m_pressedRow = -1;
                UpdateHeaderCursor(args.position);
                InvalidateVisual();
            }
            args.handled = true;
            return;
        }

        const int header = HeaderColumnAtPoint(args.position);
        if (header >= 0)
        {
            m_pressedHeader = header;
            m_pressedRow = -1;
            InvalidateVisual();
            args.handled = true;
            return;
        }

        const int row = RowAtPoint(args.position);
        m_pressedRow = row;
        m_pressedHeader = -1;
        if (row >= 0)
            SetSelectedIndex(row);
        args.handled = true;
    }

    void DataGrid::OnMouseUp(MouseEventArgs& args)
    {
        if (m_resizingColumn >= 0)
        {
            const int columnIndex = m_resizingColumn;
            DataGridColumn* column = MutableColumnAt(columnIndex);
            const float oldWidth = m_resizeStartWidth;
            const float newWidth = column ? column->Width() : oldWidth;
            m_resizingColumn = -1;
            UpdateHeaderCursor(args.position);
            if (m_columnWidthChanged && oldWidth != newWidth)
                m_columnWidthChanged(*this, columnIndex, oldWidth, newWidth, m_columnWidthContext);
            InvalidateVisual();
            args.handled = true;
            return;
        }

        if (m_overlay.OnMouseUp())
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }

        if (m_pressedHeader >= 0)
        {
            const int pressed = m_pressedHeader;
            m_pressedHeader = -1;
            if (HeaderColumnAtPoint(args.position) == pressed && m_headerClick)
                m_headerClick(*this, pressed, m_headerClickContext);
            InvalidateVisual();
            args.handled = true;
            return;
        }

        if (m_pressedRow >= 0)
        {
            const int pressed = m_pressedRow;
            m_pressedRow = -1;
            if (RowAtPoint(args.position) == pressed && m_rowClick)
                m_rowClick(*this, pressed, m_rowClickContext);
            args.handled = true;
            return;
        }
    }

    void DataGrid::OnMouseDoubleClick(MouseEventArgs& args)
    {
        const int row = RowAtPoint(args.position);
        if (row >= 0)
        {
            SetSelectedIndex(row);
            if (m_rowDoubleClick)
                m_rowDoubleClick(*this, row, m_rowDoubleClickContext);
            args.handled = true;
        }
    }

    void DataGrid::OnMouseWheel(MouseWheelEventArgs& args)
    {
        UpdateMetrics();
        const float wheel = static_cast<float>(args.delta) / 120.0f;
        if (m_vertical.ScrollBy(-wheel * m_rowHeight * 3.0f))
        {
            RebindRows();
            InvalidateVisual();
        }
        m_overlay.SetPointerWithin(true);
        args.handled = true;
    }

    void DataGrid::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_UP)
        {
            SetSelectedIndex(m_selectedIndex <= 0 ? 0 : m_selectedIndex - 1);
            args.handled = true;
        }
        else if (args.virtualKey == VK_DOWN)
        {
            SetSelectedIndex(m_selectedIndex < 0 ? 0 : m_selectedIndex + 1);
            args.handled = true;
        }
        else if (args.virtualKey == VK_HOME)
        {
            SetSelectedIndex(0);
            args.handled = true;
        }
        else if (args.virtualKey == VK_END)
        {
            SetSelectedIndex(RowCount() - 1);
            args.handled = true;
        }
    }

    void DataGrid::AttachToWindow(Window* window)
    {
        Control::AttachToWindow(window);
        for (LKT::usize i = 0; i < m_rows.Count(); ++i)
        {
            DataGridRow* row = static_cast<DataGridRow*>(m_rows.At(i));
            if (row)
                row->AttachToWindow(window);
        }
    }

    Size DataGrid::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width, LKT::Max(420.0f, TotalColumnWidth())),
                LKT::Min(availableSize.height, 360.0f)};
    }

    void DataGrid::ArrangeOverride(const Size&)
    {
        UpdateMetrics();
        SyncOverlay();
        EnsureRealizedRows();
        RebindRows();
    }

    void DataGrid::RenderVirtualRow(DataGridRow& row, RenderContext& context)
    {
        const int dataIndex = row.DataIndex();
        if (dataIndex < 0 || !m_source)
            return;
        const Rect bounds = row.Bounds();
        float x = bounds.x - m_horizontal.Offset();
        LKT::String text;
        for (LKT::usize col = 0; col < m_columns.Count(); ++col)
        {
            const DataGridColumn* column = static_cast<const DataGridColumn*>(m_columns.At(col));
            if (!column)
                continue;
            Rect cell{x, bounds.y, column->Width(), bounds.height};
            if (cell.x + cell.width >= Bounds().x && cell.x <= Bounds().x + Bounds().width)
            {
                text.Clear();
                if (m_source->GetCellText(dataIndex, static_cast<int>(col), text))
                {
                    Rect textRect = cell;
                    textRect.x += 8.0f;
                    textRect.width = LKT::Max(0.0f, textRect.width - 16.0f);
                    context.DrawText(text,
                                     textRect,
                                     m_fontSize,
                                     EffectiveForeground(),
                                     DWRITE_TEXT_ALIGNMENT_LEADING,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                }
                if (m_gridLines)
                    context.DrawLine({cell.x + cell.width, cell.y},
                                     {cell.x + cell.width, cell.y + cell.height},
                                     ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105)),
                                     1.0f);
            }
            x += column->Width();
        }
        if (m_gridLines)
            context.DrawLine({Bounds().x, bounds.y + bounds.height},
                             {Bounds().x + Bounds().width, bounds.y + bounds.height},
                             ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105)),
                             1.0f);
    }

    void DataGrid::OnRender(RenderContext& context)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color surfaceHover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color selection = ResolveThemeColor(ThemeColorRole::Selection, Color::FromArgb(118, 30, 64, 175));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color text = EffectiveForeground();
        const Color focus = ResolveThemeColor(ThemeColorRole::Focus, Color::FromRgb(34, 211, 238));
        Color alternate = surfaceHover;
        alternate.a *= 0.34f;
        UpdateMetrics();
        SyncOverlay();
        EnsureRealizedRows();
        RebindRows();

        // Paint row base/hover layers first. Text and grid lines are rendered later by recycled row visuals.
        for (LKT::usize i = 0; i < m_rows.Count(); ++i)
        {
            DataGridRow* row = static_cast<DataGridRow*>(m_rows.At(i));
            if (!row || row->DataIndex() < 0)
                continue;
            const int dataIndex = row->DataIndex();
            const Rect rowBounds = row->Bounds();
            if (dataIndex == m_hoverRow && dataIndex != m_selectedIndex)
                context.FillRectangle(rowBounds, surfaceHover);
            else if (dataIndex != m_selectedIndex && m_alternatingRows && (dataIndex & 1) != 0)
                context.FillRectangle(rowBounds, alternate);
        }

        if (m_selectedIndex >= 0 && !m_selectionIndicatorValid)
        {
            m_selectionIndicatorY = static_cast<float>(m_selectedIndex) * m_rowHeight;
            m_selectionIndicatorValid = true;
        }
        if (m_selectionIndicatorValid)
        {
            Rect indicator{Bounds().x,
                           Bounds().y + m_headerHeight + m_selectionIndicatorY - m_vertical.Offset(),
                           Bounds().width,
                           m_rowHeight};
            context.FillRectangle(indicator, selection);
        }

        // Virtual row visuals are recycled; only viewport-sized row objects are rendered.
        for (LKT::usize i = 0; i < m_rows.Count(); ++i)
        {
            DataGridRow* row = static_cast<DataGridRow*>(m_rows.At(i));
            if (row && row->DataIndex() >= 0)
                row->Render(context);
        }

        // Header is drawn last so rows never cover it during fractional scrolling.
        Rect header{Bounds().x, Bounds().y, Bounds().width, m_headerHeight};
        context.FillRectangle(header, surfaceHover);
        float x = Bounds().x - m_horizontal.Offset();
        for (LKT::usize col = 0; col < m_columns.Count(); ++col)
        {
            const DataGridColumn* column = static_cast<const DataGridColumn*>(m_columns.At(col));
            if (!column)
                continue;
            Rect cell{x, Bounds().y, column->Width(), m_headerHeight};
            if (cell.x + cell.width >= Bounds().x && cell.x <= Bounds().x + Bounds().width)
            {
                if (static_cast<int>(col) == m_pressedHeader)
                    context.FillRectangle(cell, selection);
                else if (static_cast<int>(col) == m_hoverHeader)
                    context.FillRectangle(cell, surfaceHover);

                Rect textRect = cell;
                textRect.x += 8.0f;
                textRect.width = LKT::Max(0.0f, textRect.width - 16.0f);
                context.DrawText(column->Header(),
                                 textRect,
                                 m_fontSize,
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                if (m_gridLines)
                    context.DrawLine(
                        {cell.x + cell.width, cell.y}, {cell.x + cell.width, cell.y + cell.height}, border, 1.0f);
                if (static_cast<int>(col) == m_resizingColumn)
                    context.DrawLine(
                        {cell.x + cell.width, cell.y}, {cell.x + cell.width, cell.y + cell.height}, focus, 2.0f);
            }
            x += column->Width();
        }
        context.DrawLine({Bounds().x, Bounds().y + m_headerHeight},
                         {Bounds().x + Bounds().width, Bounds().y + m_headerHeight},
                         border,
                         1.0f);
        Color scrollTrack = border;
        Color scrollThumb = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        scrollTrack.a *= 0.28f;
        scrollThumb.a *= 0.78f;
        m_overlay.Draw(context, scrollTrack, scrollThumb);
    }

    CursorKind DataGrid::QueryCursor(Point point) const noexcept
    {
        if (m_resizingColumn >= 0 || (m_columnResizable && HeaderSeparatorAtPoint(point) >= 0))
            return CursorKind::SizeWE;
        if (m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point))
            return CursorKind::Hand;
        if (HeaderColumnAtPoint(point) >= 0 || RowAtPoint(point) >= 0)
            return CursorKind::Hand;
        return CursorKind::Arrow;
    }

    void DataGrid::OnMouseCaptureLost()
    {
        m_resizingColumn = -1;
        m_pressedHeader = -1;
        m_pressedRow = -1;
        m_overlay.OnMouseUp();
        InvalidateVisual();
    }

}
