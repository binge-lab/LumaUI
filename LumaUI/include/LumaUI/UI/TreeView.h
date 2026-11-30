#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    struct TreeNode
    {
        LKT::String text;
        int parent = -1;
        bool expanded = true;
        bool checked = false;
        bool halfChecked = false;
        bool disabled = false;
        bool disableCheckbox = false;
        bool selectable = true;
        bool isLeaf = false;
        LKT::String icon;
    };

    // Virtual source contract. Source indices are stable and use flattened pre-order:
    // parents must appear before descendants and every subtree must occupy a contiguous
    // source range. TreeView owns only compact state/index buffers and requests strings
    // for viewport rows, so 100K/1M-node sources do not allocate a TreeNode per record.
    class ITreeViewSource
    {
    public:
        virtual ~ITreeViewSource() = default;
        virtual int NodeCount() const noexcept = 0;
        virtual int ParentIndex(int nodeIndex) const noexcept = 0;
        virtual bool HasChildren(int nodeIndex) const noexcept = 0;
        virtual bool GetNodeText(int nodeIndex, LKT::String& text) const = 0;

        virtual bool GetNodeIcon(int nodeIndex, LKT::String& icon) const
        {
            (void)nodeIndex;
            icon.Clear();
            return false;
        }

        virtual bool IsNodeDisabled(int nodeIndex) const noexcept
        {
            (void)nodeIndex;
            return false;
        }

        virtual bool IsNodeSelectable(int nodeIndex) const noexcept
        {
            (void)nodeIndex;
            return true;
        }

        virtual bool IsCheckboxDisabled(int nodeIndex) const noexcept
        {
            (void)nodeIndex;
            return false;
        }

        virtual bool IsInitiallyExpanded(int nodeIndex) const noexcept
        {
            (void)nodeIndex;
            return true;
        }
    };

    enum class TreeExpandAction
    {
        SwitcherOnly,
        Click,
        DoubleClick
    };

    class TreeView : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*SelectionChangedHandler)(TreeView& sender, int oldIndex, int newIndex, void* context);
        typedef void (*NodeEventHandler)(TreeView& sender, int nodeIndex, void* context);
        typedef void (*CheckChangedHandler)(
            TreeView& sender, int nodeIndex, bool checked, bool halfChecked, void* context);
        typedef void (*DropHandler)(TreeView& sender, int dragIndex, int dropIndex, void* context);

        TreeView();
        ~TreeView() override;

        int AddNode(const LKT::String& text, int parentIndex = -1);

        int AddNode(const wchar_t* text, int parentIndex = -1)
        {
            return AddNode(LKT::String(text), parentIndex);
        }

        void ClearNodes();

        // DataGrid-style source virtualization. SetDataSource switches TreeView to a
        // source-backed mode and avoids materializing TreeNode/string objects per row.
        void SetDataSource(ITreeViewSource* source, bool takeOwnership = false);
        void RefreshDataSource();

        ITreeViewSource* DataSource() const noexcept
        {
            return m_source;
        }

        bool VirtualSourceMode() const noexcept
        {
            return m_source != nullptr;
        }

        bool GetNodeText(int index, LKT::String& text) const;
        int NodeCountValue() const noexcept;

        LKT::usize NodeCount() const noexcept
        {
            return static_cast<LKT::usize>(NodeCountValue());
        }

        int VisibleNodeCountValue() const noexcept;

        int RealizedRowCount() const noexcept
        {
            return m_realizedRowCount;
        }

        int FirstRealizedNodeIndex() const noexcept
        {
            return m_firstRealizedNodeIndex;
        }

        void SetCheckable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_checkable = value;
                InvalidateVisual();
            }
        }

        void SetCheckStrictly(bool value) noexcept
        {
            if (CheckAccess())
                m_checkStrictly = value;
        }

        void SetShowLine(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showLine = value;
                InvalidateVisual();
            }
        }

        void SetShowIcon(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showIcon = value;
                InvalidateVisual();
            }
        }

        void SetBlockNode(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_blockNode = value;
                InvalidateVisual();
            }
        }

        void SetDraggable(bool value) noexcept
        {
            if (CheckAccess())
                m_draggable = value;
        }

        void SetVirtual(bool value) noexcept
        {
            if (CheckAccess())
                m_virtual = value;
        }

        void SetDirectoryMode(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_directoryMode = value;
                if (value)
                    m_showIcon = true;
                InvalidateVisual();
            }
        }

        void SetExpandAction(TreeExpandAction value) noexcept
        {
            if (CheckAccess())
                m_expandAction = value;
        }

        void SetSwitcherIcons(const LKT::String& collapsed, const LKT::String& expanded)
        {
            if (CheckAccess())
            {
                m_switcherCollapsed = collapsed;
                m_switcherExpanded = expanded;
                InvalidateVisual();
            }
        }

        void SetSearchText(const LKT::String& value);
        void SetNodeChecked(int index, bool value);
        bool IsNodeChecked(int index) const noexcept;
        bool IsNodeHalfChecked(int index) const noexcept;
        void SetNodeDisabled(int index, bool value);
        void SetNodeDisableCheckbox(int index, bool value);
        void SetNodeSelectable(int index, bool value);
        void SetNodeIcon(int index, const LKT::String& value);
        void SetNodeLeaf(int index, bool value);
        void ScrollToNode(int index);
        // Geometry in owning-Window DIPs. Used by design tools without duplicating
        // the TreeView's indentation, virtualization and scroll calculations.
        int HitTestNode(Point point) const noexcept;
        Rect NodeBounds(int index) const noexcept;
        bool IsNodeSwitcherAt(Point point) const noexcept;
        bool IsScrollBarAt(Point point) const noexcept;
        void SetVerticalOffset(float value);


        void SetCheckChangedHandler(CheckChangedHandler h, void* c = nullptr) noexcept
        {
            m_checkChanged = h;
            m_checkContext = c;
        }

        void SetExpandChangedHandler(NodeEventHandler h, void* c = nullptr) noexcept
        {
            m_expandChanged = h;
            m_expandContext = c;
        }

        void SetLoadRequestedHandler(NodeEventHandler h, void* c = nullptr) noexcept
        {
            m_loadRequested = h;
            m_loadContext = c;
        }

        void SetDropHandler(DropHandler h, void* c = nullptr) noexcept
        {
            m_drop = h;
            m_dropContext = c;
        }

        const TreeNode* NodeAt(LKT::usize index) const noexcept;
        bool SetSelectedIndex(int index);

        int SelectedIndex() const noexcept
        {
            return m_selectedIndex;
        }

        void ToggleExpanded(int index);
        void SetNodeExpanded(int index, bool value);
        bool IsNodeExpanded(int index) const noexcept;

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            if (!CheckAccess())
                return;
            m_selectionChanged = handler;
            m_selectionContext = context;
        }

        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

        float VerticalOffset() const noexcept
        {
            return m_scroll.Offset();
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

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        enum VirtualStateBits : unsigned char
        {
            VirtualExpanded = 0x01,
            VirtualChecked = 0x02,
            VirtualHalfChecked = 0x04
        };

        TreeNode* MutableNodeAt(LKT::usize index) noexcept;
        int ParentOf(int index) const noexcept;
        bool NodeDisabled(int index) const noexcept;
        bool NodeCheckboxDisabled(int index) const noexcept;
        bool NodeSelectable(int index) const noexcept;
        bool NodeLeaf(int index) const noexcept;
        bool NodeIcon(int index, LKT::String& icon) const;
        void SetVirtualStateBit(int index, unsigned char bit, bool value) noexcept;
        bool VirtualStateBit(int index, unsigned char bit) const noexcept;
        void ResetVirtualStorage();
        bool EnsureVirtualStorage();

        void MarkVirtualIndexDirty() noexcept
        {
            m_virtualIndexDirty = true;
        }

        void RebuildVirtualVisibleIndex() const noexcept;

        bool IsVisible(int index) const noexcept;
        int DepthOf(int index) const noexcept;
        bool HasChildren(int index) const noexcept;
        bool MatchesFilter(int index) const noexcept;
        bool IsDescendantOf(int index, int ancestor) const noexcept;
        void SetChildrenChecked(int parent, bool value);
        void UpdateParentCheckState(int parent);
        int VisibleNodeAtRow(int row) const noexcept;
        int VisibleRowOfNode(int index) const noexcept;
        int VisibleNodeCount() const noexcept;
        void UpdateScrollMetrics();
        void EnsureSelectionVisible();
        void SyncOverlay() noexcept;

        LKT::PointerArray m_nodes;
        ITreeViewSource* m_source = nullptr;
        bool m_ownsSource = false;
        unsigned char* m_virtualState = nullptr;
        int m_virtualStateCount = 0;
        mutable int* m_virtualVisibleIndices = nullptr;
        mutable int m_virtualVisibleCount = 0;
        mutable int m_virtualVisibleCapacity = 0;
        mutable bool m_virtualIndexDirty = true;

        int m_selectedIndex = -1;
        ScrollState m_scroll;
        OverlayScrollBars m_overlay;
        int m_hoverIndex = -1;
        int m_pressedIndex = -1;
        int m_dragIndex = -1;
        int m_dragTargetIndex = -1;
        Point m_dragStart{};
        float m_selectionIndicatorY = 0.0f;
        bool m_selectionIndicatorValid = false;
        float m_itemHeight = 28.0f;
        float m_fontSize = 14.0f;
        bool m_checkable = false, m_checkStrictly = false, m_showLine = false, m_showIcon = false, m_blockNode = true,
             m_draggable = false, m_virtual = true, m_directoryMode = false;
        TreeExpandAction m_expandAction = TreeExpandAction::SwitcherOnly;
        LKT::String m_switcherCollapsed = L"Right", m_switcherExpanded = L"Down";
        LKT::String m_search;
        int m_realizedRowCount = 0;
        int m_firstRealizedNodeIndex = -1;
        SelectionChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
        CheckChangedHandler m_checkChanged = nullptr;
        void* m_checkContext = nullptr;
        NodeEventHandler m_expandChanged = nullptr;
        void* m_expandContext = nullptr;
        NodeEventHandler m_loadRequested = nullptr;
        void* m_loadContext = nullptr;
        DropHandler m_drop = nullptr;
        void* m_dropContext = nullptr;
    };
}
