#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    class ListView;

    enum class ListViewMode
    {
        Icon,
        List,
        Details,
        Tile,
        Content
    };

    enum class ListViewListLayout
    {
        MultiColumn,
        SingleColumn
    };
    enum class ListViewScrollAlignment
    {
        Auto,
        Start,
        Center,
        End
    };

    enum class ListViewSortDirection
    {
        None,
        Ascending,
        Descending
    };

    enum class ListViewGroupDirection
    {
        None,
        Ascending,
        Descending
    };

    // Source-backed ListView data contract. Source indices remain stable even when
    // the ListView applies a display-order sort or grouping operation.
    class IListViewSource
    {
    public:
        virtual ~IListViewSource() = default;
        virtual int ItemCount() const noexcept = 0;
        virtual bool GetItemText(int itemIndex, int subItem, LKT::String& text) const = 0;

        virtual bool GetItemIcon(int itemIndex, LKT::String& iconName) const
        {
            (void)itemIndex;
            iconName.Clear();
            return false;
        }

        virtual bool GetItemDescription(int itemIndex, LKT::String& text) const
        {
            return GetItemText(itemIndex, 1, text);
        }
    };

    class ListViewColumn final
    {
    public:
        ListViewColumn(const LKT::String& header, float width)
            : m_header(header), m_width(width < 32.0f ? 32.0f : width)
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
            m_width = value < 32.0f ? 32.0f : value;
        }

    private:
        LKT::String m_header;
        float m_width = 140.0f;
    };

    // Source queries, comparisons, group keys, heights and render/mark callbacks must
    // not mutate the collection or destroy controls. Use event callbacks/Dispatcher
    // for mutations. UI state, callbacks and source updates belong to the UI thread.
    class ListView final : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        // Return <0, 0 or >0. The indices are source indices, not current display positions.
        typedef int (*CompareHandler)(ListView& sender, int leftItemIndex, int rightItemIndex, void* context);
        // Return true and write the group caption for the supplied source index.
        typedef bool (*GroupKeyHandler)(ListView& sender, int itemIndex, LKT::String& groupKey, void* context);
        typedef void (*SelectionChangedHandler)(ListView& sender, int oldItemIndex, int newItemIndex, void* context);
        typedef void (*ItemEventHandler)(ListView& sender, int itemIndex, void* context);
        typedef void (*ColumnClickHandler)(ListView& sender, int columnIndex, void* context);

        // Invocation uses a copied label so popup acceptance may replace its data safely.
        // If both invocation handlers are installed, the value-bearing handler takes
        // precedence over ItemClick; one activation never invokes two mutation callbacks.
        typedef void (*ItemInvokedHandler)(ListView&, int sourceIndex, const LKT::String&, void*);
        typedef bool (*ItemMarkedHandler)(ListView&, int sourceIndex, const LKT::String&, void*);
        // Heights are queried while rebuilding the row cache, not while scrolling.
        typedef float (*ItemHeightProvider)(ListView&, int sourceIndex, void*);
        typedef void (*ItemRenderHandler)(
            ListView&, RenderContext&, int sourceIndex, const LKT::String&, const Rect&, void*);
        // Reordering changes DISPLAY positions. Data-source indices and selection stay stable.
        typedef void (*ItemReorderedHandler)(ListView&, int oldDisplayIndex, int newDisplayIndex, void*);
        typedef void (*LoadMoreRequestedHandler)(ListView&, void*);

        ListView();
        ~ListView() override;

        void SetViewMode(ListViewMode value);
        void SetListLayout(ListViewListLayout value);

        ListViewListLayout ListLayout() const noexcept
        {
            return m_listLayout;
        }

        // Batch mutations to avoid one whole-window layout per added item.
        void BeginUpdate() noexcept;
        void EndUpdate();

        ListViewMode ViewMode() const noexcept
        {
            return m_viewMode;
        }

        void AddColumn(const LKT::String& header, float width = 140.0f);

        void AddColumn(const wchar_t* header, float width = 140.0f)
        {
            AddColumn(LKT::String(header), width);
        }

        void ClearColumns();

        LKT::usize ColumnCount() const noexcept
        {
            return m_columns.Count();
        }

        const ListViewColumn* ColumnAt(LKT::usize index) const noexcept;
        bool SetColumnWidth(int columnIndex, float width);
        float ColumnWidth(int columnIndex) const noexcept;

        // Local item model. AddItem returns a stable source index while no external
        // IListViewSource is attached. SubItem 0 is the primary label.
        int AddItem(const LKT::String& text);
        int AddItem(const LKT::String& text, const LKT::String& iconName);

        int AddItem(const wchar_t* text)
        {
            return AddItem(LKT::String(text));
        }

        bool SetItemText(int itemIndex, int subItem, const LKT::String& text);
        bool SetItemIcon(int itemIndex, const LKT::String& iconName);
        void ClearItems();

        void SetDataSource(IListViewSource* source, bool takeOwnership = false);

        IListViewSource* DataSource() const noexcept
        {
            return m_source;
        }

        int ItemCount() const noexcept;
        bool GetItemText(int itemIndex, int subItem, LKT::String& text) const;
        bool GetItemIcon(int itemIndex, LKT::String& iconName) const;
        bool GetItemDescription(int itemIndex, LKT::String& text) const;
        void RefreshView();

        bool GetSelectedItemText(LKT::String& text) const
        {
            return GetItemText(m_selectedItem, 0, text);
        }

        void InvalidateVirtualLayout();
        bool MoveItem(int oldDisplayIndex, int newDisplayIndex);
        void ResetDisplayOrder();

        void SetSort(int columnIndex,
                     ListViewSortDirection direction,
                     CompareHandler handler = nullptr,
                     void* context = nullptr);
        void SetSortCompareHandler(CompareHandler handler, void* context = nullptr);
        void SetSortColumn(int value);
        void SetSortDirection(ListViewSortDirection value);

        int SortColumn() const noexcept
        {
            return m_sortColumn;
        }

        ListViewSortDirection SortDirection() const noexcept
        {
            return m_sortDirection;
        }

        void SetGrouping(GroupKeyHandler handler, ListViewGroupDirection direction, void* context = nullptr);
        void SetGroupKeyHandler(GroupKeyHandler handler, void* context = nullptr);
        void SetGroupDirection(ListViewGroupDirection value);

        GroupKeyHandler GroupKeyProvider() const noexcept
        {
            return m_groupKeyHandler;
        }

        ListViewGroupDirection GroupDirection() const noexcept
        {
            return m_groupDirection;
        }

        bool GroupingEnabled() const noexcept
        {
            return m_groupKeyHandler != nullptr && m_groupDirection != ListViewGroupDirection::None;
        }

        void SetSelectedIndex(int itemIndex);
        void SetSelectionVisualEnabled(bool value) noexcept;

        bool SelectionVisualEnabled() const noexcept
        {
            return m_selectionVisualEnabled;
        }

        void SetSelectionAnimationEnabled(bool value) noexcept;

        bool SelectionAnimationEnabled() const noexcept
        {
            return m_selectionAnimationEnabled;
        }

        float SelectionIndicatorY() const noexcept
        {
            return static_cast<float>(m_selectionY);
        }

        void SetSelectionIndicatorY(float value) noexcept;
        void SetStickyGroupHeaders(bool value) noexcept;

        bool StickyGroupHeaders() const noexcept
        {
            return m_stickyGroupHeaders;
        }

        void SetDragSortEnabled(bool value) noexcept;

        bool DragSortEnabled() const noexcept
        {
            return m_dragSortEnabled;
        }

        void SetHasMoreItems(bool value) noexcept;

        bool HasMoreItems() const noexcept
        {
            return m_hasMoreItems;
        }

        void SetLoadMoreThreshold(float value) noexcept;

        float LoadMoreThreshold() const noexcept
        {
            return m_loadMoreThreshold;
        }

        void CompleteLoadMore() noexcept;
        void SetVerticalOffset(float value);
        void SetHorizontalOffset(float value);

        void ScrollToOffset(float value)
        {
            SetVerticalOffset(value);
        }

        void ScrollToIndex(int sourceIndex, ListViewScrollAlignment alignment = ListViewScrollAlignment::Auto);
        void ScrollToGroup(const LKT::String& groupKey,
                           ListViewScrollAlignment alignment = ListViewScrollAlignment::Start);
        int HitTestItem(Point point) const noexcept;
        Rect ItemBounds(int sourceIndex) const noexcept;

        int RealizedItemCount() const noexcept
        {
            return m_realizedItems;
        }

        int FirstRealizedItemIndex() const noexcept
        {
            return m_firstRealized;
        }

        int RealizedItemEstimate() const noexcept;

        bool UsesImplicitOrder() const noexcept
        {
            return !m_order;
        }

        LKT::usize CachedGroupNameCount() const noexcept
        {
            return m_groupNames.Count();
        }

        LKT::usize IndexCacheBytes() const noexcept;

        bool LastBuildSucceeded() const noexcept
        {
            return m_buildSucceeded;
        }

        int SelectedIndex() const noexcept
        {
            return m_selectedItem;
        }

        int HoveredIndex() const noexcept
        {
            return m_hoveredItem;
        }

        int DisplayIndexOfItem(int itemIndex) const noexcept;
        int ItemAtDisplayIndex(int displayIndex) const noexcept;

        void SetRowHeight(float value) noexcept;
        void SetHeaderHeight(float value) noexcept;
        void SetGroupHeaderHeight(float value) noexcept;
        void SetFontSize(float value) noexcept;
        void SetIconSize(float value) noexcept;
        void SetIconCellWidth(float value) noexcept;
        void SetIconCellHeight(float value) noexcept;
        void SetListCellWidth(float value) noexcept;
        void SetTileCellWidth(float value) noexcept;
        void SetTileHeight(float value) noexcept;
        void SetContentHeight(float value) noexcept;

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

        float RowHeight() const noexcept
        {
            return m_rowHeight;
        }

        float HeaderHeight() const noexcept
        {
            return m_headerHeight;
        }

        float GroupHeaderHeight() const noexcept
        {
            return m_groupHeaderHeight;
        }

        float FontSize() const noexcept
        {
            return m_fontSize;
        }

        float IconCellWidth() const noexcept
        {
            return m_iconCellWidth;
        }

        float IconCellHeight() const noexcept
        {
            return m_iconCellHeight;
        }

        float ListCellWidth() const noexcept
        {
            return m_listCellWidth;
        }

        float TileCellWidth() const noexcept
        {
            return m_tileCellWidth;
        }

        float TileHeight() const noexcept
        {
            return m_tileHeight;
        }

        float ContentHeight() const noexcept
        {
            return m_contentHeight;
        }

        float VerticalOffset() const noexcept
        {
            return m_vertical.Offset();
        }

        float HorizontalOffset() const noexcept
        {
            return m_horizontal.Offset();
        }

        int DisplayItemCount() const noexcept
        {
            return m_orderCount;
        }

        int GroupCount() const noexcept
        {
            return GroupLayoutActive() ? static_cast<int>(m_sections.Count()) : 0;
        }

        void SetItemInvokedHandler(ItemInvokedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_itemInvoked = handler;
                m_itemInvokedContext = context;
            }
        }

        void SetItemMarkedHandler(ItemMarkedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_itemMarked = handler;
                m_itemMarkedContext = context;
                InvalidateVisual();
            }
        }

        void SetItemHeightProvider(ItemHeightProvider handler, void* context = nullptr);

        void SetItemRenderHandler(ItemRenderHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_itemRender = handler;
                m_itemRenderContext = context;
                InvalidateVisual();
            }
        }

        void SetItemReorderedHandler(ItemReorderedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_reordered = handler;
                m_reorderedContext = context;
            }
        }

        void SetLoadMoreRequestedHandler(LoadMoreRequestedHandler handler, void* context = nullptr) noexcept;

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            m_selectionChanged = handler;
            m_selectionContext = context;
        }

        void SetItemClickHandler(ItemEventHandler handler, void* context = nullptr) noexcept
        {
            m_itemClick = handler;
            m_itemClickContext = context;
        }

        void SetItemDoubleClickHandler(ItemEventHandler handler, void* context = nullptr) noexcept
        {
            m_itemDoubleClick = handler;
            m_itemDoubleClickContext = context;
        }

        void SetColumnClickHandler(ColumnClickHandler handler, void* context = nullptr) noexcept
        {
            m_columnClick = handler;
            m_columnClickContext = context;
        }

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        void OnMouseCaptureLost() override;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void ClearLocalItems() noexcept;
        void ClearSections() noexcept;
        void ClearOrder() noexcept;
        void MarkOrderDirty();
        void EnsureOrder();
        void RebuildOrder();
        bool RebuildGroupKeys();
        void MergeSortRange(int begin, int end);
        int CompareSourceItems(int leftSourceIndex, int rightSourceIndex);
        void RebuildSections();
        bool GroupLayoutActive() const noexcept;
        void UpdateSectionGeometry();
        void UpdateMetrics();
        void SyncOverlay() noexcept;
        Rect ContentViewportRect() const noexcept;
        float TotalColumnWidth() const noexcept;
        float EffectiveRowHeight() const noexcept;
        float EffectiveCellWidth() const noexcept;
        int LayoutColumnCount() const noexcept;
        bool UsesGridLayout() const noexcept;
        int DisplayIndexAtPoint(Point point) const noexcept;
        int HeaderColumnAtPoint(Point point) const noexcept;
        Rect ItemRectForDisplay(int displayIndex) const noexcept;
        void EnsureSelectionVisible();
        bool GetItemTextInternal(int itemIndex, int subItem, LKT::String& text) const;
        bool GetItemIconInternal(int itemIndex, LKT::String& iconName) const;
        bool GetItemDescriptionInternal(int itemIndex, LKT::String& text) const;
        void DrawItem(RenderContext& context,
                      int displayIndex,
                      const Rect& rect,
                      const Color& text,
                      const Color& muted,
                      const Color& border);
        void DrawDetailsHeader(RenderContext& context,
                               const Color& text,
                               const Color& surfaceHover,
                               const Color& selection,
                               const Color& border);
        void ActivateDisplayIndex(int displayIndex, bool invokeClick);
        void InvokeItem(int sourceIndex);
        void RequestViewUpdate();
        void RebuildInverseOrder();
        int SectionAtDisplay(int displayIndex) const noexcept;
        int SectionAtOffset(double contentY) const noexcept;
        int RowAtOffset(int sectionIndex, double contentY) const noexcept;
        double RowTop(int sectionIndex, int row) const noexcept;
        float RowHeightAt(int sectionIndex, int row) const noexcept;
        int StickySection(Rect* rect = nullptr) const noexcept;
        void DrawGroupHeader(RenderContext& context, int sectionIndex, const Rect& rect);
        void DrawVisibleItem(RenderContext& context,
                             int displayIndex,
                             const Rect& itemRect,
                             const Color& text,
                             const Color& muted,
                             const Color& border);
        void QueueLoadMore() noexcept;
        void UpdateTickRegistration() noexcept;
        void OnScrolled();
        void UpdateHover(Point point);
        void CancelDrag() noexcept;
        void SnapSelectionIndicator() noexcept;

        LKT::PointerArray m_columns;
        LKT::PointerArray m_items;
        LKT::PointerArray m_sections;
        IListViewSource* m_source = nullptr;
        bool m_ownsSource = false;
        int* m_order = nullptr;
        int* m_sortBuffer = nullptr;
        int m_orderCount = 0;
        int* m_inverseOrder = nullptr;
        int* m_groupIds = nullptr;
        LKT::StringArray m_groupNames;
        double* m_rowOffsets = nullptr;
        int m_cachedRowCount = 0;
        bool m_heightCacheDirty = true;
        float m_cachedWidth = -1.0f;
        bool m_buildSucceeded = true;
        bool m_manualOrder = false;
        bool m_building = false;
        unsigned int m_updateDepth = 0;
        bool m_updatePending = false;
        bool m_orderDirty = true;
        bool m_layoutDirty = true;

        ScrollState m_horizontal;
        ScrollState m_vertical;
        OverlayScrollBars m_overlay;
        ListViewMode m_viewMode = ListViewMode::Details;
        ListViewListLayout m_listLayout = ListViewListLayout::MultiColumn;
        ListViewSortDirection m_sortDirection = ListViewSortDirection::None;
        ListViewGroupDirection m_groupDirection = ListViewGroupDirection::None;
        CompareHandler m_compareHandler = nullptr;
        void* m_compareContext = nullptr;
        GroupKeyHandler m_groupKeyHandler = nullptr;
        void* m_groupContext = nullptr;
        int m_sortColumn = 0;

        int m_selectedItem = -1;
        int m_hoveredItem = -1;
        int m_pressedItem = -1;
        int m_hoverHeader = -1;
        int m_pressedHeader = -1;

        float m_rowHeight = 30.0f;
        float m_headerHeight = 34.0f;
        float m_groupHeaderHeight = 30.0f;
        float m_fontSize = 13.0f;
        float m_iconSize = 40.0f;
        float m_iconCellWidth = 116.0f;
        float m_iconCellHeight = 96.0f;
        float m_listCellWidth = 220.0f;
        float m_tileCellWidth = 320.0f;
        float m_tileHeight = 72.0f;
        float m_contentHeight = 92.0f;
        bool m_gridLines = true;
        bool m_alternatingRows = true;

        bool m_selectionVisualEnabled = true;
        bool m_selectionAnimationEnabled = true;
        bool m_stickyGroupHeaders = true;
        bool m_dragSortEnabled = false;
        bool m_dragActive = false;
        int m_dragTarget = -1;
        Point m_dragStart{};
        Point m_pointer{};
        bool m_havePointer = false;
        bool m_tickRegistered = false;
        unsigned long long m_lastDragTick = 0;
        bool m_hasMoreItems = false;
        bool m_loadMoreLatched = false;
        bool m_loadMorePending = false;
        float m_loadMoreThreshold = 96.0f;
        int m_realizedItems = 0;
        int m_firstRealized = -1;
        double m_selectionY = 0.0;
        double m_selectionFromY = 0.0;
        double m_selectionTargetY = 0.0;
        float m_selectionHeight = 0.0f;
        float m_selectionFromHeight = 0.0f;
        float m_selectionTargetHeight = 0.0f;
        bool m_selectionValid = false;
        bool m_selectionAnimating = false;
        unsigned long long m_selectionEpoch = 0;
        ItemInvokedHandler m_itemInvoked = nullptr;
        void* m_itemInvokedContext = nullptr;
        ItemMarkedHandler m_itemMarked = nullptr;
        void* m_itemMarkedContext = nullptr;
        ItemHeightProvider m_itemHeightProvider = nullptr;
        void* m_itemHeightContext = nullptr;
        ItemRenderHandler m_itemRender = nullptr;
        void* m_itemRenderContext = nullptr;
        ItemReorderedHandler m_reordered = nullptr;
        void* m_reorderedContext = nullptr;
        LoadMoreRequestedHandler m_loadMoreRequested = nullptr;
        void* m_loadMoreContext = nullptr;

        SelectionChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
        ItemEventHandler m_itemClick = nullptr;
        void* m_itemClickContext = nullptr;
        ItemEventHandler m_itemDoubleClick = nullptr;
        void* m_itemDoubleClickContext = nullptr;
        ColumnClickHandler m_columnClick = nullptr;
        void* m_columnClickContext = nullptr;
    };
}
