#pragma once

#include <LumaUI/UI/Selector.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaKit/Collections/FloatArray.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    enum class ListScrollAlignment { Auto, Start, Center, End };

    class ListBox final : public Selector
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ItemInvokedHandler)(ListBox& sender, int index, const LKT::String& value, void* context);
        typedef bool (*ItemMarkedHandler)(ListBox& sender, int index, const LKT::String& value, void* context);
        typedef float (*ItemHeightProvider)(ListBox& sender, int index, const LKT::String& value, void* context);
        typedef void (*GroupKeyProvider)(ListBox& sender, int index, const LKT::String& value, LKT::String& groupKey, void* context);
        typedef void (*ItemRenderHandler)(ListBox& sender, RenderContext& context, int index, const LKT::String& value, const Rect& bounds, void* userContext);
        typedef void (*ItemReorderedHandler)(ListBox& sender, int oldIndex, int newIndex, void* context);
        typedef void (*LoadMoreRequestedHandler)(ListBox& sender, void* context);

        ListBox();
        ~ListBox() override = default;

        bool SetSelectedIndex(int index) override;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

        void SetItemInvokedHandler(ItemInvokedHandler handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_itemInvoked = handler; m_itemInvokedContext = context; } }
        void SetItemMarkedHandler(ItemMarkedHandler handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_itemMarked = handler; m_itemMarkedContext = context; InvalidateVisual(); } }
        void SetItemHeightProvider(ItemHeightProvider handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_itemHeightProvider = handler; m_itemHeightContext = context; InvalidateVirtualLayout(); InvalidateLayout(); InvalidateVisual(); } }
        void SetGroupKeyProvider(GroupKeyProvider handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_groupKeyProvider = handler; m_groupKeyContext = context; InvalidateVirtualLayout(); InvalidateLayout(); InvalidateVisual(); } }
        void SetItemRenderHandler(ItemRenderHandler handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_itemRender = handler; m_itemRenderContext = context; InvalidateVisual(); } }
        void SetItemReorderedHandler(ItemReorderedHandler handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_reordered = handler; m_reorderedContext = context; } }
        void SetLoadMoreRequestedHandler(LoadMoreRequestedHandler handler, void* context = nullptr) noexcept
        { if (CheckAccess()) { m_loadMoreRequested = handler; m_loadMoreContext = context; } }

        void SetSelectionVisualEnabled(bool value) noexcept
        { if (CheckAccess() && m_selectionVisualEnabled != value) { m_selectionVisualEnabled = value; InvalidateVisual(); } }
        bool SelectionVisualEnabled() const noexcept { return m_selectionVisualEnabled; }

        void SetStickyGroupHeaders(bool value) noexcept { if (CheckAccess()) { m_stickyGroupHeaders = value; InvalidateVisual(); } }
        bool StickyGroupHeaders() const noexcept { return m_stickyGroupHeaders; }
        void SetGroupHeaderHeight(float value) noexcept { if (CheckAccess()) { m_groupHeaderHeight = value < 18.0f ? 18.0f : value; InvalidateVirtualLayout(); InvalidateLayout(); InvalidateVisual(); } }
        float GroupHeaderHeight() const noexcept { return m_groupHeaderHeight; }

        void SetDragSortEnabled(bool value) noexcept { if (CheckAccess()) m_dragSortEnabled = value; }
        bool DragSortEnabled() const noexcept { return m_dragSortEnabled; }

        void SetHasMoreItems(bool value) noexcept { if (CheckAccess()) { m_hasMoreItems = value; if (!value) m_loadMoreLatched = false; } }
        bool HasMoreItems() const noexcept { return m_hasMoreItems; }
        void SetLoadMoreThreshold(float value) noexcept { if (CheckAccess()) m_loadMoreThreshold = value < 0.0f ? 0.0f : value; }
        void CompleteLoadMore() noexcept { if (CheckAccess()) m_loadMoreLatched = false; }

        float VerticalOffset() const noexcept { return m_scroll.Offset(); }
        float SelectionIndicatorY() const noexcept { return m_selectionIndicatorY; }
        void SetSelectionIndicatorY(float value) noexcept { m_selectionIndicatorY = value; InvalidateVisual(); }
        void SetVerticalOffset(float value) noexcept { if (CheckAccess() && m_scroll.SetOffset(value)) { CheckLoadMore(); InvalidateVisual(); } }
        void ScrollToOffset(float offset);
        void ScrollToIndex(int index, ListScrollAlignment alignment = ListScrollAlignment::Auto);
        void ScrollToGroup(const LKT::String& groupKey, ListScrollAlignment alignment = ListScrollAlignment::Start);
        void InvalidateVirtualLayout() noexcept;
        int RealizedItemEstimate() const noexcept;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        float ItemExtent(int index) const noexcept;
        float ProviderItemExtent(int index) const noexcept;
        void GroupKeyAt(int index, LKT::String& key) const;
        void EnsureVirtualLayoutCache() const;
        bool StartsGroup(int index, LKT::String* key = nullptr) const;
        float ItemTop(int index) const noexcept;
        float TotalExtent() const noexcept;
        int IndexAtContentOffset(float offset) const noexcept;
        float RowTopInContent(int index) const noexcept;
        void UpdateScrollMetrics();
        void EnsureSelectionVisible();
        void SyncOverlay() noexcept;
        void CheckLoadMore();
        bool ReorderItem(int oldIndex, int newIndex);

        ScrollState m_scroll;
        OverlayScrollBars m_overlay;
        int m_hoverIndex = -1;
        int m_pressedIndex = -1;
        int m_dragIndex = -1;
        int m_dragTargetIndex = -1;
        Point m_dragStart{};
        float m_selectionIndicatorY = 0.0f;
        bool m_selectionIndicatorValid = false;
        ItemInvokedHandler m_itemInvoked = nullptr;
        void* m_itemInvokedContext = nullptr;
        ItemMarkedHandler m_itemMarked = nullptr;
        void* m_itemMarkedContext = nullptr;
        ItemHeightProvider m_itemHeightProvider = nullptr;
        void* m_itemHeightContext = nullptr;
        GroupKeyProvider m_groupKeyProvider = nullptr;
        void* m_groupKeyContext = nullptr;
        ItemRenderHandler m_itemRender = nullptr;
        void* m_itemRenderContext = nullptr;
        ItemReorderedHandler m_reordered = nullptr;
        void* m_reorderedContext = nullptr;
        LoadMoreRequestedHandler m_loadMoreRequested = nullptr;
        void* m_loadMoreContext = nullptr;
        bool m_selectionVisualEnabled = true;
        bool m_stickyGroupHeaders = true;
        bool m_dragSortEnabled = false;
        bool m_hasMoreItems = false;
        bool m_loadMoreLatched = false;
        float m_groupHeaderHeight = 40.0f;
        float m_loadMoreThreshold = 96.0f;

        mutable LKT::FloatArray m_itemStarts;
        mutable LKT::FloatArray m_rowStarts;
        mutable LKT::FloatArray m_groupStartFlags;
        mutable LKT::StringArray m_groupKeys;
        mutable LKT::FloatArray m_groupFirstIndices;
        mutable bool m_virtualLayoutDirty = true;
        mutable LKT::usize m_cachedItemCount = 0;
        mutable float m_cachedBaseItemHeight = -1.0f;
        mutable float m_cachedGroupHeaderHeight = -1.0f;
        mutable ItemHeightProvider m_cachedHeightProvider = nullptr;
        mutable GroupKeyProvider m_cachedGroupProvider = nullptr;
        mutable unsigned int m_layoutGeneration = 0;
        unsigned int m_selectionLayoutGeneration = 0;
    };
}
