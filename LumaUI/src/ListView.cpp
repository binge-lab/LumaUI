#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <LumaUI/Window/Window.h>
#include <Windows.h>
#include <limits.h>

namespace
{
    struct ListViewItemData
    {
        LKT::StringArray texts;
        LKT::String icon;
    };

    struct ListViewSectionData
    {
        int firstDisplay = 0;
        int count = 0;
        int group = -1;
        int rowFirst = 0;
        int rows = 0;
        double top = 0.0;
        double itemTop = 0.0;
        double height = 0.0;
    };

    class GroupKeyIntern final
    {
    public:
        ~GroupKeyIntern()
        {
            delete[] m_slots;
        }

        int FindOrAdd(const LKT::String& key, LKT::StringArray& names)
        {
            if (m_capacity == 0 || (names.Count() + 1) * 2 > m_capacity)
            {
                const LKT::usize capacity = m_capacity ? m_capacity * 2 : 16;
                int* slots = new int[capacity];
                if (!slots)
                    return -1;
                for (LKT::usize i = 0; i < capacity; ++i)
                    slots[i] = -1;
                for (LKT::usize i = 0; i < names.Count(); ++i)
                {
                    LKT::usize pos = Hash(names[i]) & (capacity - 1);
                    while (slots[pos] >= 0)
                        pos = (pos + 1) & (capacity - 1);
                    slots[pos] = static_cast<int>(i);
                }
                delete[] m_slots;
                m_slots = slots;
                m_capacity = capacity;
            }
            LKT::usize pos = Hash(key) & (m_capacity - 1);
            while (m_slots[pos] >= 0)
            {
                if (names[static_cast<LKT::usize>(m_slots[pos])] == key)
                    return m_slots[pos];
                pos = (pos + 1) & (m_capacity - 1);
            }
            const int id = static_cast<int>(names.Count());
            if (!names.Add(key))
                return -1;
            m_slots[pos] = id;
            return id;
        }

    private:
        static unsigned int Hash(const LKT::String& value)
        {
            unsigned int hash = 2166136261u;
            const wchar_t* p = value.CStr();
            while (*p)
            {
                hash ^= static_cast<unsigned int>(*p++);
                hash *= 16777619u;
            }
            return hash;
        }

        int* m_slots = nullptr;
        LKT::usize m_capacity = 0;
    };

    bool RectIntersects(const LUI::Rect& a, const LUI::Rect& b) noexcept
    {
        return a.x + a.width > b.x && b.x + b.width > a.x && a.y + a.height > b.y && b.y + b.height > a.y;
    }
}

namespace LUI
{
    ListView::ListView()
    {
        SetFocusable(true);
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        m_overlay.SetStates(&m_horizontal, &m_vertical);
    }

    ListView::~ListView()
    {
        if (OwningWindow() && m_tickRegistered)
            OwningWindow()->UnregisterAnimationClient(this);
        ClearSections();
        ClearOrder();
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
            delete static_cast<ListViewColumn*>(m_columns.At(i));
        m_columns.Clear();
        ClearLocalItems();
        if (m_ownsSource)
            delete m_source;
        m_source = nullptr;
    }

    void ListView::SetViewMode(ListViewMode value)
    {
        if (!CheckAccess() || m_viewMode == value)
            return;
        m_viewMode = value;
        m_horizontal.SetOffset(0.0f);
        m_vertical.SetOffset(0.0f);
        m_layoutDirty = m_heightCacheDirty = true;
        CancelDrag();
        RequestViewUpdate();
    }

    void ListView::AddColumn(const LKT::String& header, float width)
    {
        if (!CheckAccess())
            return;
        ListViewColumn* column = new ListViewColumn(header, width);
        if (!column || !m_columns.Add(column))
        {
            delete column;
            return;
        }
        m_layoutDirty = true;
        RequestViewUpdate();
    }

    void ListView::ClearColumns()
    {
        if (!CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
            delete static_cast<ListViewColumn*>(m_columns.At(i));
        m_columns.Clear();
        m_layoutDirty = true;
        RequestViewUpdate();
    }

    const ListViewColumn* ListView::ColumnAt(LKT::usize index) const noexcept
    {
        return static_cast<const ListViewColumn*>(m_columns.At(index));
    }

    bool ListView::SetColumnWidth(int columnIndex, float width)
    {
        if (!CheckAccess() || columnIndex < 0 || static_cast<LKT::usize>(columnIndex) >= m_columns.Count())
            return false;
        ListViewColumn* column = static_cast<ListViewColumn*>(m_columns.At(static_cast<LKT::usize>(columnIndex)));
        if (!column)
            return false;
        column->SetWidth(width);
        m_layoutDirty = true;
        RequestViewUpdate();
        return true;
    }

    float ListView::ColumnWidth(int columnIndex) const noexcept
    {
        if (columnIndex < 0 || static_cast<LKT::usize>(columnIndex) >= m_columns.Count())
            return 0.0f;
        const ListViewColumn* column = ColumnAt(static_cast<LKT::usize>(columnIndex));
        return column ? column->Width() : 0.0f;
    }

    int ListView::AddItem(const LKT::String& text)
    {
        return AddItem(text, LKT::String());
    }

    int ListView::AddItem(const LKT::String& text, const LKT::String& iconName)
    {
        if (!CheckAccess() || m_source || m_items.Count() >= static_cast<LKT::usize>(INT_MAX))
            return -1;
        ListViewItemData* item = new ListViewItemData();
        if (!item)
            return -1;
        if (!item->texts.Add(text))
        {
            delete item;
            return -1;
        }
        item->icon = iconName;
        if (!m_items.Add(item))
        {
            delete item;
            return -1;
        }
        MarkOrderDirty();
        return static_cast<int>(m_items.Count() - 1);
    }

    bool ListView::SetItemText(int itemIndex, int subItem, const LKT::String& text)
    {
        if (!CheckAccess() || m_source || itemIndex < 0 || subItem < 0 ||
            static_cast<LKT::usize>(itemIndex) >= m_items.Count())
            return false;
        ListViewItemData* item = static_cast<ListViewItemData*>(m_items.At(static_cast<LKT::usize>(itemIndex)));
        if (!item)
            return false;
        while (static_cast<int>(item->texts.Count()) <= subItem)
            if (!item->texts.Add(LKT::String()))
                return false;
        if (item->texts[static_cast<LKT::usize>(subItem)] == text)
            return true;
        item->texts[static_cast<LKT::usize>(subItem)] = text;
        if (GroupingEnabled() || m_sortDirection != ListViewSortDirection::None || m_itemHeightProvider)
            MarkOrderDirty();
        else
            InvalidateVisual();
        if (itemIndex == m_selectedItem && subItem == 0)
            NotifyPropertyChanged(L"SelectedItem");
        return true;
    }

    bool ListView::SetItemIcon(int itemIndex, const LKT::String& iconName)
    {
        if (!CheckAccess() || m_source || itemIndex < 0 || static_cast<LKT::usize>(itemIndex) >= m_items.Count())
            return false;
        ListViewItemData* item = static_cast<ListViewItemData*>(m_items.At(static_cast<LKT::usize>(itemIndex)));
        if (!item)
            return false;
        item->icon = iconName;
        InvalidateVisual();
        return true;
    }

    void ListView::ClearItems()
    {
        if (!CheckAccess())
            return;
        if (m_source)
            return;
        const bool hadSelection = m_selectedItem >= 0;
        ClearLocalItems();
        m_manualOrder = false;
        m_selectedItem = -1;
        m_hoveredItem = -1;
        MarkOrderDirty();
        if (hadSelection)
        {
            NotifyPropertyChanged(L"SelectedIndex");
            NotifyPropertyChanged(L"SelectedItem");
        }
    }

    void ListView::ClearLocalItems() noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            delete static_cast<ListViewItemData*>(m_items.At(i));
        m_items.Clear();
    }

    void ListView::SetDataSource(IListViewSource* source, bool takeOwnership)
    {
        if (!CheckAccess())
        {
            if (takeOwnership)
                delete source;
            return;
        }
        const bool hadSelection = m_selectedItem >= 0;
        if (m_ownsSource && m_source != source)
            delete m_source;
        m_source = source;
        m_ownsSource = takeOwnership;
        m_manualOrder = false;
        m_loadMoreLatched = m_loadMorePending = false;
        m_selectedItem = -1;
        m_hoveredItem = -1;
        m_vertical.SetOffset(0.0f);
        m_horizontal.SetOffset(0.0f);
        MarkOrderDirty();
        if (hadSelection)
        {
            NotifyPropertyChanged(L"SelectedIndex");
            NotifyPropertyChanged(L"SelectedItem");
        }
    }

    int ListView::ItemCount() const noexcept
    {
        return m_source ? LKT::Max(0, m_source->ItemCount()) : static_cast<int>(m_items.Count());
    }

    bool ListView::GetItemText(int itemIndex, int subItem, LKT::String& text) const
    {
        return GetItemTextInternal(itemIndex, subItem, text);
    }

    bool ListView::GetItemIcon(int itemIndex, LKT::String& iconName) const
    {
        return GetItemIconInternal(itemIndex, iconName);
    }

    bool ListView::GetItemDescription(int itemIndex, LKT::String& text) const
    {
        return GetItemDescriptionInternal(itemIndex, text);
    }

    void ListView::RefreshView()
    {
        if (!CheckAccess())
            return;
        const int count = ItemCount();
        const int oldSelection = m_selectedItem;
        if (m_selectedItem >= count)
            m_selectedItem = -1;
        if (m_hoveredItem >= count)
            m_hoveredItem = -1;
        MarkOrderDirty();
        if (oldSelection != m_selectedItem)
            NotifyPropertyChanged(L"SelectedIndex");
        if (oldSelection >= 0 || m_selectedItem >= 0)
            NotifyPropertyChanged(L"SelectedItem");
    }

    void ListView::SetSort(int columnIndex, ListViewSortDirection direction, CompareHandler handler, void* context)
    {
        if (!CheckAccess())
            return;
        m_sortColumn = columnIndex < 0 ? 0 : columnIndex;
        m_sortDirection = direction;
        m_compareHandler = handler;
        m_compareContext = context;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetSortCompareHandler(CompareHandler handler, void* context)
    {
        if (!CheckAccess())
            return;
        m_compareHandler = handler;
        m_compareContext = context;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetSortColumn(int value)
    {
        if (!CheckAccess())
            return;
        value = value < 0 ? 0 : value;
        if (m_sortColumn == value)
            return;
        m_sortColumn = value;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetSortDirection(ListViewSortDirection value)
    {
        if (!CheckAccess() || m_sortDirection == value)
            return;
        m_sortDirection = value;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetGrouping(GroupKeyHandler handler, ListViewGroupDirection direction, void* context)
    {
        if (!CheckAccess())
            return;
        m_groupKeyHandler = handler;
        m_groupDirection = direction;
        m_groupContext = context;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetGroupKeyHandler(GroupKeyHandler handler, void* context)
    {
        if (!CheckAccess())
            return;
        m_groupKeyHandler = handler;
        m_groupContext = context;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetGroupDirection(ListViewGroupDirection value)
    {
        if (!CheckAccess() || m_groupDirection == value)
            return;
        m_groupDirection = value;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    void ListView::SetRowHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_rowHeight = value < 20.0f ? 20.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetHeaderHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_headerHeight = value < 22.0f ? 22.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetGroupHeaderHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_groupHeaderHeight = value < 20.0f ? 20.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetFontSize(float value) noexcept
    {
        if (CheckAccess())
        {
            m_fontSize = value < 8.0f ? 8.0f : value;
            InvalidateVisual();
        }
    }

    void ListView::SetIconSize(float value) noexcept
    {
        if (CheckAccess())
        {
            m_iconSize = value < 12.0f ? 12.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetIconCellWidth(float value) noexcept
    {
        if (CheckAccess())
        {
            m_iconCellWidth = value < 60.0f ? 60.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetIconCellHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_iconCellHeight = value < 54.0f ? 54.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetListCellWidth(float value) noexcept
    {
        if (CheckAccess())
        {
            m_listCellWidth = value < 120.0f ? 120.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetTileCellWidth(float value) noexcept
    {
        if (CheckAccess())
        {
            m_tileCellWidth = value < 220.0f ? 220.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetTileHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_tileHeight = value < 48.0f ? 48.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::SetContentHeight(float value) noexcept
    {
        if (CheckAccess())
        {
            m_contentHeight = value < 64.0f ? 64.0f : value;
            m_heightCacheDirty = m_layoutDirty = true;
            RequestViewUpdate();
        }
    }

    void ListView::BeginUpdate() noexcept
    {
        if (CheckAccess())
            ++m_updateDepth;
    }

    void ListView::EndUpdate()
    {
        if (!CheckAccess() || m_updateDepth == 0)
            return;
        if (--m_updateDepth == 0 && m_updatePending)
        {
            m_updatePending = false;
            RequestViewUpdate();
        }
    }

    void ListView::RequestViewUpdate()
    {
        if (m_updateDepth > 0)
        {
            m_updatePending = true;
            return;
        }
        InvalidateLayout();
        InvalidateVisual();
        InvalidateCursor();
    }

    void ListView::SetListLayout(ListViewListLayout value)
    {
        if (!CheckAccess() || m_listLayout == value)
            return;
        m_listLayout = value;
        InvalidateVirtualLayout();
    }

    void ListView::SetItemHeightProvider(ItemHeightProvider handler, void* context)
    {
        if (!CheckAccess())
            return;
        m_itemHeightProvider = handler;
        m_itemHeightContext = context;
        InvalidateVirtualLayout();
    }

    void ListView::InvalidateVirtualLayout()
    {
        if (!CheckAccess())
            return;
        m_heightCacheDirty = m_layoutDirty = true;
        m_selectionAnimating = false;
        RequestViewUpdate();
    }

    void ListView::ClearSections() noexcept
    {
        for (LKT::usize i = 0; i < m_sections.Count(); ++i)
            delete static_cast<ListViewSectionData*>(m_sections.At(i));
        LKT::PointerArray empty;
        m_sections.Swap(empty);
    }

    void ListView::ClearOrder() noexcept
    {
        delete[] m_order;
        m_order = nullptr;
        delete[] m_inverseOrder;
        m_inverseOrder = nullptr;
        delete[] m_sortBuffer;
        m_sortBuffer = nullptr;
        delete[] m_groupIds;
        m_groupIds = nullptr;
        delete[] m_rowOffsets;
        m_rowOffsets = nullptr;
        m_cachedRowCount = 0;
        m_orderCount = 0;
        LKT::StringArray empty;
        m_groupNames.Swap(empty);
    }

    void ListView::MarkOrderDirty()
    {
        m_orderDirty = m_layoutDirty = m_heightCacheDirty = true;
        CancelDrag();
        m_selectionAnimating = false;
        RequestViewUpdate();
    }

    void ListView::EnsureOrder()
    {
        if (m_building || m_updateDepth > 0)
            return;
        m_building = true;
        if (m_orderDirty)
            RebuildOrder();
        if (m_layoutDirty)
            UpdateSectionGeometry();
        m_building = false;
    }

    bool ListView::RebuildGroupKeys()
    {
        if (!GroupingEnabled())
            return true;
        m_groupIds = new int[static_cast<LKT::usize>(m_orderCount)];
        if (!m_groupIds)
            return false;
        GroupKeyIntern intern;
        for (int i = 0; i < m_orderCount; ++i)
        {
            LKT::String key;
            if (!m_groupKeyHandler(*this, i, key, m_groupContext) || key.IsEmpty())
                key = L"Other";
            const int group = intern.FindOrAdd(key, m_groupNames);
            if (group < 0)
                return false;
            m_groupIds[i] = group;
        }
        return true;
    }

    void ListView::RebuildOrder()
    {
        // Preserve a manually arranged, ungrouped permutation when appending data.
        int* oldManual = nullptr;
        const int oldCount = m_orderCount;
        if (m_manualOrder && !GroupingEnabled() && m_sortDirection == ListViewSortDirection::None)
        {
            oldManual = m_order;
            m_order = nullptr;
        }
        else
            m_manualOrder = false;
        ClearSections();
        ClearOrder();
        m_buildSucceeded = true;
        m_orderCount = ItemCount();
        const int count = m_orderCount;
        if (count > 0)
        {
            const bool sorted = GroupingEnabled() || m_sortDirection != ListViewSortDirection::None;
            if (sorted || oldManual)
            {
                m_order = new int[static_cast<LKT::usize>(count)];
                if (!m_order)
                    m_buildSucceeded = false;
                else
                {
                    int out = 0;
                    if (oldManual)
                        for (int i = 0; i < oldCount; ++i)
                            if (oldManual[i] < count)
                                m_order[out++] = oldManual[i];
                    for (int i = oldManual ? oldCount : 0; i < count; ++i)
                        m_order[out++] = i;
                }
            }
            if (m_buildSucceeded)
                m_buildSucceeded = RebuildGroupKeys();
            if (m_buildSucceeded && sorted)
            {
                m_sortBuffer = new int[static_cast<LKT::usize>(count)];
                if (!m_sortBuffer)
                    m_buildSucceeded = false;
                else
                    MergeSortRange(0, count);
                // Sorting scratch is transient, not a permanent per-item allocation.
                delete[] m_sortBuffer;
                m_sortBuffer = nullptr;
            }
            if (m_buildSucceeded)
            {
                RebuildInverseOrder();
                RebuildSections();
            }
        }
        delete[] oldManual;
        if (!m_buildSucceeded)
        {
            ClearSections();
            ClearOrder();
        }
        m_orderDirty = false;
        m_layoutDirty = m_heightCacheDirty = true;
    }

    void ListView::RebuildInverseOrder()
    {
        if (!m_order)
        {
            delete[] m_inverseOrder;
            m_inverseOrder = nullptr;
            return;
        }
        if (!m_inverseOrder)
            m_inverseOrder = new int[static_cast<LKT::usize>(m_orderCount)];
        if (!m_inverseOrder)
            return; // Linear lookup remains correct under memory pressure.
        for (int i = 0; i < m_orderCount; ++i)
            m_inverseOrder[m_order[i]] = i;
    }

    int ListView::CompareSourceItems(int leftSourceIndex, int rightSourceIndex)
    {
        if (GroupLayoutActive())
        {
            int result = m_groupNames[static_cast<LKT::usize>(m_groupIds[leftSourceIndex])].Compare(
                m_groupNames[static_cast<LKT::usize>(m_groupIds[rightSourceIndex])]);
            result = result < 0 ? -1 : (result > 0 ? 1 : 0);
            if (m_groupDirection == ListViewGroupDirection::Descending)
                result = -result;
            if (result != 0)
                return result;
        }
        if (m_sortDirection != ListViewSortDirection::None)
        {
            int result;
            if (m_compareHandler)
                result = m_compareHandler(*this, leftSourceIndex, rightSourceIndex, m_compareContext);
            else
            {
                LKT::String left, right;
                GetItemTextInternal(leftSourceIndex, m_sortColumn, left);
                GetItemTextInternal(rightSourceIndex, m_sortColumn, right);
                result = left.Compare(right);
            }
            // A legal custom comparator may return INT_MIN; normalize before inversion.
            result = result < 0 ? -1 : (result > 0 ? 1 : 0);
            if (m_sortDirection == ListViewSortDirection::Descending)
                result = -result;
            if (result != 0)
                return result;
        }
        return leftSourceIndex < rightSourceIndex ? -1 : (leftSourceIndex > rightSourceIndex ? 1 : 0);
    }

    void ListView::MergeSortRange(int begin, int end)
    {
        if (end - begin <= 1)
            return;
        const int middle = begin + (end - begin) / 2;
        MergeSortRange(begin, middle);
        MergeSortRange(middle, end);
        int left = begin, right = middle, out = begin;
        while (left < middle && right < end)
            if (CompareSourceItems(m_order[left], m_order[right]) <= 0)
                m_sortBuffer[out++] = m_order[left++];
            else
                m_sortBuffer[out++] = m_order[right++];
        while (left < middle)
            m_sortBuffer[out++] = m_order[left++];
        while (right < end)
            m_sortBuffer[out++] = m_order[right++];
        for (int i = begin; i < end; ++i)
            m_order[i] = m_sortBuffer[i];
    }

    bool ListView::GroupLayoutActive() const noexcept
    {
        return GroupingEnabled() && m_groupIds && !m_groupNames.IsEmpty();
    }

    void ListView::RebuildSections()
    {
        ClearSections();
        int start = 0;
        while (start < m_orderCount)
        {
            int end = m_orderCount;
            const int group = GroupLayoutActive() ? m_groupIds[ItemAtDisplayIndex(start)] : -1;
            if (group >= 0)
            {
                end = start + 1;
                while (end < m_orderCount && m_groupIds[ItemAtDisplayIndex(end)] == group)
                    ++end;
            }
            ListViewSectionData* s = new ListViewSectionData();
            if (!s)
            {
                m_buildSucceeded = false;
                return;
            }
            s->firstDisplay = start;
            s->count = end - start;
            s->group = group;
            if (!m_sections.Add(s))
            {
                delete s;
                m_buildSucceeded = false;
                return;
            }
            start = end;
        }
    }

    int ListView::DisplayIndexOfItem(int itemIndex) const noexcept
    {
        if (itemIndex < 0 || itemIndex >= m_orderCount)
            return -1;
        if (!m_order)
            return itemIndex;
        if (m_inverseOrder)
            return m_inverseOrder[itemIndex];
        for (int i = 0; i < m_orderCount; ++i)
            if (m_order[i] == itemIndex)
                return i;
        return -1;
    }

    int ListView::ItemAtDisplayIndex(int displayIndex) const noexcept
    {
        return displayIndex >= 0 && displayIndex < m_orderCount ? (m_order ? m_order[displayIndex] : displayIndex) : -1;
    }

    void ListView::ResetDisplayOrder()
    {
        if (!CheckAccess())
            return;
        m_manualOrder = false;
        MarkOrderDirty();
    }

    bool ListView::MoveItem(int oldDisplayIndex, int newDisplayIndex)
    {
        if (!CheckAccess() || m_sortDirection != ListViewSortDirection::None)
            return false;
        EnsureOrder();
        if (oldDisplayIndex < 0 || newDisplayIndex < 0 || oldDisplayIndex >= m_orderCount ||
            newDisplayIndex >= m_orderCount || oldDisplayIndex == newDisplayIndex)
            return false;
        if (GroupLayoutActive() && SectionAtDisplay(oldDisplayIndex) != SectionAtDisplay(newDisplayIndex))
            return false;
        if (!m_order)
        {
            m_order = new int[static_cast<LKT::usize>(m_orderCount)];
            if (!m_order)
                return false;
            for (int i = 0; i < m_orderCount; ++i)
                m_order[i] = i;
        }
        const int moved = m_order[oldDisplayIndex];
        if (oldDisplayIndex < newDisplayIndex)
            for (int i = oldDisplayIndex; i < newDisplayIndex; ++i)
                m_order[i] = m_order[i + 1];
        else
            for (int i = oldDisplayIndex; i > newDisplayIndex; --i)
                m_order[i] = m_order[i - 1];
        m_order[newDisplayIndex] = moved;
        m_manualOrder = true;
        RebuildInverseOrder();
        m_heightCacheDirty = m_layoutDirty = true;
        EnsureOrder();
        EnsureSelectionVisible();
        RequestViewUpdate();
        // Nothing may access this control after a user callback (it may close a popup).
        if (m_reordered)
            m_reordered(*this, oldDisplayIndex, newDisplayIndex, m_reorderedContext);
        return true;
    }

    LKT::usize ListView::IndexCacheBytes() const noexcept
    {
        const LKT::usize count = static_cast<LKT::usize>(m_orderCount);
        return (m_order ? count * sizeof(int) : 0) + (m_inverseOrder ? count * sizeof(int) : 0) +
               (m_groupIds ? count * sizeof(int) : 0) +
               (m_rowOffsets ? (static_cast<LKT::usize>(m_cachedRowCount) + 1) * sizeof(double) : 0);
    }

    Rect ListView::ContentViewportRect() const noexcept
    {
        Rect r = Bounds();
        r.x += m_padding.left;
        r.y += m_padding.top;
        r.width = LKT::Max(0.0f, r.width - m_padding.left - m_padding.right);
        r.height = LKT::Max(0.0f, r.height - m_padding.top - m_padding.bottom);
        if (m_viewMode == ListViewMode::Details)
        {
            r.y += m_headerHeight;
            r.height = LKT::Max(0.0f, r.height - m_headerHeight);
        }
        return r;
    }

    float ListView::TotalColumnWidth() const noexcept
    {
        float width = 0.0f;
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
        {
            const ListViewColumn* c = ColumnAt(i);
            if (c)
                width += c->Width();
        }
        return width > 0.0f ? width : LKT::Max(1.0f, ContentViewportRect().width);
    }

    float ListView::EffectiveRowHeight() const noexcept
    {
        switch (m_viewMode)
        {
            case ListViewMode::Tile:
                return m_tileHeight;
            case ListViewMode::Content:
                return m_contentHeight;
            case ListViewMode::Icon:
                return m_iconCellHeight;
            default:
                return m_rowHeight;
        }
    }

    float ListView::EffectiveCellWidth() const noexcept
    {
        switch (m_viewMode)
        {
            case ListViewMode::Icon:
                return m_iconCellWidth;
            case ListViewMode::List:
                return m_listLayout == ListViewListLayout::SingleColumn ? ContentViewportRect().width : m_listCellWidth;
            case ListViewMode::Tile:
                return m_tileCellWidth;
            default:
                return ContentViewportRect().width;
        }
    }

    bool ListView::UsesGridLayout() const noexcept
    {
        return m_viewMode == ListViewMode::Icon || m_viewMode == ListViewMode::Tile ||
               (m_viewMode == ListViewMode::List && m_listLayout == ListViewListLayout::MultiColumn);
    }

    int ListView::LayoutColumnCount() const noexcept
    {
        if (!UsesGridLayout())
            return 1;
        const int count = static_cast<int>(ContentViewportRect().width / LKT::Max(1.0f, EffectiveCellWidth()));
        return count < 1 ? 1 : count;
    }

    void ListView::UpdateSectionGeometry()
    {
        const int columns = LayoutColumnCount();
        int rows = 0;
        for (LKT::usize i = 0; i < m_sections.Count(); ++i)
        {
            ListViewSectionData* s = static_cast<ListViewSectionData*>(m_sections.At(i));
            s->rowFirst = rows;
            s->rows = s->count > 0 ? (s->count - 1) / columns + 1 : 0;
            rows += s->rows;
        }
        const Rect viewport = ContentViewportRect();
        if (m_itemHeightProvider && rows > 0)
        {
            if (m_heightCacheDirty || !m_rowOffsets || rows != m_cachedRowCount || m_cachedWidth != viewport.width)
            {
                delete[] m_rowOffsets;
                m_rowOffsets = new double[static_cast<LKT::usize>(rows) + 1];
                m_cachedRowCount = m_rowOffsets ? rows : 0;
                if (m_rowOffsets)
                {
                    m_rowOffsets[0] = 0.0;
                    for (LKT::usize i = 0; i < m_sections.Count(); ++i)
                    {
                        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(i));
                        for (int row = 0; row < s->rows; ++row)
                        {
                            float height = 0.0f;
                            for (int col = 0; col < columns; ++col)
                            {
                                const int local = row * columns + col;
                                if (local >= s->count)
                                    break;
                                const int item = ItemAtDisplayIndex(s->firstDisplay + local);
                                float candidate = m_itemHeightProvider(*this, item, m_itemHeightContext);
                                // NaN, infinity and unreasonable values never enter prefix sums.
                                if (!(candidate >= 12.0f && candidate <= 65536.0f))
                                    candidate = EffectiveRowHeight();
                                height = LKT::Max(height, candidate);
                            }
                            const int index = s->rowFirst + row;
                            m_rowOffsets[index + 1] = m_rowOffsets[index] + static_cast<double>(height);
                        }
                    }
                }
                else
                    m_buildSucceeded = false;
            }
        }
        else
        {
            delete[] m_rowOffsets;
            m_rowOffsets = nullptr;
            m_cachedRowCount = 0;
        }
        m_cachedWidth = viewport.width;
        m_heightCacheDirty = false;
        double top = 0.0;
        for (LKT::usize i = 0; i < m_sections.Count(); ++i)
        {
            ListViewSectionData* s = static_cast<ListViewSectionData*>(m_sections.At(i));
            s->top = top;
            s->itemTop = top + (GroupLayoutActive() ? m_groupHeaderHeight : 0.0f);
            const double extent = m_rowOffsets ? m_rowOffsets[s->rowFirst + s->rows] - m_rowOffsets[s->rowFirst]
                                               : static_cast<double>(s->rows) * EffectiveRowHeight();
            s->height = (s->itemTop - s->top) + extent;
            top += s->height;
        }
        m_vertical.SetMetrics(viewport.height, static_cast<float>(top));
        m_horizontal.SetMetrics(viewport.width,
                                m_viewMode == ListViewMode::Details ? TotalColumnWidth() : viewport.width);
        SyncOverlay();
        m_layoutDirty = false;
        SnapSelectionIndicator();
        if (m_havePointer && !m_overlay.IsDragging())
            UpdateHover(m_pointer);
        QueueLoadMore();
    }

    void ListView::UpdateMetrics()
    {
        EnsureOrder();
    }

    void ListView::SyncOverlay() noexcept
    {
        m_overlay.SetBounds(ContentViewportRect());
    }

    int ListView::SectionAtDisplay(int displayIndex) const noexcept
    {
        if (displayIndex < 0 || displayIndex >= m_orderCount)
            return -1;
        int low = 0, high = static_cast<int>(m_sections.Count());
        while (low < high)
        {
            const int mid = low + (high - low) / 2;
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(mid));
            if (displayIndex >= s->firstDisplay + s->count)
                low = mid + 1;
            else
                high = mid;
        }
        return low < static_cast<int>(m_sections.Count()) ? low : -1;
    }

    int ListView::SectionAtOffset(double contentY) const noexcept
    {
        int low = 0, high = static_cast<int>(m_sections.Count());
        while (low < high)
        {
            const int mid = low + (high - low) / 2;
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(mid));
            if (contentY >= s->top + s->height)
                low = mid + 1;
            else
                high = mid;
        }
        return low < static_cast<int>(m_sections.Count()) ? low : -1;
    }

    double ListView::RowTop(int sectionIndex, int row) const noexcept
    {
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(sectionIndex));
        if (!s)
            return 0.0;
        return s->itemTop + (m_rowOffsets ? m_rowOffsets[s->rowFirst + row] - m_rowOffsets[s->rowFirst]
                                          : static_cast<double>(row) * EffectiveRowHeight());
    }

    float ListView::RowHeightAt(int sectionIndex, int row) const noexcept
    {
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(sectionIndex));
        if (!s || row < 0 || row >= s->rows)
            return 0.0f;
        return m_rowOffsets ? static_cast<float>(m_rowOffsets[s->rowFirst + row + 1] - m_rowOffsets[s->rowFirst + row])
                            : EffectiveRowHeight();
    }

    int ListView::RowAtOffset(int sectionIndex, double contentY) const noexcept
    {
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(sectionIndex));
        if (!s)
            return -1;
        if (!m_rowOffsets)
        {
            const double local = (contentY - s->itemTop) / EffectiveRowHeight();
            return local <= 0.0 ? 0 : (local >= s->rows ? s->rows : static_cast<int>(local));
        }
        int low = 0, high = s->rows;
        while (low < high)
        {
            const int mid = low + (high - low) / 2;
            if (RowTop(sectionIndex, mid + 1) <= contentY)
                low = mid + 1;
            else
                high = mid;
        }
        return low;
    }

    int ListView::StickySection(Rect* rect) const noexcept
    {
        if (!m_stickyGroupHeaders || !GroupLayoutActive())
            return -1;
        const int index = SectionAtOffset(m_vertical.Offset());
        if (index < 0)
            return -1;
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(index));
        if (s->top > m_vertical.Offset())
            return -1;
        const Rect viewport = ContentViewportRect();
        float y = viewport.y;
        if (index + 1 < static_cast<int>(m_sections.Count()))
        {
            const ListViewSectionData* next = static_cast<const ListViewSectionData*>(m_sections.At(index + 1));
            const float nextY = viewport.y + static_cast<float>(next->top - m_vertical.Offset());
            y = LKT::Min(y, nextY - m_groupHeaderHeight);
        }
        if (rect)
            *rect = {viewport.x, y, viewport.width, m_groupHeaderHeight};
        return index;
    }

    Rect ListView::ItemRectForDisplay(int displayIndex) const noexcept
    {
        const int section = SectionAtDisplay(displayIndex);
        if (section < 0)
            return {};
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
        const int local = displayIndex - s->firstDisplay;
        const int columns = LayoutColumnCount();
        const int row = local / columns;
        const Rect v = ContentViewportRect();
        const float y = v.y + static_cast<float>(RowTop(section, row) - m_vertical.Offset());
        const float height = RowHeightAt(section, row);
        if (UsesGridLayout())
        {
            const float cell = EffectiveCellWidth();
            const float left = v.x + LKT::Max(0.0f, (v.width - static_cast<float>(columns) * cell) * 0.5f);
            return {left + static_cast<float>(local % columns) * cell, y, cell, height};
        }
        return {v.x - (m_viewMode == ListViewMode::Details ? m_horizontal.Offset() : 0.0f),
                y,
                m_viewMode == ListViewMode::Details ? LKT::Max(v.width, TotalColumnWidth()) : v.width,
                height};
    }

    int ListView::DisplayIndexAtPoint(Point point) const noexcept
    {
        const Rect v = ContentViewportRect();
        if (!v.Contains(point))
            return -1;
        Rect sticky{};
        if (StickySection(&sticky) >= 0 && sticky.Contains(point))
            return -1;
        const double contentY = static_cast<double>(point.y - v.y) + m_vertical.Offset();
        const int section = SectionAtOffset(contentY);
        if (section < 0)
            return -1;
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
        if (contentY < s->itemTop)
            return -1;
        const int row = RowAtOffset(section, contentY);
        const int columns = LayoutColumnCount();
        int col = 0;
        if (UsesGridLayout())
        {
            const float cell = EffectiveCellWidth();
            const float used = static_cast<float>(columns) * cell;
            const float left = v.x + LKT::Max(0.0f, (v.width - used) * 0.5f);
            if (point.x < left || point.x >= left + used)
                return -1;
            col = static_cast<int>((point.x - left) / cell);
        }
        const int local = row * columns + col;
        return local >= 0 && local < s->count ? s->firstDisplay + local : -1;
    }

    int ListView::HeaderColumnAtPoint(Point point) const noexcept
    {
        const Rect v = ContentViewportRect();
        if (m_viewMode != ListViewMode::Details || point.y < v.y - m_headerHeight || point.y >= v.y || point.x < v.x ||
            point.x >= v.x + v.width)
            return -1;
        if (m_columns.IsEmpty())
            return 0;
        float x = v.x - m_horizontal.Offset();
        for (LKT::usize i = 0; i < m_columns.Count(); ++i)
        {
            const ListViewColumn* c = ColumnAt(i);
            if (point.x >= x && point.x < x + c->Width())
                return static_cast<int>(i);
            x += c->Width();
        }
        return -1;
    }

    int ListView::HitTestItem(Point point) const noexcept
    {
        if (m_overlay.IsInteractiveAt(point))
            return -1;
        return ItemAtDisplayIndex(DisplayIndexAtPoint(point));
    }

    Rect ListView::ItemBounds(int sourceIndex) const noexcept
    {
        return ItemRectForDisplay(DisplayIndexOfItem(sourceIndex));
    }

    int ListView::RealizedItemEstimate() const noexcept
    {
        int section = SectionAtOffset(m_vertical.Offset());
        if (section < 0)
            return 0;
        const double bottom = static_cast<double>(m_vertical.Offset()) + ContentViewportRect().height;
        int count = 0;
        const int columns = LayoutColumnCount();
        for (; section < static_cast<int>(m_sections.Count()); ++section)
        {
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
            if (s->top >= bottom)
                break;
            const int first = RowAtOffset(section, m_vertical.Offset());
            const int last = LKT::Min(s->rows, RowAtOffset(section, bottom) + 1);
            count += LKT::Max(0, LKT::Min(s->count, last * columns) - first * columns);
        }
        return count;
    }

    void ListView::SetVerticalOffset(float value)
    {
        if (!CheckAccess() || !(value >= 0.0f || value < 0.0f))
            return;
        EnsureOrder();
        if (m_vertical.SetOffset(value))
            OnScrolled();
        else
            QueueLoadMore();
    }

    void ListView::SetHorizontalOffset(float value)
    {
        if (!CheckAccess() || !(value >= 0.0f || value < 0.0f))
            return;
        EnsureOrder();
        if (m_horizontal.SetOffset(value))
            OnScrolled();
    }

    void ListView::OnScrolled()
    {
        if (m_havePointer && !m_overlay.IsDragging())
            UpdateHover(m_pointer);
        QueueLoadMore();
        InvalidateCursor();
        InvalidateVisual();
    }

    void ListView::ScrollToIndex(int sourceIndex, ListViewScrollAlignment alignment)
    {
        if (!CheckAccess())
            return;
        EnsureOrder();
        const int display = DisplayIndexOfItem(sourceIndex);
        if (display < 0)
            return;
        const int section = SectionAtDisplay(display);
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
        const int row = (display - s->firstDisplay) / LayoutColumnCount();
        const double top = RowTop(section, row);
        const float height = RowHeightAt(section, row);
        const Rect v = ContentViewportRect();
        const float inset =
            m_stickyGroupHeaders && GroupLayoutActive() ? LKT::Min(m_groupHeaderHeight, v.height) : 0.0f;
        double offset = m_vertical.Offset();
        if (alignment == ListViewScrollAlignment::Start)
            offset = top - inset;
        else if (alignment == ListViewScrollAlignment::Center)
            offset = top - inset - (v.height - inset - height) * 0.5;
        else if (alignment == ListViewScrollAlignment::End)
            offset = top + height - v.height;
        else if (top < offset + inset || height > v.height - inset)
            offset = top - inset;
        else if (top + height > offset + v.height)
            offset = top + height - v.height;
        if (m_vertical.SetOffset(static_cast<float>(offset)))
            OnScrolled();
    }

    void ListView::ScrollToGroup(const LKT::String& groupKey, ListViewScrollAlignment alignment)
    {
        if (!CheckAccess())
            return;
        EnsureOrder();
        if (!GroupLayoutActive())
            return;
        for (LKT::usize i = 0; i < m_sections.Count(); ++i)
        {
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(i));
            if (m_groupNames[static_cast<LKT::usize>(s->group)] != groupKey)
                continue;
            double target = s->top;
            const float view = ContentViewportRect().height;
            if (alignment == ListViewScrollAlignment::Center)
                target -= (view - m_groupHeaderHeight) * 0.5;
            else if (alignment == ListViewScrollAlignment::End)
                target += m_groupHeaderHeight - view;
            else if (alignment == ListViewScrollAlignment::Auto && target >= m_vertical.Offset() &&
                     target + m_groupHeaderHeight <= m_vertical.Offset() + view)
                return;
            SetVerticalOffset(static_cast<float>(target));
            return;
        }
    }

    void ListView::EnsureSelectionVisible()
    {
        ScrollToIndex(m_selectedItem, ListViewScrollAlignment::Auto);
    }

    Size ListView::MeasureOverride(const Size& availableSize)
    {
        if (m_viewMode == ListViewMode::List && m_listLayout == ListViewListLayout::SingleColumn)
        {
            const float content =
                static_cast<float>(LKT::Min(ItemCount(), 8)) * m_rowHeight + m_padding.top + m_padding.bottom;
            return {LKT::Min(availableSize.width, 220.0f), LKT::Min(availableSize.height, LKT::Max(38.0f, content))};
        }
        return {LKT::Min(availableSize.width, 760.0f), LKT::Min(availableSize.height, 420.0f)};
    }

    void ListView::ArrangeOverride(const Size&)
    {
        m_layoutDirty = true;
        EnsureOrder();
    }

    bool ListView::GetItemTextInternal(int itemIndex, int subItem, LKT::String& text) const
    {
        text.Clear();
        if (itemIndex < 0 || itemIndex >= ItemCount() || subItem < 0)
            return false;
        if (m_source)
            return m_source->GetItemText(itemIndex, subItem, text);
        if (static_cast<LKT::usize>(itemIndex) >= m_items.Count())
            return false;
        const ListViewItemData* item =
            static_cast<const ListViewItemData*>(m_items.At(static_cast<LKT::usize>(itemIndex)));
        if (!item || static_cast<LKT::usize>(subItem) >= item->texts.Count())
            return false;
        text = item->texts[static_cast<LKT::usize>(subItem)];
        return true;
    }

    bool ListView::GetItemIconInternal(int itemIndex, LKT::String& iconName) const
    {
        iconName.Clear();
        if (itemIndex < 0 || itemIndex >= ItemCount())
            return false;
        if (m_source)
            return m_source->GetItemIcon(itemIndex, iconName);
        if (static_cast<LKT::usize>(itemIndex) >= m_items.Count())
            return false;
        const ListViewItemData* item =
            static_cast<const ListViewItemData*>(m_items.At(static_cast<LKT::usize>(itemIndex)));
        if (!item || item->icon.IsEmpty())
            return false;
        iconName = item->icon;
        return true;
    }

    bool ListView::GetItemDescriptionInternal(int itemIndex, LKT::String& text) const
    {
        text.Clear();
        if (itemIndex < 0 || itemIndex >= ItemCount())
            return false;
        if (m_source)
            return m_source->GetItemDescription(itemIndex, text);
        return GetItemTextInternal(itemIndex, 1, text);
    }

    void ListView::SetSelectionVisualEnabled(bool value) noexcept
    {
        if (!CheckAccess() || m_selectionVisualEnabled == value)
            return;
        m_selectionVisualEnabled = value;
        m_selectionAnimating = false;
        SnapSelectionIndicator();
        UpdateTickRegistration();
        InvalidateVisual();
    }

    void ListView::SetSelectionAnimationEnabled(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_selectionAnimationEnabled = value;
        if (!value)
            SnapSelectionIndicator();
        UpdateTickRegistration();
        InvalidateVisual();
    }

    void ListView::SetSelectionIndicatorY(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_selectionY = value;
        InvalidateAnimationVisual();
    }

    void ListView::SnapSelectionIndicator() noexcept
    {
        m_selectionAnimating = false;
        m_selectionValid = false;
        const int display = DisplayIndexOfItem(m_selectedItem);
        const int section = SectionAtDisplay(display);
        if (section >= 0 && m_selectionVisualEnabled)
        {
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
            const int row = (display - s->firstDisplay) / LayoutColumnCount();
            m_selectionY = m_selectionTargetY = RowTop(section, row);
            m_selectionHeight = m_selectionTargetHeight = RowHeightAt(section, row);
            m_selectionValid = true;
        }
        UpdateTickRegistration();
    }

    void ListView::SetSelectedIndex(int itemIndex)
    {
        if (!CheckAccess())
            return;
        if (itemIndex < 0 || itemIndex >= ItemCount())
            itemIndex = -1;
        if (m_selectedItem == itemIndex)
            return;
        EnsureOrder();
        const int old = m_selectedItem;
        const double from = m_selectionY;
        const float fromHeight = m_selectionHeight;
        const bool hadIndicator = m_selectionValid;
        m_selectedItem = itemIndex;
        EnsureSelectionVisible();
        SnapSelectionIndicator();
        double distance = m_selectionY - from;
        if (distance < 0.0)
            distance = -distance;
        if (m_selectionValid && hadIndicator && old >= 0 && !UsesGridLayout() && m_selectionAnimationEnabled &&
            OwningWindow() && WasRenderedInCurrentWindowPass() && distance > 0.01 &&
            distance < static_cast<double>(ContentViewportRect().height) * 2.0)
        {
            m_selectionFromY = from;
            m_selectionFromHeight = fromHeight;
            m_selectionY = from;
            m_selectionHeight = fromHeight;
            m_selectionEpoch = ::GetTickCount64();
            m_selectionAnimating = true;
            UpdateTickRegistration();
        }
        InvalidateVisual();
        NotifyPropertyChanged(L"SelectedIndex");
        NotifyPropertyChanged(L"SelectedItem");
        if (m_selectionChanged)
            m_selectionChanged(*this, old, m_selectedItem, m_selectionContext);
    }

    void ListView::SetStickyGroupHeaders(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_stickyGroupHeaders = value;
        if (m_havePointer)
            UpdateHover(m_pointer);
        InvalidateCursor();
        InvalidateVisual();
    }

    void ListView::SetDragSortEnabled(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_dragSortEnabled = value;
            if (!value)
                CancelDrag();
        }
    }

    void ListView::SetHasMoreItems(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_hasMoreItems = value;
        if (!value)
        {
            m_loadMorePending = m_loadMoreLatched = false;
            UpdateTickRegistration();
        }
        else
            QueueLoadMore();
    }

    void ListView::SetLoadMoreThreshold(float value) noexcept
    {
        if (CheckAccess())
        {
            m_loadMoreThreshold = value >= 0.0f ? value : 0.0f;
            QueueLoadMore();
        }
    }

    void ListView::CompleteLoadMore() noexcept
    {
        if (CheckAccess())
        {
            m_loadMoreLatched = false;
            QueueLoadMore();
        }
    }

    void ListView::SetLoadMoreRequestedHandler(LoadMoreRequestedHandler handler, void* context) noexcept
    {
        if (!CheckAccess())
            return;
        m_loadMoreRequested = handler;
        m_loadMoreContext = context;
        if (!handler)
        {
            m_loadMorePending = false;
            UpdateTickRegistration();
        }
        else
            QueueLoadMore();
    }

    void ListView::QueueLoadMore() noexcept
    {
        if (!m_hasMoreItems || !m_loadMoreRequested || m_loadMoreLatched || m_orderDirty || m_updateDepth > 0 ||
            !OwningWindow() || !WasRenderedInCurrentWindowPass())
            return;
        const float remaining = m_vertical.Extent() - m_vertical.Offset() - m_vertical.Viewport();
        m_loadMorePending = remaining <= m_loadMoreThreshold;
        UpdateTickRegistration();
    }

    void ListView::UpdateTickRegistration() noexcept
    {
        Window* owner = OwningWindow();
        const bool needed = m_selectionAnimating || m_dragActive || m_loadMorePending;
        if (owner && needed && !m_tickRegistered)
        {
            owner->RegisterAnimationClient(this);
            m_tickRegistered = true;
        }
        else if ((!needed || !owner) && m_tickRegistered)
        {
            if (owner)
                owner->UnregisterAnimationClient(this);
            m_tickRegistered = false;
        }
    }

    void ListView::AttachToWindow(Window* window)
    {
        if (OwningWindow() && m_tickRegistered)
            OwningWindow()->UnregisterAnimationClient(this);
        m_tickRegistered = false;
        Control::AttachToWindow(window);
        UpdateTickRegistration();
    }

    void ListView::OnMasterAnimationTick(unsigned long long now)
    {
        if (m_selectionAnimating)
        {
            const float t = LKT::Clamp(static_cast<float>(now - m_selectionEpoch) / 180.0f, 0.0f, 1.0f);
            const float ease = 1.0f - (1.0f - t) * (1.0f - t);
            m_selectionY = m_selectionFromY + (m_selectionTargetY - m_selectionFromY) * ease;
            m_selectionHeight = m_selectionFromHeight + (m_selectionTargetHeight - m_selectionFromHeight) * ease;
            if (t >= 1.0f)
                m_selectionAnimating = false;
            InvalidateAnimationVisual();
        }
        // Edge autoscroll is part of the same master clock, and only runs during a real drag.
        if (m_dragActive && now - m_lastDragTick >= 30 && WasRenderedInCurrentWindowPass())
        {
            m_lastDragTick = now;
            const Rect v = ContentViewportRect();
            const float inset = m_stickyGroupHeaders && GroupLayoutActive() ? m_groupHeaderHeight : 0.0f;
            float step = 0.0f;
            if (m_pointer.y < v.y + inset + 18.0f)
                step = -m_rowHeight;
            else if (m_pointer.y >= v.y + v.height - 18.0f)
                step = m_rowHeight;
            if (step != 0.0f && m_vertical.ScrollBy(step))
            {
                const Point p{LKT::Clamp(m_pointer.x, v.x + 1.0f, v.x + LKT::Max(1.0f, v.width - 1.0f)),
                              LKT::Clamp(m_pointer.y, v.y + inset + 1.0f, v.y + LKT::Max(1.0f, v.height - 1.0f))};
                const int display = DisplayIndexAtPoint(p);
                if (display >= 0)
                    m_dragTarget = display;
                OnScrolled();
            }
        }
        const bool load = m_loadMorePending && m_hasMoreItems && !m_loadMoreLatched && m_loadMoreRequested &&
                          WasRenderedInCurrentWindowPass();
        m_loadMorePending = false;
        if (load)
            m_loadMoreLatched = true;
        UpdateTickRegistration();
        // Invoking user code after render/layout has unwound prevents cache invalidation
        // during the row loop. The latch also prevents recursive synchronous load storms.
        if (load)
            m_loadMoreRequested(*this, m_loadMoreContext);
    }

    void ListView::CancelDrag() noexcept
    {
        m_pressedItem = m_pressedHeader = m_dragTarget = -1;
        m_dragActive = false;
        m_lastDragTick = 0;
        m_overlay.OnMouseUp();
        UpdateTickRegistration();
    }

    void ListView::OnMouseCaptureLost()
    {
        CancelDrag();
        InvalidateVisual();
        InvalidateCursor();
    }

    void ListView::UpdateHover(Point point)
    {
        const int header = HeaderColumnAtPoint(point);
        const int item = header < 0 ? HitTestItem(point) : -1;
        if (m_hoverHeader == header && m_hoveredItem == item)
            return;
        m_hoverHeader = header;
        m_hoveredItem = item;
        InvalidateVisual();
        InvalidateCursor();
    }

    void ListView::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        if (!value)
        {
            m_hoveredItem = m_hoverHeader = -1;
            if (!m_dragActive)
                m_havePointer = false;
        }
        InvalidateVisual();
    }

    void ListView::OnMouseMove(MouseEventArgs& args)
    {
        EnsureOrder();
        m_pointer = args.position;
        m_havePointer = true;
        if (m_overlay.IsDragging())
        {
            if (m_overlay.OnMouseMove(args.position))
                OnScrolled();
            args.handled = true;
            return;
        }
        UpdateHover(args.position);
        if (m_dragSortEnabled && m_pressedItem >= 0 && m_sortDirection == ListViewSortDirection::None)
        {
            const float dx = args.position.x - m_dragStart.x, dy = args.position.y - m_dragStart.y;
            if (!m_dragActive && (dx > 4.0f || dx < -4.0f || dy > 4.0f || dy < -4.0f))
            {
                m_dragActive = true;
                UpdateTickRegistration();
            }
            if (m_dragActive)
            {
                const int target = DisplayIndexAtPoint(args.position);
                if (target != m_dragTarget)
                {
                    m_dragTarget = target;
                    InvalidateVisual();
                }
                args.handled = true;
            }
        }
    }

    void ListView::OnMouseDown(MouseEventArgs& args)
    {
        if (Focusable())
            Focus();
        EnsureOrder();
        SyncOverlay();
        CancelDrag();
        m_pointer = args.position;
        m_havePointer = true;
        m_overlay.SetPointerWithin(true);
        if (m_overlay.OnMouseDown(args.position))
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        m_pressedHeader = HeaderColumnAtPoint(args.position);
        m_pressedItem = m_pressedHeader >= 0 ? -1 : HitTestItem(args.position);
        m_dragStart = args.position;
        args.handled = true;
        InvalidateVisual();
        if (m_pressedItem >= 0)
            SetSelectedIndex(m_pressedItem);
    }

    void ListView::OnMouseUp(MouseEventArgs& args)
    {
        EnsureOrder();
        const int pressed = m_pressedItem, header = m_pressedHeader;
        const bool drag = m_dragActive, scroll = m_overlay.IsDragging();
        const int target = DisplayIndexAtPoint(args.position);
        const int item = HitTestItem(args.position);
        CancelDrag();
        args.handled = true;
        InvalidateVisual();
        QueueLoadMore();
        if (scroll)
            return;
        if (header >= 0)
        {
            if (HeaderColumnAtPoint(args.position) != header)
                return;
            const ListViewSortDirection direction =
                m_sortColumn == header && m_sortDirection == ListViewSortDirection::Ascending
                    ? ListViewSortDirection::Descending
                    : ListViewSortDirection::Ascending;
            SetSort(header, direction, m_compareHandler, m_compareContext);
            if (m_columnClick)
                m_columnClick(*this, header, m_columnClickContext);
            return;
        }
        if (drag)
        {
            if (target >= 0)
                MoveItem(DisplayIndexOfItem(pressed), target);
            return;
        }
        if (item >= 0 && item == pressed)
            InvokeItem(item);
    }

    void ListView::OnMouseDoubleClick(MouseEventArgs& args)
    {
        EnsureOrder();
        const int item = HitTestItem(args.position);
        if (item < 0)
            return;
        args.handled = true;
        // The preceding mouse-down already selected the item in the ordinary path.
        if (m_itemDoubleClick)
            m_itemDoubleClick(*this, item, m_itemDoubleClickContext);
    }

    void ListView::OnMouseWheel(MouseWheelEventArgs& args)
    {
        EnsureOrder();
        const float wheel = static_cast<float>(args.delta) / 120.0f;
        bool changed;
        if (m_viewMode == ListViewMode::Details && (::GetKeyState(VK_SHIFT) & 0x8000) != 0)
            changed = m_horizontal.ScrollBy(-wheel * 64.0f);
        else
            changed = m_vertical.ScrollBy(-wheel * EffectiveRowHeight() * 3.0f);
        m_overlay.SetPointerWithin(true);
        if (changed)
        {
            args.handled = true;
            OnScrolled();
        }
        // At a boundary allow a containing ScrollViewer to consume the wheel.
    }

    void ListView::InvokeItem(int sourceIndex)
    {
        if (sourceIndex < 0 || sourceIndex >= ItemCount())
            return;
        if (m_itemInvoked)
        {
            LKT::String value;
            GetItemTextInternal(sourceIndex, 0, value);
            m_itemInvoked(*this, sourceIndex, value, m_itemInvokedContext);
        }
        else if (m_itemClick)
            m_itemClick(*this, sourceIndex, m_itemClickContext);
    }

    void ListView::ActivateDisplayIndex(int displayIndex, bool invokeClick)
    {
        const int item = ItemAtDisplayIndex(displayIndex);
        if (item < 0)
            return;
        // Invoke does not re-enter SelectionChanged for an already highlighted item.
        if (invokeClick)
        {
            InvokeItem(item);
            return;
        }
        SetSelectedIndex(item);
    }

    void ListView::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_ESCAPE && m_dragActive)
        {
            CancelDrag();
            InvalidateVisual();
            args.handled = true;
            return;
        }
        EnsureOrder();
        if (m_orderCount <= 0)
            return;
        const bool none = m_selectedItem < 0;
        int display = DisplayIndexOfItem(m_selectedItem);
        if (display < 0)
            display = 0;
        int next = display;
        const int columns = LayoutColumnCount();
        switch (args.virtualKey)
        {
            case VK_LEFT:
                if (!UsesGridLayout())
                    return;
                next = display - 1;
                break;
            case VK_RIGHT:
                if (!UsesGridLayout())
                    return;
                next = display + 1;
                break;
            case VK_UP:
                next = none ? 0 : display - columns;
                break;
            case VK_DOWN:
                next = none ? 0 : display + columns;
                break;
            case VK_HOME:
                next = 0;
                break;
            case VK_END:
                next = m_orderCount - 1;
                break;
            case VK_PRIOR:
            case VK_NEXT:
            {
                const Rect old = ItemRectForDisplay(display);
                const float step =
                    LKT::Max(m_rowHeight,
                             ContentViewportRect().height -
                                 (m_stickyGroupHeaders && GroupLayoutActive() ? m_groupHeaderHeight : 0.0f));
                const double y = static_cast<double>(old.y - ContentViewportRect().y) + m_vertical.Offset() +
                                 (args.virtualKey == VK_NEXT ? step : -step);
                const int section = SectionAtOffset(y);
                if (section < 0)
                    next = args.virtualKey == VK_NEXT ? m_orderCount - 1 : 0;
                else
                {
                    const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
                    const int row = LKT::Min(s->rows - 1, RowAtOffset(section, y));
                    next = s->firstDisplay + LKT::Min(s->count - 1, row * columns);
                }
                break;
            }
            case VK_RETURN:
            case VK_SPACE:
                args.handled = true;
                if (!none)
                    InvokeItem(m_selectedItem);
                return;
            default:
                return;
        }
        next = LKT::Clamp(next, 0, m_orderCount - 1);
        args.handled = true;
        ActivateDisplayIndex(next, false);
    }

    void ListView::DrawItem(RenderContext& context,
                            int displayIndex,
                            const Rect& rect,
                            const Color& text,
                            const Color& muted,
                            const Color& border)
    {
        const int itemIndex = ItemAtDisplayIndex(displayIndex);
        if (itemIndex < 0)
            return;
        LKT::String title;
        LKT::String iconName;
        GetItemTextInternal(itemIndex, 0, title);
        const bool hasIcon = GetItemIconInternal(itemIndex, iconName) && !iconName.IsEmpty();
        if (m_viewMode == ListViewMode::List && m_listLayout == ListViewListLayout::SingleColumn)
        {
            float x = rect.x + 10.0f;
            if (hasIcon)
            {
                Icon::DrawNamed(context, iconName, {x, rect.y + (rect.height - 18.0f) * 0.5f, 18.0f, 18.0f}, muted);
                x += 26.0f;
            }
            context.DrawText(title,
                             {x, rect.y, LKT::Max(0.0f, rect.x + rect.width - x - 10.0f), rect.height},
                             m_fontSize,
                             text,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            return;
        }
        if (!hasIcon)
            iconName = L"File";

        if (m_viewMode == ListViewMode::Icon)
        {
            const float icon = LKT::Min(m_iconSize, rect.height * 0.56f);
            const Rect iconRect{rect.x + (rect.width - icon) * 0.5f, rect.y + 8.0f, icon, icon};
            Icon::DrawNamed(context, iconName, iconRect, ResolveThemeColor(ThemeColorRole::Accent, text));
            const Rect label{rect.x + 6.0f,
                             iconRect.y + iconRect.height + 4.0f,
                             LKT::Max(0.0f, rect.width - 12.0f),
                             LKT::Max(0.0f, rect.y + rect.height - iconRect.y - iconRect.height - 6.0f)};
            context.DrawTextEx(
                title, label, m_fontSize, text, true, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            return;
        }

        if (m_viewMode == ListViewMode::Details)
        {
            if (m_columns.IsEmpty())
            {
                Rect textRect = rect;
                textRect.x += 30.0f;
                textRect.width = LKT::Max(0.0f, textRect.width - 38.0f);
                Icon::DrawNamed(
                    context, iconName, {rect.x + 7.0f, rect.y + (rect.height - 16.0f) * 0.5f, 16.0f, 16.0f}, muted);
                context.DrawText(title,
                                 textRect,
                                 m_fontSize,
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                return;
            }
            float x = rect.x;
            LKT::String cellText;
            for (LKT::usize columnIndex = 0; columnIndex < m_columns.Count(); ++columnIndex)
            {
                const ListViewColumn* column = static_cast<const ListViewColumn*>(m_columns.At(columnIndex));
                if (!column)
                    continue;
                const Rect cell{x, rect.y, column->Width(), rect.height};
                context.PushClip(cell);
                if (columnIndex == 0)
                {
                    Icon::DrawNamed(
                        context, iconName, {cell.x + 7.0f, cell.y + (cell.height - 16.0f) * 0.5f, 16.0f, 16.0f}, muted);
                    GetItemTextInternal(itemIndex, 0, cellText);
                    context.DrawText(cellText,
                                     {cell.x + 30.0f, cell.y, LKT::Max(0.0f, cell.width - 36.0f), cell.height},
                                     m_fontSize,
                                     text,
                                     DWRITE_TEXT_ALIGNMENT_LEADING,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                }
                else
                {
                    cellText.Clear();
                    GetItemTextInternal(itemIndex, static_cast<int>(columnIndex), cellText);
                    context.DrawText(cellText,
                                     {cell.x + 8.0f, cell.y, LKT::Max(0.0f, cell.width - 16.0f), cell.height},
                                     m_fontSize,
                                     text,
                                     DWRITE_TEXT_ALIGNMENT_LEADING,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                }
                if (m_gridLines)
                    context.DrawLine(
                        {cell.x + cell.width, cell.y}, {cell.x + cell.width, cell.y + cell.height}, border, 1.0f);
                context.PopClip();
                x += column->Width();
            }
            if (m_gridLines)
                context.DrawLine(
                    {rect.x, rect.y + rect.height}, {rect.x + rect.width, rect.y + rect.height}, border, 1.0f);
            return;
        }

        const float icon = m_viewMode == ListViewMode::List ? 18.0f : LKT::Min(m_iconSize, rect.height - 16.0f);
        const Rect iconRect{rect.x + 10.0f, rect.y + (rect.height - icon) * 0.5f, icon, icon};
        Icon::DrawNamed(context, iconName, iconRect, ResolveThemeColor(ThemeColorRole::Accent, text));
        const float textLeft = iconRect.x + iconRect.width + 12.0f;
        if (m_viewMode == ListViewMode::List)
        {
            context.DrawText(title,
                             {textLeft, rect.y, LKT::Max(0.0f, rect.x + rect.width - textLeft - 10.0f), rect.height},
                             m_fontSize,
                             text,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        else if (m_viewMode == ListViewMode::Tile)
        {
            LKT::String secondary;
            GetItemTextInternal(itemIndex, 1, secondary);
            context.DrawText(title,
                             {textLeft, rect.y + 8.0f, LKT::Max(0.0f, rect.width - (textLeft - rect.x) - 10.0f), 26.0f},
                             m_fontSize + 1.0f,
                             text,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            context.DrawText(
                secondary,
                {textLeft, rect.y + 32.0f, LKT::Max(0.0f, rect.width - (textLeft - rect.x) - 10.0f), 24.0f},
                m_fontSize - 1.0f,
                muted,
                DWRITE_TEXT_ALIGNMENT_LEADING,
                DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        else
        {
            LKT::String description;
            LKT::String metadata;
            GetItemDescriptionInternal(itemIndex, description);
            GetItemTextInternal(itemIndex, 2, metadata);
            context.DrawText(
                title,
                {textLeft, rect.y + 7.0f, LKT::Max(0.0f, rect.width - (textLeft - rect.x) - 150.0f), 25.0f},
                m_fontSize + 1.0f,
                text,
                DWRITE_TEXT_ALIGNMENT_LEADING,
                DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            context.DrawTextEx(
                description,
                {textLeft, rect.y + 31.0f, LKT::Max(0.0f, rect.width - (textLeft - rect.x) - 20.0f), 44.0f},
                m_fontSize - 1.0f,
                muted,
                true,
                DWRITE_TEXT_ALIGNMENT_LEADING,
                DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            if (!metadata.IsEmpty())
                context.DrawText(metadata,
                                 {rect.x + rect.width - 140.0f, rect.y + 7.0f, 128.0f, 25.0f},
                                 m_fontSize - 1.0f,
                                 muted,
                                 DWRITE_TEXT_ALIGNMENT_TRAILING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    void ListView::DrawDetailsHeader(RenderContext& context,
                                     const Color& text,
                                     const Color& surfaceHover,
                                     const Color& selection,
                                     const Color& border)
    {
        if (m_viewMode != ListViewMode::Details)
            return;
        const Rect viewport = ContentViewportRect();
        const Rect header{viewport.x, viewport.y - m_headerHeight, viewport.width, m_headerHeight};
        context.FillRectangle(header, surfaceHover);
        if (m_columns.IsEmpty())
        {
            context.DrawText(LKT::String(L"Name"),
                             {header.x + 8.0f, header.y, header.width - 16.0f, header.height},
                             m_fontSize,
                             text,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        else
        {
            float x = header.x - m_horizontal.Offset();
            for (LKT::usize i = 0; i < m_columns.Count(); ++i)
            {
                const ListViewColumn* column = static_cast<const ListViewColumn*>(m_columns.At(i));
                if (!column)
                    continue;
                const Rect cell{x, header.y, column->Width(), m_headerHeight};
                context.PushClip(cell);
                if (static_cast<int>(i) == m_pressedHeader)
                    context.FillRectangle(cell, selection);
                else if (static_cast<int>(i) == m_hoverHeader)
                    context.FillRectangle(cell, surfaceHover);
                float reserve = (static_cast<int>(i) == m_sortColumn && m_sortDirection != ListViewSortDirection::None)
                                    ? 22.0f
                                    : 0.0f;
                context.DrawText(column->Header(),
                                 {cell.x + 8.0f, cell.y, LKT::Max(0.0f, cell.width - 16.0f - reserve), cell.height},
                                 m_fontSize,
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                if (reserve > 0.0f)
                {
                    const wchar_t* icon = m_sortDirection == ListViewSortDirection::Ascending ? L"Up" : L"Down";
                    Icon::DrawNamed(context,
                                    icon,
                                    {cell.x + cell.width - 19.0f, cell.y + (cell.height - 12.0f) * 0.5f, 12.0f, 12.0f},
                                    text);
                }
                context.DrawLine(
                    {cell.x + cell.width, cell.y}, {cell.x + cell.width, cell.y + cell.height}, border, 1.0f);
                context.PopClip();
                x += column->Width();
            }
        }
        context.DrawLine(
            {header.x, header.y + header.height}, {header.x + header.width, header.y + header.height}, border, 1.0f);
    }

    void ListView::DrawGroupHeader(RenderContext& context, int sectionIndex, const Rect& rect)
    {
        const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(sectionIndex));
        if (!s || s->group < 0)
            return;
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, EffectiveForeground());
        const Color back{surface.r * 0.88f + accent.r * 0.12f,
                         surface.g * 0.88f + accent.g * 0.12f,
                         surface.b * 0.88f + accent.b * 0.12f,
                         1.0f};
        context.PushClip(rect);
        context.FillRectangle(rect, back);
        context.DrawText(m_groupNames[static_cast<LKT::usize>(s->group)],
                         {rect.x + 12.0f, rect.y, LKT::Max(0.0f, rect.width - 24.0f), rect.height},
                         m_fontSize,
                         accent,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        Color separator = ResolveThemeColor(ThemeColorRole::Border, accent);
        separator.a *= 0.5f;
        context.DrawLine(
            {rect.x, rect.y + rect.height - 0.5f}, {rect.x + rect.width, rect.y + rect.height - 0.5f}, separator, 1.0f);
        context.PopClip();
    }

    void ListView::DrawVisibleItem(
        RenderContext& context, int display, const Rect& r, const Color& text, const Color& muted, const Color& border)
    {
        if (!context.IsRectVisible(r))
            return;
        const int item = ItemAtDisplayIndex(display);
        if (item < 0)
            return;
        ++m_realizedItems;
        if (m_firstRealized < 0)
            m_firstRealized = item;
        context.PushClip(r);
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color selection = ResolveThemeColor(ThemeColorRole::Selection, hover);
        if (m_selectionVisualEnabled && m_selectedItem == item && UsesGridLayout())
            context.FillRoundedRectangle(r, 5.0f, selection);
        else if (m_hoveredItem == item && (!m_selectionVisualEnabled || item != m_selectedItem))
            context.FillRectangle(r, hover);
        else if (m_alternatingRows && (display & 1) && item != m_selectedItem)
        {
            Color alt = hover;
            alt.a *= 0.28f;
            context.FillRectangle(r, alt);
        }
        if (m_pressedItem == item && m_hoveredItem == item && !m_dragActive)
        {
            Color pressed = selection;
            pressed.a *= 0.65f;
            context.FillRectangle(r, pressed);
        }

        LKT::String label;
        if (m_itemMarked || m_itemRender)
            GetItemTextInternal(item, 0, label);
        const bool marked = m_itemMarked && m_itemMarked(*this, item, label, m_itemMarkedContext);
        if (marked)
        {
            Color fill = selection;
            fill.a = LKT::Max(0.45f, fill.a);
            context.FillRectangle(r, fill);
        }
        Rect content = r;
        const bool markLane =
            m_itemMarked && m_viewMode == ListViewMode::List && m_listLayout == ListViewListLayout::SingleColumn;
        if (markLane)
        {
            content.x += 24.0f;
            content.width = LKT::Max(0.0f, content.width - 24.0f);
        }
        if (m_itemRender)
            m_itemRender(*this, context, item, label, content, m_itemRenderContext);
        else
            DrawItem(context, display, content, text, muted, border);
        if (marked)
        {
            const Rect check{markLane ? r.x + 6.0f : r.x + LKT::Max(0.0f, r.width - 22.0f),
                             r.y + (r.height - 16.0f) * 0.5f,
                             16.0f,
                             16.0f};
            Icon::DrawNamed(context, L"Check", check, ResolveThemeColor(ThemeColorRole::Accent, text));
        }
        context.PopClip();
    }

    void ListView::OnRender(RenderContext& context)
    {
        EnsureOrder();
        m_realizedItems = 0;
        m_firstRealized = -1;
        const Rect viewport = ContentViewportRect();
        const Color text = EffectiveForeground();
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, text);
        const Color border = ResolveThemeColor(ThemeColorRole::Border, muted);
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, border);
        const Color selection = ResolveThemeColor(ThemeColorRole::Selection, hover);
        context.PushClip(viewport);
        Rect sticky{};
        const int stickyIndex = StickySection(&sticky);
        Rect rowClip = viewport;
        if (stickyIndex >= 0)
        {
            rowClip.y = LKT::Max(viewport.y, sticky.y + sticky.height);
            rowClip.height = LKT::Max(0.0f, viewport.y + viewport.height - rowClip.y);
        }
        context.PushClip(rowClip);
        if (!UsesGridLayout() && m_selectionValid && m_selectionVisualEnabled)
        {
            const Rect indicator{viewport.x,
                                 viewport.y + static_cast<float>(m_selectionY - m_vertical.Offset()),
                                 viewport.width,
                                 m_selectionHeight};
            if (context.IsRectVisible(indicator))
                context.FillRoundedRectangle(indicator, 5.0f, selection);
        }
        context.PopClip();
        const int columns = LayoutColumnCount();
        int section = SectionAtOffset(m_vertical.Offset());
        const double bottom = static_cast<double>(m_vertical.Offset()) + viewport.height;
        for (; section >= 0 && section < static_cast<int>(m_sections.Count()); ++section)
        {
            const ListViewSectionData* s = static_cast<const ListViewSectionData*>(m_sections.At(section));
            if (s->top >= bottom)
                break;
            if (GroupLayoutActive() && section != stickyIndex)
            {
                const Rect gr{viewport.x,
                              viewport.y + static_cast<float>(s->top - m_vertical.Offset()),
                              viewport.width,
                              m_groupHeaderHeight};
                if (context.IsRectVisible(gr))
                    DrawGroupHeader(context, section, gr);
            }
            context.PushClip(rowClip);
            const int first = RowAtOffset(section, static_cast<double>(m_vertical.Offset()) + rowClip.y - viewport.y);
            const int last = LKT::Min(s->rows, RowAtOffset(section, bottom) + 1);
            for (int row = first; row < last; ++row)
            {
                for (int col = 0; col < columns; ++col)
                {
                    const int local = row * columns + col;
                    if (local >= s->count)
                        break;
                    const int display = s->firstDisplay + local;
                    const Rect r = ItemRectForDisplay(display);
                    if (RectIntersects(r, rowClip))
                        DrawVisibleItem(context, display, r, text, muted, border);
                }
            }
            if (m_dragActive && m_dragTarget >= s->firstDisplay && m_dragTarget < s->firstDisplay + s->count)
            {
                const Rect r = ItemRectForDisplay(m_dragTarget);
                const bool allowed =
                    !GroupLayoutActive() || SectionAtDisplay(DisplayIndexOfItem(m_pressedItem)) == section;
                if (allowed && context.IsRectVisible(r))
                    context.DrawRoundedRectangle(r, 4.0f, ResolveThemeColor(ThemeColorRole::Focus, text), 2.0f);
            }
            context.PopClip();
        }
        if (stickyIndex >= 0)
            DrawGroupHeader(context, stickyIndex, sticky);
        context.PopClip();
        const Rect headerClip{viewport.x, viewport.y - m_headerHeight, viewport.width, m_headerHeight};
        if (m_viewMode == ListViewMode::Details)
        {
            context.PushClip(headerClip);
            DrawDetailsHeader(context, text, hover, selection, border);
            context.PopClip();
        }
        Color track = border;
        track.a *= 0.28f;
        Color thumb = muted;
        thumb.a *= 0.78f;
        m_overlay.Draw(context, track, thumb);
        QueueLoadMore();
    }

    CursorKind ListView::QueryCursor(Point point) const noexcept
    {
        if (m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point))
            return CursorKind::Hand;
        if (HeaderColumnAtPoint(point) >= 0 || DisplayIndexAtPoint(point) >= 0)
            return CursorKind::Hand;
        return CursorKind::Arrow;
    }

}
