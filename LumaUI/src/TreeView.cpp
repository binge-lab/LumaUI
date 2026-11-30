#include <LumaUI/UI/TreeView.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <cwchar>

namespace LUI
{
    TreeView::TreeView()
    {
        SetFocusable(true);
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetPadding(Thickness(4.0f));
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        m_overlay.SetStates(nullptr, &m_scroll);
    }

    TreeView::~TreeView()
    {
        if (m_ownsSource)
            delete m_source;
        m_source = nullptr;
        m_ownsSource = false;
        ResetVirtualStorage();
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
            delete static_cast<TreeNode*>(m_nodes.At(i));
        m_nodes.Clear();
    }

    void TreeView::ResetVirtualStorage()
    {
        delete[] m_virtualState;
        m_virtualState = nullptr;
        m_virtualStateCount = 0;
        delete[] m_virtualVisibleIndices;
        m_virtualVisibleIndices = nullptr;
        m_virtualVisibleCount = 0;
        m_virtualVisibleCapacity = 0;
        m_virtualIndexDirty = true;
        m_realizedRowCount = 0;
        m_firstRealizedNodeIndex = -1;
    }

    bool TreeView::EnsureVirtualStorage()
    {
        if (!m_source)
            return true;
        int count = m_source->NodeCount();
        if (count < 0)
            count = 0;
        if (count == m_virtualStateCount && (count == 0 || m_virtualState))
            return true;

        unsigned char* state = count > 0 ? new unsigned char[count] : nullptr;
        if (count > 0 && !state)
            return false;
        for (int i = 0; i < count; ++i)
            state[i] = m_source->IsInitiallyExpanded(i) ? VirtualExpanded : 0;

        delete[] m_virtualState;
        m_virtualState = state;
        m_virtualStateCount = count;
        m_virtualIndexDirty = true;
        if (m_selectedIndex >= count)
            m_selectedIndex = count > 0 ? count - 1 : -1;
        return true;
    }

    void TreeView::SetDataSource(ITreeViewSource* source, bool takeOwnership)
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

        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
            delete static_cast<TreeNode*>(m_nodes.At(i));
        m_nodes.Clear();
        ResetVirtualStorage();
        EnsureVirtualStorage();
        m_selectedIndex = -1;
        m_hoverIndex = -1;
        m_pressedIndex = -1;
        m_dragIndex = -1;
        m_dragTargetIndex = -1;
        m_selectionIndicatorValid = false;
        m_scroll.SetOffset(0.0f);
        RebuildVirtualVisibleIndex();
        UpdateScrollMetrics();
        InvalidateVisual();
    }

    void TreeView::RefreshDataSource()
    {
        if (!CheckAccess() || !m_source)
            return;
        EnsureVirtualStorage();
        MarkVirtualIndexDirty();
        m_selectionIndicatorValid = false;
        UpdateScrollMetrics();
        EnsureSelectionVisible();
        InvalidateVisual();
    }

    TreeNode* TreeView::MutableNodeAt(LKT::usize index) noexcept
    {
        return !m_source && index < m_nodes.Count() ? static_cast<TreeNode*>(m_nodes.At(index)) : nullptr;
    }

    int TreeView::NodeCountValue() const noexcept
    {
        if (m_source)
        {
            const int count = m_source->NodeCount();
            return count < 0 ? 0 : count;
        }
        return static_cast<int>(m_nodes.Count());
    }

    int TreeView::VisibleNodeCountValue() const noexcept
    {
        return VisibleNodeCount();
    }

    bool TreeView::GetNodeText(int index, LKT::String& text) const
    {
        text.Clear();
        if (index < 0 || index >= NodeCountValue())
            return false;
        if (m_source)
            return m_source->GetNodeText(index, text);
        const TreeNode* node = NodeAt(static_cast<LKT::usize>(index));
        if (!node)
            return false;
        text = node->text;
        return true;
    }

    int TreeView::ParentOf(int index) const noexcept
    {
        if (index < 0 || index >= NodeCountValue())
            return -1;
        if (m_source)
        {
            const int parent = m_source->ParentIndex(index);
            return parent >= 0 && parent < index ? parent : -1;
        }
        const TreeNode* node = NodeAt(static_cast<LKT::usize>(index));
        return node ? node->parent : -1;
    }

    bool TreeView::NodeDisabled(int index) const noexcept
    {
        if (m_source)
            return index >= 0 && index < NodeCountValue() ? m_source->IsNodeDisabled(index) : false;
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->disabled : false;
    }

    bool TreeView::NodeCheckboxDisabled(int index) const noexcept
    {
        if (m_source)
            return index >= 0 && index < NodeCountValue() ? m_source->IsCheckboxDisabled(index) : false;
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->disableCheckbox : false;
    }

    bool TreeView::NodeSelectable(int index) const noexcept
    {
        if (m_source)
            return index >= 0 && index < NodeCountValue() ? m_source->IsNodeSelectable(index) : false;
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->selectable : false;
    }

    bool TreeView::NodeLeaf(int index) const noexcept
    {
        if (m_source)
            return !HasChildren(index);
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->isLeaf : true;
    }

    bool TreeView::NodeIcon(int index, LKT::String& icon) const
    {
        icon.Clear();
        if (m_source)
            return index >= 0 && index < NodeCountValue() && m_source->GetNodeIcon(index, icon);
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (!node || node->icon.IsEmpty())
            return false;
        icon = node->icon;
        return true;
    }

    void TreeView::SetVirtualStateBit(int index, unsigned char bit, bool value) noexcept
    {
        if (!m_source || index < 0 || index >= m_virtualStateCount || !m_virtualState)
            return;
        if (value)
            m_virtualState[index] |= bit;
        else
            m_virtualState[index] &= static_cast<unsigned char>(~bit);
    }

    bool TreeView::VirtualStateBit(int index, unsigned char bit) const noexcept
    {
        return m_source && index >= 0 && index < m_virtualStateCount && m_virtualState &&
               (m_virtualState[index] & bit) != 0;
    }

    int TreeView::AddNode(const LKT::String& text, int parentIndex)
    {
        if (!CheckAccess() || m_source)
            return -1;
        if (parentIndex >= static_cast<int>(m_nodes.Count()))
            parentIndex = -1;
        TreeNode* node = new TreeNode();
        node->text = text;
        node->parent = parentIndex;
        node->expanded = true;
        if (!m_nodes.Add(node))
        {
            delete node;
            return -1;
        }
        UpdateScrollMetrics();
        InvalidateVisual();
        return static_cast<int>(m_nodes.Count()) - 1;
    }

    void TreeView::ClearNodes()
    {
        if (!CheckAccess() && OwningWindow())
            return;
        if (m_ownsSource)
            delete m_source;
        m_source = nullptr;
        m_ownsSource = false;
        ResetVirtualStorage();
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
            delete static_cast<TreeNode*>(m_nodes.At(i));
        m_nodes.Clear();
        m_selectedIndex = -1;
        m_scroll.SetMetrics(0.0f, 0.0f);
        InvalidateVisual();
    }

    const TreeNode* TreeView::NodeAt(LKT::usize index) const noexcept
    {
        return !m_source && index < m_nodes.Count() ? static_cast<const TreeNode*>(m_nodes.At(index)) : nullptr;
    }

    void TreeView::SetSearchText(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_search = value;
        if (m_source)
            MarkVirtualIndexDirty();
        m_selectionIndicatorValid = false;
        UpdateScrollMetrics();
        EnsureSelectionVisible();
        InvalidateVisual();
    }

    bool TreeView::SetSelectedIndex(int index)
    {
        if (!CheckAccess())
            return false;
        const int count = NodeCountValue();
        if (index < -1 || index >= count)
            return false;
        if (m_selectedIndex == index)
            return true;
        const int oldIndex = m_selectedIndex;
        const int oldRow = VisibleRowOfNode(oldIndex);
        m_selectedIndex = index;
        EnsureSelectionVisible();
        const int newRow = VisibleRowOfNode(m_selectedIndex);
        if (newRow >= 0)
        {
            const float target = static_cast<float>(newRow) * m_itemHeight;
            if (!m_selectionIndicatorValid || oldRow < 0 || !OwningWindow())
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
        InvalidateVisual();
        if (m_selectionChanged)
            m_selectionChanged(*this, oldIndex, m_selectedIndex, m_selectionContext);
        return true;
    }

    void TreeView::ToggleExpanded(int index)
    {
        if (index < 0 || !HasChildren(index))
            return;
        SetNodeExpanded(index, !IsNodeExpanded(index));
    }

    void TreeView::SetNodeExpanded(int index, bool value)
    {
        if (!CheckAccess() || index < 0 || index >= NodeCountValue())
            return;
        if (m_source)
        {
            if (!EnsureVirtualStorage())
                return;
            SetVirtualStateBit(index, VirtualExpanded, value);
            MarkVirtualIndexDirty();
        }
        else
        {
            TreeNode* node = MutableNodeAt(static_cast<LKT::usize>(index));
            if (!node)
                return;
            if (value && !HasChildren(index) && !node->isLeaf && m_loadRequested)
                m_loadRequested(*this, index, m_loadContext);
            node->expanded = value;
        }
        m_selectionIndicatorValid = false;
        UpdateScrollMetrics();
        EnsureSelectionVisible();
        InvalidateVisual();
        if (m_expandChanged)
            m_expandChanged(*this, index, m_expandContext);
    }

    bool TreeView::IsNodeExpanded(int index) const noexcept
    {
        if (m_source)
            return VirtualStateBit(index, VirtualExpanded);
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->expanded : false;
    }

    void TreeView::RebuildVirtualVisibleIndex() const noexcept
    {
        if (!m_source || !m_virtualIndexDirty)
            return;
        TreeView* self = const_cast<TreeView*>(this);
        if (!self->EnsureVirtualStorage())
        {
            m_virtualVisibleCount = 0;
            return;
        }
        const int count = m_virtualStateCount;
        if (count <= 0)
        {
            m_virtualVisibleCount = 0;
            m_virtualIndexDirty = false;
            return;
        }
        if (m_virtualVisibleCapacity < count)
        {
            int* next = new int[count];
            if (!next)
            {
                m_virtualVisibleCount = 0;
                return;
            }
            delete[] m_virtualVisibleIndices;
            m_virtualVisibleIndices = next;
            m_virtualVisibleCapacity = count;
        }

        unsigned char* structural = new unsigned char[count];
        unsigned char* filter = nullptr;
        if (!structural)
        {
            m_virtualVisibleCount = 0;
            return;
        }
        for (int i = 0; i < count; ++i)
            structural[i] = 0;

        if (!m_search.IsEmpty())
        {
            filter = new unsigned char[count];
            if (filter)
            {
                for (int i = 0; i < count; ++i)
                    filter[i] = 0;
                LKT::String text;
                for (int i = 0; i < count; ++i)
                {
                    text.Clear();
                    if (!m_source->GetNodeText(i, text) || !::wcsstr(text.CStr(), m_search.CStr()))
                        continue;
                    int current = i;
                    int guard = 0;
                    while (current >= 0 && current < count && guard++ < 4096)
                    {
                        filter[current] = 1;
                        current = ParentOf(current);
                    }
                }
            }
        }

        int visibleCount = 0;
        for (int i = 0; i < count; ++i)
        {
            const int parent = ParentOf(i);
            bool visible = parent < 0;
            if (parent >= 0 && parent < i)
                visible = structural[parent] != 0 && IsNodeExpanded(parent);
            structural[i] = visible ? 1 : 0;
            if (visible && (!filter || filter[i]))
                m_virtualVisibleIndices[visibleCount++] = i;
        }
        delete[] filter;
        delete[] structural;
        m_virtualVisibleCount = visibleCount;
        m_virtualIndexDirty = false;
    }

    bool TreeView::IsVisible(int index) const noexcept
    {
        if (m_source)
            return VisibleRowOfNode(index) >= 0;
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (!node)
            return false;
        if (!m_search.IsEmpty() && !MatchesFilter(index))
            return false;
        int parent = node->parent;
        int guard = 0;
        while (parent >= 0 && parent < static_cast<int>(m_nodes.Count()) && guard++ < 1024)
        {
            const TreeNode* parentNode = NodeAt(static_cast<LKT::usize>(parent));
            if (!parentNode || !parentNode->expanded)
                return false;
            parent = parentNode->parent;
        }
        return true;
    }

    int TreeView::DepthOf(int index) const noexcept
    {
        int depth = 0;
        int parent = ParentOf(index);
        int guard = 0;
        const int count = NodeCountValue();
        while (parent >= 0 && parent < count && guard++ < 4096)
        {
            ++depth;
            parent = ParentOf(parent);
        }
        return depth;
    }

    bool TreeView::HasChildren(int index) const noexcept
    {
        if (index < 0 || index >= NodeCountValue())
            return false;
        if (m_source)
            return m_source->HasChildren(index);
        const TreeNode* own = NodeAt(static_cast<LKT::usize>(index));
        if (own && own->isLeaf)
            return false;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            const TreeNode* node = NodeAt(i);
            if (node && node->parent == index)
                return true;
        }
        return false;
    }

    bool TreeView::MatchesFilter(int index) const noexcept
    {
        if (m_search.IsEmpty())
            return true;
        if (m_source)
        {
            LKT::String text;
            return m_source->GetNodeText(index, text) && ::wcsstr(text.CStr(), m_search.CStr()) != nullptr;
        }
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (!node)
            return false;
        if (::wcsstr(node->text.CStr(), m_search.CStr()) != nullptr)
            return true;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            const TreeNode* child = NodeAt(i);
            if (child && child->parent == index && MatchesFilter(static_cast<int>(i)))
                return true;
        }
        return false;
    }

    bool TreeView::IsDescendantOf(int index, int ancestor) const noexcept
    {
        int guard = 0;
        int parent = ParentOf(index);
        while (parent >= 0 && guard++ < 4096)
        {
            if (parent == ancestor)
                return true;
            parent = ParentOf(parent);
        }
        return false;
    }

    void TreeView::SetChildrenChecked(int parent, bool value)
    {
        if (m_source)
        {
            const int count = NodeCountValue();
            for (int i = parent + 1; i < count; ++i)
            {
                if (!IsDescendantOf(i, parent))
                    break; // pre-order contiguous subtree contract
                if (!NodeDisabled(i) && !NodeCheckboxDisabled(i))
                {
                    SetVirtualStateBit(i, VirtualChecked, value);
                    SetVirtualStateBit(i, VirtualHalfChecked, false);
                }
            }
            return;
        }
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            TreeNode* node = MutableNodeAt(i);
            if (node && node->parent == parent && !node->disabled && !node->disableCheckbox)
            {
                node->checked = value;
                node->halfChecked = false;
                SetChildrenChecked(static_cast<int>(i), value);
            }
        }
    }

    void TreeView::UpdateParentCheckState(int parent)
    {
        if (parent < 0)
            return;
        int count = 0, checked = 0, half = 0;
        if (m_source)
        {
            const int total = NodeCountValue();
            for (int i = parent + 1; i < total; ++i)
            {
                if (!IsDescendantOf(i, parent))
                    break;
                if (ParentOf(i) != parent || NodeCheckboxDisabled(i))
                    continue;
                ++count;
                if (IsNodeChecked(i))
                    ++checked;
                if (IsNodeHalfChecked(i))
                    ++half;
            }
            if (count > 0)
            {
                const bool all = checked == count;
                SetVirtualStateBit(parent, VirtualChecked, all);
                SetVirtualStateBit(parent, VirtualHalfChecked, !all && (checked > 0 || half > 0));
            }
            UpdateParentCheckState(ParentOf(parent));
            return;
        }

        TreeNode* node = MutableNodeAt(static_cast<LKT::usize>(parent));
        if (!node)
            return;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            const TreeNode* child = NodeAt(i);
            if (child && child->parent == parent && !child->disableCheckbox)
            {
                ++count;
                if (child->checked)
                    ++checked;
                if (child->halfChecked)
                    ++half;
            }
        }
        if (count > 0)
        {
            node->checked = checked == count;
            node->halfChecked = !node->checked && (checked > 0 || half > 0);
        }
        UpdateParentCheckState(node->parent);
    }

    void TreeView::SetNodeChecked(int index, bool value)
    {
        if (!CheckAccess() || index < 0 || index >= NodeCountValue() || NodeDisabled(index) ||
            NodeCheckboxDisabled(index))
            return;
        if (m_source)
        {
            if (!EnsureVirtualStorage())
                return;
            SetVirtualStateBit(index, VirtualChecked, value);
            SetVirtualStateBit(index, VirtualHalfChecked, false);
            if (!m_checkStrictly)
            {
                SetChildrenChecked(index, value);
                UpdateParentCheckState(ParentOf(index));
            }
        }
        else
        {
            TreeNode* node = MutableNodeAt(static_cast<LKT::usize>(index));
            if (!node)
                return;
            node->checked = value;
            node->halfChecked = false;
            if (!m_checkStrictly)
            {
                SetChildrenChecked(index, value);
                UpdateParentCheckState(node->parent);
            }
        }
        InvalidateVisual();
        if (m_checkChanged)
            m_checkChanged(*this, index, IsNodeChecked(index), IsNodeHalfChecked(index), m_checkContext);
    }

    bool TreeView::IsNodeChecked(int index) const noexcept
    {
        if (m_source)
            return VirtualStateBit(index, VirtualChecked);
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->checked : false;
    }

    bool TreeView::IsNodeHalfChecked(int index) const noexcept
    {
        if (m_source)
            return VirtualStateBit(index, VirtualHalfChecked);
        const TreeNode* node = index >= 0 ? NodeAt(static_cast<LKT::usize>(index)) : nullptr;
        return node ? node->halfChecked : false;
    }

    void TreeView::SetNodeDisabled(int index, bool value)
    {
        if (m_source)
            return; // source-backed metadata stays source-owned
        TreeNode* node = index >= 0 ? MutableNodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (node)
        {
            node->disabled = value;
            InvalidateVisual();
        }
    }

    void TreeView::SetNodeDisableCheckbox(int index, bool value)
    {
        if (m_source)
            return;
        TreeNode* node = index >= 0 ? MutableNodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (node)
        {
            node->disableCheckbox = value;
            InvalidateVisual();
        }
    }

    void TreeView::SetNodeSelectable(int index, bool value)
    {
        if (m_source)
            return;
        TreeNode* node = index >= 0 ? MutableNodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (node)
            node->selectable = value;
    }

    void TreeView::SetNodeIcon(int index, const LKT::String& value)
    {
        if (m_source)
            return;
        TreeNode* node = index >= 0 ? MutableNodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (node)
        {
            node->icon = value;
            InvalidateVisual();
        }
    }

    void TreeView::SetNodeLeaf(int index, bool value)
    {
        if (m_source)
            return;
        TreeNode* node = index >= 0 ? MutableNodeAt(static_cast<LKT::usize>(index)) : nullptr;
        if (node)
            node->isLeaf = value;
    }

    void TreeView::ScrollToNode(int index)
    {
        const int row = VisibleRowOfNode(index);
        if (row >= 0)
        {
            UpdateScrollMetrics();
            m_scroll.SetOffset(static_cast<float>(row) * m_itemHeight);
            InvalidateVisual();
        }
    }

    int TreeView::VisibleNodeAtRow(int row) const noexcept
    {
        if (row < 0)
            return -1;
        if (m_source)
        {
            RebuildVirtualVisibleIndex();
            return row < m_virtualVisibleCount && m_virtualVisibleIndices ? m_virtualVisibleIndices[row] : -1;
        }
        int visible = 0;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            if (!IsVisible(static_cast<int>(i)))
                continue;
            if (visible == row)
                return static_cast<int>(i);
            ++visible;
        }
        return -1;
    }

    int TreeView::VisibleRowOfNode(int index) const noexcept
    {
        if (index < 0)
            return -1;
        if (m_source)
        {
            RebuildVirtualVisibleIndex();
            int low = 0, high = m_virtualVisibleCount - 1;
            while (low <= high)
            {
                const int mid = low + (high - low) / 2;
                const int value = m_virtualVisibleIndices[mid];
                if (value == index)
                    return mid;
                if (value < index)
                    low = mid + 1;
                else
                    high = mid - 1;
            }
            return -1;
        }
        int visible = 0;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        {
            if (!IsVisible(static_cast<int>(i)))
                continue;
            if (static_cast<int>(i) == index)
                return visible;
            ++visible;
        }
        return -1;
    }

    int TreeView::VisibleNodeCount() const noexcept
    {
        if (m_source)
        {
            RebuildVirtualVisibleIndex();
            return m_virtualVisibleCount;
        }
        int count = 0;
        for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
            if (IsVisible(static_cast<int>(i)))
                ++count;
        return count;
    }

    void TreeView::UpdateScrollMetrics()
    {
        const float viewport = LKT::Max(0.0f, Bounds().height - m_padding.top - m_padding.bottom);
        const float extent = static_cast<float>(VisibleNodeCount()) * m_itemHeight;
        m_scroll.SetMetrics(viewport, extent);
    }

    void TreeView::EnsureSelectionVisible()
    {
        const int row = VisibleRowOfNode(m_selectedIndex);
        if (row < 0)
            return;
        UpdateScrollMetrics();
        const float top = static_cast<float>(row) * m_itemHeight;
        const float bottom = top + m_itemHeight;
        if (top < m_scroll.Offset())
            m_scroll.SetOffset(top);
        else if (bottom > m_scroll.Offset() + m_scroll.Viewport())
            m_scroll.SetOffset(bottom - m_scroll.Viewport());
    }

    void TreeView::SyncOverlay() noexcept
    {
        m_overlay.SetBounds(Bounds());
    }

    void TreeView::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        if (!value)
            m_hoverIndex = -1;
        InvalidateVisual();
    }

    void TreeView::OnMouseMove(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseMove(args.position))
        {
            InvalidateVisual();
            args.handled = true;
            return;
        }
        const float localY = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int row = static_cast<int>(localY / m_itemHeight);
        const int next = VisibleNodeAtRow(row);
        if (next != m_hoverIndex)
        {
            m_hoverIndex = next;
            InvalidateVisual();
        }
        if (!m_source && m_draggable && m_pressedIndex >= 0)
        {
            const float dx = args.position.x - m_dragStart.x, dy = args.position.y - m_dragStart.y;
            if (m_dragIndex < 0 && (dx * dx + dy * dy) > 16.0f)
                m_dragIndex = m_pressedIndex;
            if (m_dragIndex >= 0 && next >= 0 && next != m_dragIndex && !IsDescendantOf(next, m_dragIndex))
            {
                m_dragTargetIndex = next;
                InvalidateVisual();
                args.handled = true;
            }
        }
    }

    void TreeView::OnMouseUp(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseUp())
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        if (!m_source && m_dragIndex >= 0 && m_dragTargetIndex >= 0 && m_dragIndex != m_dragTargetIndex)
        {
            TreeNode* drag = MutableNodeAt(static_cast<LKT::usize>(m_dragIndex));
            if (drag)
                drag->parent = m_dragTargetIndex;
            if (m_drop)
                m_drop(*this, m_dragIndex, m_dragTargetIndex, m_dropContext);
            UpdateScrollMetrics();
        }
        m_pressedIndex = m_dragIndex = m_dragTargetIndex = -1;
        InvalidateVisual();
    }

    void TreeView::OnMouseDoubleClick(MouseEventArgs& args)
    {
        if (m_expandAction != TreeExpandAction::DoubleClick)
            return;
        const float localY = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int index = VisibleNodeAtRow(static_cast<int>(localY / m_itemHeight));
        if (index >= 0 && HasChildren(index))
        {
            ToggleExpanded(index);
            args.handled = true;
        }
    }

    void TreeView::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        UpdateScrollMetrics();
        SyncOverlay();
        if (m_overlay.OnMouseDown(args.position))
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        const float localY = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int row = static_cast<int>(localY / m_itemHeight);
        const int index = VisibleNodeAtRow(row);
        if (index >= 0)
        {
            if (NodeDisabled(index))
            {
                args.handled = true;
                return;
            }
            const float indent = 8.0f + DepthOf(index) * 18.0f;
            const float switchEnd = Bounds().x + m_padding.left + indent + 16.0f;
            const float checkStart = switchEnd + 2.0f;
            if (HasChildren(index) && args.position.x < switchEnd)
                ToggleExpanded(index);
            else if (m_checkable && !NodeCheckboxDisabled(index) && args.position.x >= checkStart &&
                     args.position.x < checkStart + 20.0f)
                SetNodeChecked(index, !IsNodeChecked(index));
            else
            {
                if (NodeSelectable(index))
                    SetSelectedIndex(index);
                if (HasChildren(index) && m_expandAction == TreeExpandAction::Click)
                    ToggleExpanded(index);
            }
            m_pressedIndex = index;
            m_dragStart = args.position;
            m_dragTargetIndex = index;
        }
        args.handled = true;
    }

    void TreeView::OnMouseWheel(MouseWheelEventArgs& args)
    {
        UpdateScrollMetrics();
        const float wheel = static_cast<float>(args.delta) / 120.0f;
        if (m_scroll.ScrollBy(-wheel * m_itemHeight * 3.0f))
            InvalidateVisual();
        args.handled = true;
    }

    void TreeView::OnKeyDown(KeyEventArgs& args)
    {
        if (NodeCountValue() <= 0)
            return;
        int row = VisibleRowOfNode(m_selectedIndex);
        if (args.virtualKey == VK_UP)
        {
            row = LKT::Max(0, row <= 0 ? 0 : row - 1);
            SetSelectedIndex(VisibleNodeAtRow(row));
            args.handled = true;
        }
        else if (args.virtualKey == VK_DOWN)
        {
            const int next = VisibleNodeAtRow(row < 0 ? 0 : row + 1);
            if (next >= 0)
                SetSelectedIndex(next);
            args.handled = true;
        }
        else if (args.virtualKey == VK_HOME)
        {
            SetSelectedIndex(VisibleNodeAtRow(0));
            args.handled = true;
        }
        else if (args.virtualKey == VK_END)
        {
            SetSelectedIndex(VisibleNodeAtRow(VisibleNodeCount() - 1));
            args.handled = true;
        }
        else if (args.virtualKey == VK_LEFT && m_selectedIndex >= 0)
        {
            if (IsNodeExpanded(m_selectedIndex) && HasChildren(m_selectedIndex))
                ToggleExpanded(m_selectedIndex);
            else
                SetSelectedIndex(ParentOf(m_selectedIndex));
            args.handled = true;
        }
        else if (args.virtualKey == VK_RIGHT && m_selectedIndex >= 0 && HasChildren(m_selectedIndex))
        {
            if (!IsNodeExpanded(m_selectedIndex))
                ToggleExpanded(m_selectedIndex);
            else
            {
                int firstChild = -1;
                if (m_source)
                {
                    const int candidate = m_selectedIndex + 1;
                    if (candidate < NodeCountValue() && ParentOf(candidate) == m_selectedIndex)
                        firstChild = candidate;
                }
                else
                {
                    for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
                    {
                        const TreeNode* node = NodeAt(i);
                        if (node && node->parent == m_selectedIndex)
                        {
                            firstChild = static_cast<int>(i);
                            break;
                        }
                    }
                }
                if (firstChild >= 0)
                    SetSelectedIndex(firstChild);
            }
            args.handled = true;
        }
    }

    Size TreeView::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width, 260.0f), LKT::Min(availableSize.height, 300.0f)};
    }

    void TreeView::OnRender(RenderContext& context)
    {
        UpdateScrollMetrics();
        const int firstVisibleRow = static_cast<int>(m_scroll.Offset() / m_itemHeight);
        const float fractional = m_scroll.Offset() - static_cast<float>(firstVisibleRow) * m_itemHeight;
        const int visibleRows =
            LKT::Max(1, static_cast<int>((Bounds().height - m_padding.top - m_padding.bottom) / m_itemHeight) + 2);
        m_realizedRowCount = 0;
        m_firstRealizedNodeIndex = VisibleNodeAtRow(firstVisibleRow);

        if (m_selectedIndex >= 0 && !m_selectionIndicatorValid)
        {
            const int selectedRow = VisibleRowOfNode(m_selectedIndex);
            if (selectedRow >= 0)
            {
                m_selectionIndicatorY = static_cast<float>(selectedRow) * m_itemHeight;
                m_selectionIndicatorValid = true;
            }
        }
        const int hoverVisibleRow = VisibleRowOfNode(m_hoverIndex);
        if (hoverVisibleRow >= firstVisibleRow && hoverVisibleRow < firstVisibleRow + visibleRows &&
            m_hoverIndex != m_selectedIndex)
        {
            const float hoverY =
                Bounds().y + m_padding.top + (static_cast<float>(hoverVisibleRow) * m_itemHeight - m_scroll.Offset());
            const Rect hover{Bounds().x + m_padding.left,
                             hoverY,
                             LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right),
                             m_itemHeight};
            context.FillRoundedRectangle(
                hover, 5.0f, ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59)));
        }
        if (m_selectionIndicatorValid)
        {
            const Rect indicator{Bounds().x + m_padding.left,
                                 Bounds().y + m_padding.top + m_selectionIndicatorY - m_scroll.Offset(),
                                 LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right),
                                 m_itemHeight};
            context.FillRoundedRectangle(
                indicator, 5.0f, ResolveThemeColor(ThemeColorRole::Selection, Color::FromRgb(79, 70, 229)));
        }

        for (int row = 0; row < visibleRows; ++row)
        {
            const int visibleRow = firstVisibleRow + row;
            const int index = VisibleNodeAtRow(visibleRow);
            if (index < 0)
                break;
            ++m_realizedRowCount;
            LKT::String nodeText;
            if (!GetNodeText(index, nodeText))
                continue;
            const bool disabled = NodeDisabled(index);
            const bool hasChildren = HasChildren(index);
            const bool expanded = IsNodeExpanded(index);
            const bool checkboxDisabled = NodeCheckboxDisabled(index);
            const bool checked = IsNodeChecked(index);
            const bool halfChecked = IsNodeHalfChecked(index);
            const int depth = DepthOf(index);

            const Rect item{Bounds().x + m_padding.left,
                            Bounds().y + m_padding.top + row * m_itemHeight - fractional,
                            LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right),
                            m_itemHeight};
            const float indent = 8.0f + depth * 18.0f;
            const Color nodeColor = disabled
                                        ? ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184))
                                        : EffectiveForeground();
            if (m_showLine && depth > 0)
            {
                for (int d = 0; d < depth; ++d)
                {
                    const float lx = item.x + 8.0f + d * 18.0f + 5.0f;
                    context.DrawLine({lx, item.y},
                                     {lx, item.y + item.height},
                                     ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105)),
                                     1.0f);
                }
            }
            if (hasChildren)
            {
                const Rect iconRect{item.x + indent - 1.0f, item.y + (item.height - 12.0f) * 0.5f, 12.0f, 12.0f};
                Icon::DrawNamed(context,
                                expanded ? m_switcherExpanded.CStr() : m_switcherCollapsed.CStr(),
                                iconRect,
                                nodeColor,
                                0.0f,
                                1.5f);
            }
            float x = item.x + indent + 18.0f;
            if (m_checkable && !checkboxDisabled)
            {
                const Rect cb{x, item.y + (item.height - 16.0f) * 0.5f, 16.0f, 16.0f};
                context.DrawRoundedRectangle(
                    cb, 3.0f, ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105)), 1.0f);
                if (checked)
                {
                    context.FillRoundedRectangle(
                        cb, 3.0f, ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237)));
                    Icon::DrawNamed(context, L"Check", cb, Color::White());
                }
                else if (halfChecked)
                {
                    const Rect mark{cb.x + 4.0f, cb.y + 7.0f, 8.0f, 2.0f};
                    context.FillRectangle(mark,
                                          ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237)));
                }
                x += 22.0f;
            }
            LKT::String iconName;
            const bool explicitIcon = NodeIcon(index, iconName);
            if (m_showIcon || explicitIcon)
            {
                const wchar_t* icon =
                    explicitIcon && !iconName.IsEmpty() ? iconName.CStr() : (hasChildren ? L"Folder" : L"File");
                const Rect iconRect{x, item.y + (item.height - 16.0f) * 0.5f, 16.0f, 16.0f};
                Icon::DrawNamed(context, icon, iconRect, nodeColor);
                x += 22.0f;
            }
            const Rect text{x, item.y, LKT::Max(0.0f, item.x + item.width - x - 8.0f), item.height};
            context.DrawText(nodeText,
                             text,
                             m_fontSize,
                             nodeColor,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        if (!m_source && m_dragIndex >= 0 && m_dragTargetIndex >= 0)
        {
            const int row = VisibleRowOfNode(m_dragTargetIndex);
            if (row >= 0)
            {
                const float y = Bounds().y + m_padding.top + row * m_itemHeight - m_scroll.Offset();
                context.DrawLine({Bounds().x + m_padding.left, y},
                                 {Bounds().x + Bounds().width - m_padding.right, y},
                                 ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237)),
                                 2.0f);
            }
        }
        SyncOverlay();
        {
            Color track = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
            Color thumb = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
            track.a *= 0.28f;
            thumb.a *= 0.78f;
            m_overlay.Draw(context, track, thumb);
        }
    }

    CursorKind TreeView::QueryCursor(Point point) const noexcept
    {
        if (m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point))
            return CursorKind::Hand;
        const float local = point.y - Bounds().y - m_padding.top + m_scroll.Offset();
        if (local < 0.0f || m_itemHeight <= 0.0f)
            return CursorKind::Arrow;
        const int index = VisibleNodeAtRow(static_cast<int>(local / m_itemHeight));
        if (index < 0 || NodeDisabled(index))
            return CursorKind::Arrow;
        if (NodeSelectable(index) || HasChildren(index) || (m_checkable && !NodeCheckboxDisabled(index)))
            return CursorKind::Hand;
        return CursorKind::Arrow;
    }

}

namespace LUI
{
    int TreeView::HitTestNode(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || m_overlay.IsInteractiveAt(point))
            return -1;
        const float local = point.y - Bounds().y - m_padding.top + m_scroll.Offset();
        if (local < 0.0f || m_itemHeight <= 0.0f)
            return -1;
        return VisibleNodeAtRow(static_cast<int>(local / m_itemHeight));
    }

    Rect TreeView::NodeBounds(int index) const noexcept
    {
        const int row = VisibleRowOfNode(index);
        if (row < 0)
            return {};
        return {Bounds().x + m_padding.left,
                Bounds().y + m_padding.top + static_cast<float>(row) * m_itemHeight - m_scroll.Offset(),
                LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right), m_itemHeight};
    }

    bool TreeView::IsNodeSwitcherAt(Point point) const noexcept
    {
        const int index = HitTestNode(point);
        if (index < 0 || !HasChildren(index))
            return false;
        const Rect row = NodeBounds(index);
        const float left = row.x + 8.0f + static_cast<float>(DepthOf(index)) * 18.0f;
        return point.x >= left - 4.0f && point.x <= left + 16.0f;
    }

    bool TreeView::IsScrollBarAt(Point point) const noexcept
    {
        return m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point);
    }

    void TreeView::SetVerticalOffset(float value)
    {
        if (!CheckAccess())
            return;
        UpdateScrollMetrics();
        if (m_scroll.SetOffset(value))
            InvalidateVisual();
    }
}
