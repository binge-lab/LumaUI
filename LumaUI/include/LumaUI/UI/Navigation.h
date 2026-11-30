#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/NavigationItem.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    enum class NavigationMode
    {
        Horizontal,
        Vertical,
        Inline
    };
    enum class NavigationSubMenuTrigger
    {
        Hover,
        Click
    };

    // Ant Menu-inspired native navigation. Layout/selection are independent from routing:
    // clients handle ItemClick/SelectionChanged to switch their pages. A single tab stop
    // owns keyboard navigation; data items do not allocate UIElement objects.
    // Callbacks may update the model, but must defer destruction of the sender to Dispatcher.
    class Navigation final : public Control
    {
    public:
        typedef void (*ItemClickHandler)(Navigation&, const LKT::String& key, void* context);
        typedef void (*KeysChangedHandler)(Navigation&, const LKT::StringArray& keys, void* context);
        typedef void (*SubMenuTitleClickHandler)(Navigation&, const LKT::String& key, void* context);
        Navigation();
        ~Navigation() override;

        NavigationItem* AddItem(const LKT::String& key,
                                const LKT::String& label,
                                const LKT::String& icon = LKT::String(),
                                const LKT::String& parentKey = LKT::String());
        NavigationItem* AddSubMenu(const LKT::String& key,
                                   const LKT::String& label,
                                   const LKT::String& icon = LKT::String(),
                                   const LKT::String& parentKey = LKT::String());
        NavigationItem* AddGroup(const LKT::String& key,
                                 const LKT::String& label,
                                 const LKT::String& parentKey = LKT::String());
        NavigationItem* AddDivider(const LKT::String& parentKey = LKT::String(), bool dashed = false);
        bool RemoveItem(const LKT::String& key);
        void ClearItems();
        NavigationItem* FindItem(const LKT::String& key) const noexcept;

        LKT::usize ItemCount() const noexcept
        {
            return m_items.Count();
        }

        LKT::usize RootCount() const noexcept
        {
            return m_roots.Count();
        }

        const NavigationItem* RootAt(LKT::usize index) const noexcept;
        void BeginUpdate() noexcept;
        void EndUpdate();

        void SetMode(NavigationMode value);

        NavigationMode Mode() const noexcept
        {
            return m_mode;
        }

        // Collapsed is a persistent preference for either side-navigation mode.
        // Horizontal temporarily ignores it. InlineCollapsed remains a source/XAML alias.
        void SetCollapsed(bool value);

        bool Collapsed() const noexcept
        {
            return m_collapsed;
        }

        bool IsCollapsedRail() const noexcept
        {
            return m_collapsed && m_mode != NavigationMode::Horizontal;
        }

        void SetInlineCollapsed(bool value);

        bool InlineCollapsed() const noexcept
        {
            return Collapsed();
        }

        // Typed Navigation/PropertyEngine Width updates the expanded width while folded.
        void SetWidth(float value) noexcept;
        void SetCollapsedWidth(float value);

        float CollapsedWidth() const noexcept
        {
            return m_collapsedWidth;
        }

        void SetAccordion(bool value);

        bool Accordion() const noexcept
        {
            return m_accordion;
        }

        void SetMultiple(bool value);

        bool Multiple() const noexcept
        {
            return m_multiple;
        }

        void SetSelectable(bool value);

        bool Selectable() const noexcept
        {
            return m_selectable;
        }

        void SetEnabled(bool value);

        bool Enabled() const noexcept
        {
            return m_enabled;
        }

        void SetTheme(NavigationTheme value);

        NavigationTheme Theme() const noexcept
        {
            return m_theme;
        }

        // Stored trigger for expanded popup modes. A collapsed rail always uses hover.
        void SetTriggerSubMenuAction(NavigationSubMenuTrigger value);

        NavigationSubMenuTrigger TriggerSubMenuAction() const noexcept
        {
            return m_trigger;
        }

        void SetSubMenuOpenDelay(unsigned int milliseconds);
        void SetSubMenuCloseDelay(unsigned int milliseconds);

        unsigned int SubMenuOpenDelay() const noexcept
        {
            return m_openDelay;
        }

        unsigned int SubMenuCloseDelay() const noexcept
        {
            return m_closeDelay;
        }

        void SetCollapsedToolTips(bool value);

        bool CollapsedToolTips() const noexcept
        {
            return m_toolTips;
        }

        // Selection changes are atomic. Unknown/nonselectable keys reject the whole update.
        // Programmatic selection may choose a disabled item for route restoration.
        bool SetSelectedKey(const LKT::String& key, bool notify = true);
        bool SetSelectedKeys(const LKT::StringArray& keys, bool notify = true);
        LKT::String SelectedKey() const;
        LKT::StringArray SelectedKeys() const;
        bool IsSelected(const LKT::String& key) const noexcept;
        bool InvokeItem(const LKT::String& key);
        bool GetKeyPath(const LKT::String& key, LKT::StringArray& path) const;
        // Inline expansion state is retained when switching modes/collapsing the rail.
        // For popup modes use OpenSubMenu; OpenKeys() reports the actually open popup path.
        bool SetOpenKeys(const LKT::StringArray& keys, bool notify = true);
        bool SetItemOpen(const LKT::String& key, bool open, bool notify = true);
        LKT::StringArray OpenKeys() const;
        bool OpenSubMenu(const LKT::String& key, bool keyboard = false);
        void CloseSubMenus();
        void EnsureItemVisible(const LKT::String& key);
        void SetVerticalOffset(float value);

        float VerticalOffset() const noexcept
        {
            return m_scroll.Offset();
        }

        Rect ItemBounds(const LKT::String& key) const noexcept;

        Rect OverflowButtonBounds() const noexcept
        {
            return m_overflowRect;
        }

        LKT::String HoveredKey() const;
        LKT::String FocusedKey() const;

        int VisibleRowCount() const noexcept
        {
            return m_rowCount;
        }

        void SetItemHeight(float value);
        void SetInlineIndent(float value);
        void SetFontSize(float value);
        void SetIconSize(float value);
        void SetItemCornerRadius(float value);
        void SetItemMargin(float value);

        float ItemHeight() const noexcept
        {
            return m_itemHeight;
        }

        float InlineIndent() const noexcept
        {
            return m_indent;
        }

        float FontSize() const noexcept
        {
            return m_fontSize;
        }

        void SetSelectedBackColor(const Color& value);
        void SetSelectedTextColor(const Color& value);
        void SetHoverTextColor(const Color& value);
        void SetPressedTextColor(const Color& value);
        void SetOverflowIcon(const LKT::String& value);
        void SetExpandIcon(const LKT::String& value);

        void SetItemClickHandler(ItemClickHandler handler, void* context = nullptr) noexcept
        {
            m_click = handler;
            m_clickContext = context;
        }

        void SetSelectionChangedHandler(KeysChangedHandler handler, void* context = nullptr) noexcept
        {
            m_selectionChanged = handler;
            m_selectionContext = context;
        }

        void SetOpenChangedHandler(KeysChangedHandler handler, void* context = nullptr) noexcept
        {
            m_openChanged = handler;
            m_openContext = context;
        }

        void SetSubMenuTitleClickHandler(SubMenuTitleClickHandler handler, void* context = nullptr) noexcept
        {
            m_titleClick = handler;
            m_titleContext = context;
        }

        void AttachToWindow(Window* window) override;
        CursorKind QueryCursor(Point point) const noexcept override;
        bool AcceptsPointerAction(Point point) const noexcept override;

        bool IsInputEnabled() const noexcept override
        {
            return m_enabled;
        }

        bool ProvidesOpaqueCoverage(Rect&) const noexcept override
        {
            return false;
        }

        bool UsesCustomFocusVisual() const noexcept override
        {
            return true;
        }

        bool WantsPopupOwnerPointerRouting() const noexcept override
        {
            return true;
        }

        bool KeepOwnedPopupOnPointerDown() const noexcept override
        {
            return true;
        }

        void OnOwnedPopupClosed() override;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        bool ProcessAccessKey(wchar_t key) override;
        void OnMasterAnimationTick(unsigned long long now) override;

    protected:
        bool IsControlDisabled() const noexcept override
        {
            return !m_enabled;
        }

        Size MeasureOverride(const Size& available) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRenderBack(RenderContext& context) override;
        void OnRender(RenderContext& context) override;

    private:
        friend class NavigationItem;
        static constexpr int MaxDepth = 16;
        static constexpr int NoRow = -1, OverflowRow = -2;

        struct Row
        {
            NavigationItem* item = nullptr;
            int depth = 0;
            Rect rect{};
            bool hidden = false;
        };

        NavigationItem* Add(NavigationItemType type,
                            const LKT::String& key,
                            const LKT::String& label,
                            const LKT::String& icon,
                            const LKT::String& parentKey);
        bool BelongsTo(const NavigationItem* item, const NavigationItem* parent) const noexcept;
        bool EffectiveEnabled(const NavigationItem* item) const noexcept;
        bool HasSelectedDescendant(const NavigationItem* item) const noexcept;
        void ItemChanged(bool layout);
        void Refresh(bool layout);
        void ForgetPopup();
        void ClearModel() noexcept;

        bool InlineExpanded() const noexcept
        {
            return m_mode == NavigationMode::Inline && !m_collapsed;
        }

        bool UsesHoverSubMenus() const noexcept
        {
            return IsCollapsedRail() || m_trigger == NavigationSubMenuTrigger::Hover;
        }

        LKT::String CollapsedToolTip(int row) const;
        void ApplyCollapsedWidth();
        void BuildRows();
        void AppendRows(const LKT::PointerArray& children, int depth);
        void PositionRows();
        float RowHeight(const Row& row) const noexcept;
        float HeaderWidth(const NavigationItem* item) const;
        Rect Viewport() const noexcept;
        Rect RowBounds(int row) const noexcept;
        int HitRow(Point point) const noexcept;
        int RowFor(const NavigationItem* item) const noexcept;
        bool Actionable(int row) const noexcept;
        int NextRow(int current, int direction) const noexcept;
        void FocusRow(int row);
        void ActivateRow(int row, bool keyboard);
        void SetHover(int row, Point point);
        void NotifySelection();
        void NotifyOpen();
        ThemePalette Palette(NavigationTheme theme = NavigationTheme::Inherit) const noexcept;
        bool BuildPopup(PopupMenu& menu, const LKT::PointerArray& children, NavigationTheme theme);
        bool AppendPopupItem(PopupMenu& menu, const NavigationItem* item, NavigationTheme theme);
        bool ShowFlyout(NavigationItem* root, bool overflow, bool keyboard);
        NavigationItem* CommandItem(unsigned int id) const noexcept;
        static void PopupCommand(unsigned int id, void* context);
        static void PopupPath(const unsigned int* ids, int count, void* context);
        static void PopupRootKey(KeyEventArgs& args, void* context);

        LKT::PointerArray m_items, m_roots;
        Row* m_rows = nullptr;
        int m_rowCount = 0, m_rowCapacity = 0, m_updateDepth = 0;
        bool m_openNotifyPending = false;
        bool m_dirty = true;
        unsigned int m_nextCommand = 1;
        NavigationMode m_mode = NavigationMode::Vertical;
        NavigationTheme m_theme = NavigationTheme::Inherit;
        NavigationSubMenuTrigger m_trigger = NavigationSubMenuTrigger::Hover;
        bool m_collapsed = false, m_accordion = false, m_multiple = false, m_selectable = true, m_enabled = true;
        bool m_toolTips = true, m_switchingPopup = false, m_destroying = false;
        bool m_widthOverridden = false;
        float m_expandedWidth = -1.0f;
        float m_expandedOffset = 0.0f;
        float m_collapsedWidth = 64.0f, m_itemHeight = 40.0f, m_indent = 24.0f;
        float m_fontSize = 14.0f, m_iconSize = 18.0f, m_itemRadius = 6.0f, m_itemMargin = 4.0f;
        float m_contentHeight = 0.0f;
        ScrollState m_scroll;
        OverlayScrollBars m_overlay;
        int m_hot = NoRow, m_focusRow = NoRow, m_pressedRow = NoRow, m_overflowStart = -1, m_wheelRemainder = 0;
        Rect m_overflowRect{}, m_popupAnchor{};
        LKT::String m_focusKey;
        NavigationItem* m_popupRoot = nullptr;
        bool m_popupOverflow = false, m_keyboard = false, m_havePointer = false;
        Point m_pointer{};
        LKT::StringArray m_popupKeys;
        unsigned int m_openDelay = 100, m_closeDelay = 150;
        unsigned long long m_openDue = 0, m_closeDue = 0;
        int m_pendingRow = NoRow;
        bool m_pendingKeyboard = false;
        LKT::String m_overflowIcon = L"More", m_expandIcon;
        Color m_selectedBack{}, m_selectedText{}, m_hoverText{}, m_pressedText{};
        bool m_selectedBackExplicit = false, m_selectedTextExplicit = false, m_hoverTextExplicit = false,
             m_pressedTextExplicit = false;
        ItemClickHandler m_click = nullptr;
        void* m_clickContext = nullptr;
        KeysChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
        KeysChangedHandler m_openChanged = nullptr;
        void* m_openContext = nullptr;
        SubMenuTitleClickHandler m_titleClick = nullptr;
        void* m_titleContext = nullptr;
    };
}
