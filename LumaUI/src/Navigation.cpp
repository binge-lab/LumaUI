#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Core/Application.h>
#include <LumaKit/Core/Utility.h>
#include "MenuText.h"
#include <wchar.h>
#include <math.h>

namespace LUI
{
    namespace
    {
        bool HasKey(const LKT::StringArray& keys, const LKT::String& key)
        {
            for (LKT::usize i = 0; i < keys.Count(); ++i)
                if (keys[i] == key)
                    return true;
            return false;
        }

        bool SameKeys(const LKT::StringArray& a, const LKT::StringArray& b)
        {
            if (a.Count() != b.Count())
                return false;
            for (LKT::usize i = 0; i < a.Count(); ++i)
                if (a[i] != b[i])
                    return false;
            return true;
        }

        float Metric(float value, float low, float high, float fallback)
        {
            return value == value && value > -1000000.0f && value < 1000000.0f ? LKT::Clamp(value, low, high)
                                                                               : fallback;
        }
    }

    Navigation::Navigation()
    {
        SetFocusable(true);
        SetClipToBounds(true);
        SetPadding(Thickness(4.0f));
        m_overlay.SetStates(nullptr, &m_scroll);
    }

    Navigation::~Navigation()
    {
        m_destroying = true;
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        ForgetPopup();
        ClearModel();
        delete[] m_rows;
    }

    void Navigation::AttachToWindow(Window* window)
    {
        if (OwningWindow() != window)
        {
            if (OwningWindow())
            {
                ForgetPopup();
                OwningWindow()->UnregisterAnimationClient(this);
            }
            Control::AttachToWindow(window);
        }
        if (window)
            window->RegisterAnimationClient(this);
    }

    void Navigation::BeginUpdate() noexcept
    {
        if (CheckAccess())
            ++m_updateDepth;
    }

    void Navigation::EndUpdate()
    {
        if (!CheckAccess() || m_updateDepth == 0)
            return;
        if (--m_updateDepth == 0 && m_dirty)
            Refresh(true);
    }

    const NavigationItem* Navigation::RootAt(LKT::usize index) const noexcept
    {
        return static_cast<const NavigationItem*>(m_roots.At(index));
    }

    NavigationItem* Navigation::FindItem(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            NavigationItem* item = static_cast<NavigationItem*>(m_items.At(i));
            if (item->m_key == key)
                return item;
        }
        return nullptr;
    }

    NavigationItem* Navigation::CommandItem(unsigned int id) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            NavigationItem* item = static_cast<NavigationItem*>(m_items.At(i));
            if (item->m_command == id)
                return item;
        }
        return nullptr;
    }

    NavigationItem* Navigation::Add(NavigationItemType type,
                                    const LKT::String& key,
                                    const LKT::String& label,
                                    const LKT::String& icon,
                                    const LKT::String& parentKey)
    {
        if (!CheckAccess() || key.IsEmpty() || FindItem(key) || m_nextCommand == 0)
            return nullptr;
        NavigationItem* parent = parentKey.IsEmpty() ? nullptr : FindItem(parentKey);
        if (!parentKey.IsEmpty() &&
            (!parent || (parent->m_type != NavigationItemType::SubMenu && parent->m_type != NavigationItemType::Group)))
            return nullptr;
        int depth = 0;
        for (NavigationItem* p = parent; p; p = p->m_parent)
            if (++depth >= MaxDepth)
                return nullptr;
        NavigationItem* item = new NavigationItem();
        if (!item)
            return nullptr;
        item->m_owner = this;
        item->m_parent = parent;
        item->m_type = type;
        item->m_key = key;
        item->m_accessKey = MenuText::ParseMenuText(label, item->m_label);
        item->m_icon = icon;
        item->m_selectable = type == NavigationItemType::Item;
        item->m_command = m_nextCommand++;
        LKT::PointerArray& children = parent ? parent->m_children : m_roots;
        if (!m_items.Add(item))
        {
            delete item;
            return nullptr;
        }
        if (!children.Add(item))
        {
            m_items.RemoveAt(m_items.Count() - 1);
            delete item;
            return nullptr;
        }
        Refresh(true);
        return item;
    }

    NavigationItem* Navigation::AddItem(const LKT::String& key,
                                        const LKT::String& text,
                                        const LKT::String& icon,
                                        const LKT::String& parent)
    {
        return Add(NavigationItemType::Item, key, text, icon, parent);
    }

    NavigationItem* Navigation::AddSubMenu(const LKT::String& key,
                                           const LKT::String& text,
                                           const LKT::String& icon,
                                           const LKT::String& parent)
    {
        return Add(NavigationItemType::SubMenu, key, text, icon, parent);
    }

    NavigationItem* Navigation::AddGroup(const LKT::String& key, const LKT::String& text, const LKT::String& parent)
    {
        return Add(NavigationItemType::Group, key, text, LKT::String(), parent);
    }

    NavigationItem* Navigation::AddDivider(const LKT::String& parent, bool dashed)
    {
        wchar_t key[64]{};
        swprintf_s(key, 64, L"@divider-%u", m_nextCommand);
        NavigationItem* item = Add(NavigationItemType::Divider, LKT::String(key), LKT::String(), LKT::String(), parent);
        if (item)
            item->m_dashed = dashed;
        return item;
    }

    bool Navigation::BelongsTo(const NavigationItem* item, const NavigationItem* parent) const noexcept
    {
        for (const NavigationItem* p = item; p; p = p->m_parent)
            if (p == parent)
                return true;
        return false;
    }

    bool Navigation::EffectiveEnabled(const NavigationItem* item) const noexcept
    {
        if (!m_enabled || !item)
            return false;
        for (const NavigationItem* p = item; p; p = p->m_parent)
            if (!p->m_enabled)
                return false;
        return true;
    }

    bool Navigation::HasSelectedDescendant(const NavigationItem* parent) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            if (n->m_selected && BelongsTo(n, parent))
                return true;
        }
        return false;
    }

    void Navigation::ClearModel() noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            delete static_cast<NavigationItem*>(m_items.At(i));
        m_items.Clear();
        m_roots.Clear();
        m_rowCount = 0;
    }

    bool Navigation::RemoveItem(const LKT::String& key)
    {
        if (!CheckAccess())
            return false;
        NavigationItem* item = FindItem(key);
        if (!item)
            return false;
        const LKT::StringArray selectedBefore = SelectedKeys(), openBefore = OpenKeys();
        ForgetPopup();
        LKT::PointerArray doomed;
        // Gather before deleting: parent links must remain valid throughout this pass.
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            if (BelongsTo(static_cast<NavigationItem*>(m_items.At(i)), item))
                if (!doomed.Add(m_items.At(i)))
                    return false;
        LKT::PointerArray& children = item->m_parent ? item->m_parent->m_children : m_roots;
        for (LKT::usize i = 0; i < children.Count(); ++i)
            if (children.At(i) == item)
            {
                children.RemoveAt(i);
                break;
            }
        for (LKT::usize j = 0; j < doomed.Count(); ++j)
        {
            NavigationItem* d = static_cast<NavigationItem*>(doomed.At(j));
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
                if (m_items.At(i) == d)
                {
                    m_items.RemoveAt(i);
                    break;
                }
            delete d;
        }
        Refresh(true);
        if (!SameKeys(selectedBefore, SelectedKeys()))
            NotifySelection();
        if (!SameKeys(openBefore, OpenKeys()))
            NotifyOpen();
        return true;
    }

    void Navigation::ClearItems()
    {
        if (!CheckAccess())
            return;
        const bool selected = !SelectedKeys().IsEmpty(), opened = !OpenKeys().IsEmpty();
        ForgetPopup();
        ClearModel();
        m_focusKey.Clear();
        m_scroll.SetOffset(0);
        Refresh(true);
        if (selected)
            NotifySelection();
        if (opened)
            NotifyOpen();
    }

    void Navigation::ForgetPopup()
    {
        m_openDue = m_closeDue = 0;
        m_pendingRow = NoRow;
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->DetachPopupOwner(this);
        m_popupRoot = nullptr;
        m_popupOverflow = false;
        m_popupKeys.Clear();
    }

    void Navigation::ItemChanged(bool layout)
    {
        Refresh(layout);
    }

    void Navigation::Refresh(bool layout)
    {
        m_dirty = true;
        if (!m_popupKeys.IsEmpty())
            m_openNotifyPending = true;
        ForgetPopup();
        m_hot = m_pressedRow = NoRow;
        // A tooltip belonging to the old rail row must not survive an expand/rebuild.
        SetToolTip(LKT::String());
        if (OwningWindow())
            OwningWindow()->RefreshHoverToolTip(this);
        if (m_updateDepth > 0)
            return;
        BuildRows();
        PositionRows();
        InvalidateVisual();
        InvalidateCursor();
        if (layout)
            InvalidateLayout();
        if (m_openNotifyPending)
        {
            m_openNotifyPending = false;
            NotifyOpen();
        }
    }

    void Navigation::ApplyCollapsedWidth()
    {
        const bool rail = IsCollapsedRail();
        if (rail && !m_widthOverridden)
        {
            m_expandedWidth = Width();
            m_widthOverridden = true;
            UIElement::SetWidth(m_collapsedWidth);
        }
        else if (rail)
            UIElement::SetWidth(m_collapsedWidth);
        else if (m_widthOverridden)
        {
            m_widthOverridden = false;
            UIElement::SetWidth(m_expandedWidth);
        }
    }

    void Navigation::SetMode(NavigationMode value)
    {
        if (!CheckAccess() || m_mode == value)
            return;
        const LKT::StringArray before = OpenKeys();
        ForgetPopup();
        m_mode = value;
        m_scroll.SetOffset(0);
        ApplyCollapsedWidth();
        Refresh(true);
        NotifyPropertyChanged(L"Mode");
        if (!SameKeys(before, OpenKeys()))
            NotifyOpen();
    }

    void Navigation::SetCollapsed(bool value)
    {
        if (!CheckAccess() || m_collapsed == value)
            return;
        const LKT::StringArray before = OpenKeys();
        const bool wasRail = IsCollapsedRail();
        if (!wasRail && value && m_mode != NavigationMode::Horizontal)
            m_expandedOffset = m_scroll.Offset();
        ForgetPopup();
        m_collapsed = value;
        if (IsCollapsedRail())
            m_scroll.SetOffset(0.0f);
        ApplyCollapsedWidth();
        Refresh(true);
        if (IsCollapsedRail())
            EnsureItemVisible(SelectedKey());
        else if (wasRail)
            SetVerticalOffset(m_expandedOffset);
        NotifyPropertyChanged(L"Collapsed");
        NotifyPropertyChanged(L"InlineCollapsed");
        if (!SameKeys(before, OpenKeys()))
            NotifyOpen();
    }

    void Navigation::SetInlineCollapsed(bool value)
    {
        SetCollapsed(value);
    }

    void Navigation::SetWidth(float value) noexcept
    {
        if (!CheckAccess())
            return;
        if (m_widthOverridden)
        {
            m_expandedWidth = value;
            return;
        }
        UIElement::SetWidth(value);
    }

    void Navigation::SetCollapsedWidth(float value)
    {
        if (!CheckAccess())
            return;
        m_collapsedWidth = Metric(value, 32, 240, 64);
        ApplyCollapsedWidth();
        Refresh(true);
    }

    void Navigation::SetAccordion(bool value)
    {
        if (!CheckAccess() || m_accordion == value)
            return;
        m_accordion = value;
        if (value)
        {
            // Preserve the first open branch per level; close sibling branches atomically.
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                NavigationItem* a = static_cast<NavigationItem*>(m_items.At(i));
                if (!a->m_open)
                    continue;
                for (LKT::usize j = i + 1; j < m_items.Count(); ++j)
                {
                    NavigationItem* b = static_cast<NavigationItem*>(m_items.At(j));
                    if (b->m_open && a->m_parent == b->m_parent)
                        for (LKT::usize k = 0; k < m_items.Count(); ++k)
                        {
                            NavigationItem* n = static_cast<NavigationItem*>(m_items.At(k));
                            if (BelongsTo(n, b))
                                n->m_open = false;
                        }
                }
            }
        }
        Refresh(true);
        NotifyOpen();
    }

    void Navigation::SetMultiple(bool value)
    {
        if (!CheckAccess() || m_multiple == value)
            return;
        const LKT::StringArray before = SelectedKeys();
        m_multiple = value;
        if (!value)
        {
            bool found = false;
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
                if (n->m_selected)
                {
                    if (found)
                        n->m_selected = false;
                    found = true;
                }
            }
        }
        Refresh(false);
        if (!SameKeys(before, SelectedKeys()))
            NotifySelection();
    }

    void Navigation::SetSelectable(bool value)
    {
        if (CheckAccess() && m_selectable != value)
        {
            m_selectable = value;
            Refresh(false);
        }
    }

    void Navigation::SetEnabled(bool value)
    {
        if (CheckAccess() && m_enabled != value)
        {
            m_enabled = value;
            Refresh(false);
        }
    }

    void Navigation::SetTheme(NavigationTheme value)
    {
        if (CheckAccess() && m_theme != value)
        {
            m_theme = value;
            Refresh(false);
        }
    }

    void Navigation::SetTriggerSubMenuAction(NavigationSubMenuTrigger value)
    {
        if (CheckAccess() && m_trigger != value)
        {
            const bool opened = !m_popupKeys.IsEmpty();
            m_trigger = value;
            ForgetPopup();
            m_hot = NoRow;
            if (opened)
                NotifyOpen();
        }
    }

    LKT::String Navigation::CollapsedToolTip(int row) const
    {
        if (!m_toolTips || !IsCollapsedRail() || row < 0 || row >= m_rowCount)
            return {};
        const NavigationItem* item = m_rows[row].item;
        // A flyout already supplies the label; avoid a competing native Tooltip.
        if (item->m_type == NavigationItemType::SubMenu && !item->m_children.IsEmpty() && EffectiveEnabled(item))
            return {};
        return item->m_title.IsEmpty() ? item->m_label : item->m_title;
    }

    void Navigation::SetCollapsedToolTips(bool value)
    {
        if (!CheckAccess() || m_toolTips == value)
            return;
        m_toolTips = value;
        SetToolTip(CollapsedToolTip(m_hot));
        if (OwningWindow())
            OwningWindow()->RefreshHoverToolTip(this);
    }

    void Navigation::SetSubMenuOpenDelay(unsigned int value)
    {
        if (CheckAccess())
            m_openDelay = (value > 5000u ? 5000u : value);
    }

    void Navigation::SetSubMenuCloseDelay(unsigned int value)
    {
        if (CheckAccess())
            m_closeDelay = (value > 5000u ? 5000u : value);
    }

    void Navigation::SetItemHeight(float v)
    {
        if (CheckAccess())
        {
            m_itemHeight = Metric(v, 24, 128, 40);
            Refresh(true);
        }
    }

    void Navigation::SetInlineIndent(float v)
    {
        if (CheckAccess())
        {
            m_indent = Metric(v, 0, 128, 24);
            Refresh(true);
        }
    }

    void Navigation::SetFontSize(float v)
    {
        if (CheckAccess())
        {
            m_fontSize = Metric(v, 8, 48, 14);
            Refresh(true);
        }
    }

    void Navigation::SetIconSize(float v)
    {
        if (CheckAccess())
        {
            m_iconSize = Metric(v, 8, 64, 18);
            Refresh(true);
        }
    }

    void Navigation::SetItemCornerRadius(float v)
    {
        if (CheckAccess())
        {
            m_itemRadius = Metric(v, 0, 32, 6);
            InvalidateVisual();
        }
    }

    void Navigation::SetItemMargin(float v)
    {
        if (CheckAccess())
        {
            m_itemMargin = Metric(v, 0, 24, 4);
            Refresh(true);
        }
    }

    void Navigation::SetSelectedBackColor(const Color& v)
    {
        if (CheckAccess())
        {
            m_selectedBack = v;
            m_selectedBackExplicit = true;
            InvalidateVisual();
        }
    }

    void Navigation::SetSelectedTextColor(const Color& v)
    {
        if (CheckAccess())
        {
            m_selectedText = v;
            m_selectedTextExplicit = true;
            InvalidateVisual();
        }
    }

    void Navigation::SetHoverTextColor(const Color& v)
    {
        if (CheckAccess())
        {
            m_hoverText = v;
            m_hoverTextExplicit = true;
            InvalidateVisual();
        }
    }

    void Navigation::SetPressedTextColor(const Color& v)
    {
        if (CheckAccess())
        {
            m_pressedText = v;
            m_pressedTextExplicit = true;
            InvalidateVisual();
        }
    }

    void Navigation::SetOverflowIcon(const LKT::String& v)
    {
        if (CheckAccess())
        {
            m_overflowIcon = v;
            InvalidateVisual();
        }
    }

    void Navigation::SetExpandIcon(const LKT::String& v)
    {
        if (CheckAccess())
        {
            m_expandIcon = v;
            InvalidateVisual();
        }
    }

    LKT::StringArray Navigation::SelectedKeys() const
    {
        LKT::StringArray keys;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            if (n->m_selected)
                keys.Add(n->m_key);
        }
        return keys;
    }

    LKT::String Navigation::SelectedKey() const
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            if (n->m_selected)
                return n->m_key;
        }
        return {};
    }

    bool Navigation::IsSelected(const LKT::String& key) const noexcept
    {
        const NavigationItem* n = FindItem(key);
        return n && n->m_selected;
    }

    void Navigation::NotifySelection()
    {
        NotifyPropertyChanged(L"SelectedKey");
        NotifyPropertyChanged(L"SelectedKeys");
        if (m_selectionChanged)
        {
            const LKT::StringArray keys = SelectedKeys();
            m_selectionChanged(*this, keys, m_selectionContext);
        }
    }

    void Navigation::NotifyOpen()
    {
        if (m_destroying || m_switchingPopup)
            return;
        NotifyPropertyChanged(L"OpenKeys");
        if (m_openChanged)
        {
            const LKT::StringArray keys = OpenKeys();
            m_openChanged(*this, keys, m_openContext);
        }
    }

    bool Navigation::SetSelectedKey(const LKT::String& key, bool notify)
    {
        LKT::StringArray keys;
        if (!key.IsEmpty())
            keys.Add(key);
        return SetSelectedKeys(keys, notify);
    }

    bool Navigation::SetSelectedKeys(const LKT::StringArray& keys, bool notify)
    {
        if (!CheckAccess())
            return false;
        int unique = 0;
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            const NavigationItem* n = FindItem(keys[i]);
            if (!n || n->m_type != NavigationItemType::Item || !n->m_selectable)
                return false;
            bool seen = false;
            for (LKT::usize j = 0; j < i; ++j)
                if (keys[i] == keys[j])
                    seen = true;
            if (!seen)
                ++unique;
        }
        if (!m_multiple && unique > 1)
            return false;
        bool changed = false;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            bool selected = HasKey(keys, n->m_key);
            if (n->m_selected != selected)
            {
                n->m_selected = selected;
                changed = true;
            }
        }
        if (changed)
        {
            InvalidateVisual();
            if (notify)
                NotifySelection();
        }
        return true;
    }

    bool Navigation::InvokeItem(const LKT::String& key)
    {
        if (!CheckAccess())
            return false;
        NavigationItem* n = FindItem(key);
        if (!n || n->m_type != NavigationItemType::Item || !EffectiveEnabled(n))
            return false;
        const LKT::String copy = n->m_key;
        if (m_selectable && n->m_selectable)
        {
            LKT::StringArray keys = m_multiple ? SelectedKeys() : LKT::StringArray();
            if (m_multiple && n->m_selected)
            {
                for (LKT::usize i = 0; i < keys.Count(); ++i)
                    if (keys[i] == copy)
                    {
                        keys.RemoveAt(i);
                        break;
                    }
            }
            else
                keys.Add(copy);
            SetSelectedKeys(keys, true);
        }
        // A selection callback can remove or replace items. Use the copied key, not n.
        if (FindItem(copy) && m_click)
            m_click(*this, copy, m_clickContext);
        return true;
    }

    bool Navigation::GetKeyPath(const LKT::String& key, LKT::StringArray& path) const
    {
        path.Clear();
        const NavigationItem* n = FindItem(key);
        if (!n)
            return false;
        for (; n; n = n->m_parent)
            if (!path.Add(n->m_key))
                return false;
        return true;
    }

    LKT::StringArray Navigation::OpenKeys() const
    {
        if (!InlineExpanded())
            return m_popupKeys;
        LKT::StringArray keys;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            if (n->m_type == NavigationItemType::SubMenu && n->m_open)
                keys.Add(n->m_key);
        }
        return keys;
    }

    bool Navigation::SetOpenKeys(const LKT::StringArray& keys, bool notify)
    {
        if (!CheckAccess())
            return false;
        LKT::StringArray desired;
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            NavigationItem* n = FindItem(keys[i]);
            if (!n || n->m_type != NavigationItemType::SubMenu)
                return false;
            for (; n; n = n->m_parent)
                if (n->m_type == NavigationItemType::SubMenu && !HasKey(desired, n->m_key))
                    desired.Add(n->m_key);
        }
        if (m_accordion)
            for (LKT::usize i = 0; i < desired.Count(); ++i)
                for (LKT::usize j = i + 1; j < desired.Count(); ++j)
                    if (FindItem(desired[i])->m_parent == FindItem(desired[j])->m_parent)
                        return false;
        bool changed = false;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            const bool value = HasKey(desired, n->m_key);
            if (n->m_open != value)
            {
                n->m_open = value;
                changed = true;
            }
        }
        if (changed)
        {
            Refresh(true);
            if (notify)
                NotifyOpen();
        }
        return true;
    }

    bool Navigation::SetItemOpen(const LKT::String& key, bool value, bool notify)
    {
        if (!CheckAccess())
            return false;
        NavigationItem* item = FindItem(key);
        if (!item || item->m_type != NavigationItemType::SubMenu)
            return false;
        LKT::StringArray desired;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const NavigationItem* n = static_cast<NavigationItem*>(m_items.At(i));
            if (!n->m_open || n->m_type != NavigationItemType::SubMenu)
                continue;
            if (!value && BelongsTo(n, item))
                continue;
            bool conflicting = false;
            if (value && m_accordion)
                for (const NavigationItem* p = item; p; p = p->m_parent)
                    if (p->m_type == NavigationItemType::SubMenu)
                        for (const NavigationItem* q = n; q; q = q->m_parent)
                            if (q != p && q->m_type == NavigationItemType::SubMenu && q->m_parent == p->m_parent)
                                conflicting = true;
            if (!conflicting)
                desired.Add(n->m_key);
        }
        if (value && !HasKey(desired, key))
            desired.Add(key);
        return SetOpenKeys(desired, notify);
    }

    ThemePalette Navigation::Palette(NavigationTheme requested) const noexcept
    {
        NavigationTheme theme = requested == NavigationTheme::Inherit ? m_theme : requested;
        if (theme == NavigationTheme::Light)
            return CreateThemePalette(ThemeKind::Light);
        if (theme == NavigationTheme::Dark)
            return CreateThemePalette(ThemeKind::Dark);
        return OwningWindow() ? OwningWindow()->ThemePaletteValue() : CreateThemePalette(ThemeKind::Dark);
    }

    bool Navigation::AppendPopupItem(PopupMenu& menu, const NavigationItem* item, NavigationTheme theme)
    {
        if (item->m_type == NavigationItemType::Divider)
        {
            if (!menu.AddSeparator())
                return false;
            menu.SetItemPresentation(menu.ItemCount() - 1, false, false, false, item->m_dashed);
            return true;
        }
        if (item->m_type == NavigationItemType::Group)
        {
            if (!menu.AddGroupLabel(item->m_label))
                return false;
            return BuildPopup(menu, item->m_children, theme);
        }
        const LKT::String label = MenuText::RestoreMenuText(item->m_label, item->m_accessKey);
        if (item->m_type == NavigationItemType::SubMenu)
        {
            PopupMenu* sub = menu.AddSubMenu(item->m_command, label, item->m_icon, EffectiveEnabled(item));
            if (!sub)
                return false;
            if (!BuildPopup(*sub, item->m_children, item->m_theme == NavigationTheme::Inherit ? theme : item->m_theme))
                return false;
        }
        else if (!menu.AddItem(item->m_command, label, item->m_icon, item->m_extra, EffectiveEnabled(item)))
            return false;
        return menu.SetItemPresentation(menu.ItemCount() - 1, HasSelectedDescendant(item), item->m_danger);
    }

    bool Navigation::BuildPopup(PopupMenu& menu, const LKT::PointerArray& items, NavigationTheme theme)
    {
        menu.SetPalette(Palette(theme));
        menu.SetSubMenuBehavior(!UsesHoverSubMenus(), m_openDelay, m_closeDelay);
        for (LKT::usize i = 0; i < items.Count(); ++i)
            if (!AppendPopupItem(menu, static_cast<const NavigationItem*>(items.At(i)), theme))
                return false;
        return true;
    }

    bool Navigation::ShowFlyout(NavigationItem* root, bool overflow, bool keyboard)
    {
        Window* window = OwningWindow();
        if (!window || !window->Handle() || !m_enabled || m_updateDepth > 0)
            return false;
        // Opening a second popup from inside the existing popup would destroy its owner.
        for (UIElement* p = this; p; p = p->Parent())
            if (p == window->PopupContent())
                return false;
        // Programmatic and hover opening must establish the same root as a click;
        // root-arrow navigation in the flyout must not reuse a stale row index.
        FocusRow(overflow ? OverflowRow : RowFor(root));
        Rect anchor = overflow ? m_overflowRect : ItemBounds(root ? root->m_key : LKT::String());
        if (anchor.width <= 0 || anchor.height <= 0)
            return false;
        PopupMenu menu;
        if (overflow)
        {
            menu.SetPalette(Palette());
            menu.SetSubMenuBehavior(!UsesHoverSubMenus(), m_openDelay, m_closeDelay);
            for (int i = m_overflowStart; i < m_rowCount; ++i)
                if (i >= 0 && !AppendPopupItem(menu, m_rows[i].item, NavigationTheme::Inherit))
                    return false;
        }
        else if (!root || !EffectiveEnabled(root) || !BuildPopup(menu, root->m_children, root->m_theme))
            return false;
        if (menu.ItemCount() == 0)
            return false;
        menu.SetLeadingAlignment(true);
        menu.SetPathChangedHandler(&PopupPath, this);
        menu.SetRootKeyHandler(&PopupRootKey, this);
        m_switchingPopup = true;
        m_openDue = m_closeDue = 0;
        m_pendingRow = NoRow;
        const bool opened = menu.ShowAdjacent(*window,
                                              anchor,
                                              m_mode == NavigationMode::Horizontal ? PopupMenuPlacement::Bottom
                                                                                   : PopupMenuPlacement::Right,
                                              &PopupCommand,
                                              this,
                                              this,
                                              0.0f);
        m_switchingPopup = false;
        if (!opened)
        {
            m_popupRoot = nullptr;
            m_popupOverflow = false;
            m_popupKeys.Clear();
            return false;
        }
        m_popupAnchor = anchor;
        m_popupRoot = root;
        m_popupOverflow = overflow;
        m_popupKeys.Clear();
        if (root)
            m_popupKeys.Add(root->m_key);
        m_keyboard = keyboard;
        if (keyboard)
        {
            POINT screen{};
            if (::GetCursorPos(&screen))
            {
                m_pointer = window->ScreenPixelToClientDip(screen);
                m_havePointer = true;
            }
        }
        InvalidateVisual();
        NotifyOpen();
        if (keyboard && window->IsPopupOpenFor(this))
        {
            KeyEventArgs key{};
            key.virtualKey = VK_HOME;
            window->PopupContent()->OnKeyDown(key);
        }
        return true;
    }

    bool Navigation::OpenSubMenu(const LKT::String& key, bool keyboard)
    {
        if (!CheckAccess())
            return false;
        NavigationItem* item = FindItem(key);
        if (!item || !EffectiveEnabled(item) || item->m_type != NavigationItemType::SubMenu)
            return false;
        if (InlineExpanded())
            return SetItemOpen(key, true);
        // Flyouts begin at a rendered top-level item; descendants open through the shared menu.
        if (RowFor(item) < 0)
            return false;
        if (m_rows[RowFor(item)].hidden)
            return ShowFlyout(nullptr, true, keyboard);
        return ShowFlyout(item, false, keyboard);
    }

    void Navigation::CloseSubMenus()
    {
        if (!CheckAccess())
            return;
        ForgetPopup();
        InvalidateVisual();
        NotifyOpen();
    }

    void Navigation::OnOwnedPopupClosed()
    {
        if (m_switchingPopup || m_destroying)
            return;
        m_popupRoot = nullptr;
        m_popupOverflow = false;
        m_popupKeys.Clear();
        m_openDue = m_closeDue = 0;
        m_pendingRow = NoRow;
        InvalidateVisual();
        NotifyOpen();
    }

    void Navigation::PopupCommand(unsigned int id, void* context)
    {
        Navigation* nav = static_cast<Navigation*>(context);
        if (!nav || !nav->OwningWindow() || !nav->OwningWindow()->IsPopupOpenFor(nav))
            return;
        NavigationItem* n = nav->CommandItem(id);
        if (!n)
            return;
        const LKT::String key = n->m_key;
        nav->InvokeItem(key);
    }

    void Navigation::PopupPath(const unsigned int* ids, int count, void* context)
    {
        Navigation* nav = static_cast<Navigation*>(context);
        if (!nav || nav->m_switchingPopup)
            return;
        LKT::StringArray keys;
        if (nav->m_popupRoot)
            keys.Add(nav->m_popupRoot->m_key);
        for (int i = 0; i < count; ++i)
        {
            NavigationItem* n = nav->CommandItem(ids[i]);
            if (n)
                keys.Add(n->m_key);
        }
        if (!SameKeys(keys, nav->m_popupKeys))
        {
            nav->m_popupKeys = keys;
            nav->NotifyOpen();
        }
    }

    void Navigation::PopupRootKey(KeyEventArgs& args, void* context)
    {
        Navigation* nav = static_cast<Navigation*>(context);
        if (!nav)
            return;
        if (nav->m_mode != NavigationMode::Horizontal)
        {
            if (args.virtualKey == VK_LEFT)
            {
                args.handled = true;
                nav->CloseSubMenus();
                nav->Focus();
            }
            return;
        }
        if (args.virtualKey != VK_LEFT && args.virtualKey != VK_RIGHT)
            return;
        args.handled = true;
        nav->FocusRow(nav->NextRow(nav->m_focusRow, args.virtualKey == VK_RIGHT ? 1 : -1));
        nav->m_pendingRow = nav->m_focusRow;
        nav->m_pendingKeyboard = true;
        nav->m_openDue = ::GetTickCount64() + 1;
    }

    float Navigation::HeaderWidth(const NavigationItem* n) const
    {
        RenderContext measure(nullptr, Application::Current() ? Application::Current()->DWriteFactory() : nullptr);
        float text = measure.MeasureText(n->m_label, m_fontSize).width;
        if (text <= 0)
            text = static_cast<float>(n->m_label.Length()) * m_fontSize * 0.6f;
        float extra = 0;
        if (!n->m_extra.IsEmpty())
        {
            extra = measure.MeasureText(n->m_extra, 12).width;
            if (extra <= 0)
                extra = static_cast<float>(n->m_extra.Length()) * 7;
            extra += 12;
        }
        return LKT::Max(48.0f,
                        32.0f + text + extra + (n->m_icon.IsEmpty() ? 0 : m_iconSize + 10) +
                            (n->m_type == NavigationItemType::SubMenu ? 18.0f : 0.0f));
    }

    void Navigation::AppendRows(const LKT::PointerArray& items, int depth)
    {
        for (LKT::usize i = 0; i < items.Count(); ++i)
        {
            NavigationItem* n = static_cast<NavigationItem*>(items.At(i));
            if ((m_mode == NavigationMode::Horizontal || IsCollapsedRail()) && n->m_type == NavigationItemType::Divider)
                continue;
            // Groups are organizational labels, not additional navigation levels.
            // Suppress their labels in a rail, keeping their first-level actions only.
            const bool skipGroup =
                n->m_type == NavigationItemType::Group && (IsCollapsedRail() || m_mode == NavigationMode::Horizontal);
            if (!skipGroup && m_rowCount < m_rowCapacity)
                m_rows[m_rowCount++] = {n, depth, {}, false};
            if (n->m_type == NavigationItemType::Group)
                AppendRows(n->m_children, depth);
            else if (n->m_type == NavigationItemType::SubMenu && InlineExpanded() && n->m_open)
                AppendRows(n->m_children, depth + 1);
        }
    }

    void Navigation::BuildRows()
    {
        if (!m_dirty)
            return;
        const int needed = static_cast<int>(m_items.Count());
        if (needed > m_rowCapacity)
        {
            Row* rows = new Row[needed];
            if (!rows)
                return;
            delete[] m_rows;
            m_rows = rows;
            m_rowCapacity = needed;
        }
        m_rowCount = 0;
        AppendRows(m_roots, 0);
        m_dirty = false;
    }

    float Navigation::RowHeight(const Row& row) const noexcept
    {
        return row.item->m_type == NavigationItemType::Divider
                   ? 9.0f
                   : (row.item->m_type == NavigationItemType::Group ? 30.0f : m_itemHeight + 2 * m_itemMargin);
    }

    Rect Navigation::Viewport() const noexcept
    {
        return {Bounds().x + m_padding.left,
                Bounds().y + m_padding.top,
                LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right),
                LKT::Max(0.0f, Bounds().height - m_padding.top - m_padding.bottom)};
    }

    void Navigation::PositionRows()
    {
        const Rect view = Viewport();
        m_contentHeight = 0;
        m_overflowStart = -1;
        m_overflowRect = {};
        if (m_mode == NavigationMode::Horizontal)
        {
            float total = 0;
            for (int i = 0; i < m_rowCount; ++i)
            {
                m_rows[i].rect = {total, 0, HeaderWidth(m_rows[i].item), view.height};
                m_rows[i].hidden = false;
                total += m_rows[i].rect.width;
            }
            if (total > view.width)
            {
                const float width = LKT::Min(44.0f, view.width);
                float limit = view.width - width;
                for (int i = 0; i < m_rowCount; ++i)
                    if (m_rows[i].rect.x + m_rows[i].rect.width > limit)
                    {
                        m_overflowStart = i;
                        break;
                    }
                if (m_overflowStart < 0)
                    m_overflowStart = 0;
                for (int i = m_overflowStart; i < m_rowCount; ++i)
                    m_rows[i].hidden = true;
                m_overflowRect = {view.x + limit, view.y, width, view.height};
            }
            m_scroll.SetMetrics(view.height, view.height);
        }
        else
        {
            for (int i = 0; i < m_rowCount; ++i)
            {
                const float h = RowHeight(m_rows[i]);
                m_rows[i].rect = {0, m_contentHeight, view.width, h};
                m_rows[i].hidden = false;
                m_contentHeight += h;
            }
            m_scroll.SetMetrics(view.height, m_contentHeight);
        }
        m_overlay.SetBounds(view);
        const NavigationItem* item = FindItem(m_focusKey);
        int focus = RowFor(item);
        while (item && focus < 0)
        {
            item = item->m_parent;
            focus = RowFor(item);
        }
        if (focus >= 0)
            m_focusRow = m_rows[focus].hidden ? OverflowRow : focus;
        else if (m_focusRow != OverflowRow)
            m_focusRow = NoRow;
        if (m_focusRow == OverflowRow && m_overflowStart < 0)
            m_focusRow = NextRow(NoRow, 1);
    }

    Size Navigation::MeasureOverride(const Size& available)
    {
        BuildRows();
        float height = 0, width = 0;
        for (int i = 0; i < m_rowCount; ++i)
        {
            if (m_mode == NavigationMode::Horizontal)
                width += HeaderWidth(m_rows[i].item);
            else
                height += RowHeight(m_rows[i]);
        }
        if (m_mode == NavigationMode::Horizontal)
            height = m_itemHeight + 2 * m_itemMargin;
        else
            width = IsCollapsedRail() ? m_collapsedWidth - m_padding.left - m_padding.right : 240.0f;
        return {LKT::Min(available.width, width + m_padding.left + m_padding.right),
                LKT::Min(available.height, height + m_padding.top + m_padding.bottom)};
    }

    void Navigation::ArrangeOverride(const Size&)
    {
        BuildRows();
        PositionRows();
        if (!m_switchingPopup && OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
        {
            const Rect anchor =
                m_popupOverflow ? m_overflowRect : ItemBounds(m_popupRoot ? m_popupRoot->m_key : LKT::String());
            // A resized/reflowed owner closes its anchored flyout rather than leaving a stale anchor.
            // Do not close on every Arrange; PopupMenu itself requests layout while opening columns.
            if (anchor.width <= 0 || anchor.height <= 0 || anchor.x != m_popupAnchor.x || anchor.y != m_popupAnchor.y ||
                anchor.width != m_popupAnchor.width || anchor.height != m_popupAnchor.height)
                CloseSubMenus();
        }
    }

    int Navigation::RowFor(const NavigationItem* item) const noexcept
    {
        if (!item)
            return NoRow;
        for (int i = 0; i < m_rowCount; ++i)
            if (m_rows[i].item == item)
                return i;
        return NoRow;
    }

    Rect Navigation::RowBounds(int index) const noexcept
    {
        if (index == OverflowRow)
            return m_overflowRect;
        if (index < 0 || index >= m_rowCount || m_rows[index].hidden)
            return {};
        Rect rect = m_rows[index].rect;
        const Rect view = Viewport();
        rect.x += view.x;
        rect.y += view.y - (m_mode == NavigationMode::Horizontal ? 0 : m_scroll.Offset());
        return rect;
    }

    Rect Navigation::ItemBounds(const LKT::String& key) const noexcept
    {
        return RowBounds(RowFor(FindItem(key)));
    }

    bool Navigation::Actionable(int row) const noexcept
    {
        if (!m_enabled)
            return false;
        if (row == OverflowRow)
            return m_overflowStart >= 0 && m_overflowRect.width > 0;
        if (row < 0 || row >= m_rowCount || m_rows[row].hidden)
            return false;
        const NavigationItem* n = m_rows[row].item;
        return EffectiveEnabled(n) &&
               (n->m_type == NavigationItemType::Item || n->m_type == NavigationItemType::SubMenu);
    }

    int Navigation::HitRow(Point point) const noexcept
    {
        if (!Viewport().Contains(point))
            return NoRow;
        if (m_overflowStart >= 0 && m_overflowRect.Contains(point))
            return OverflowRow;
        for (int i = 0; i < m_rowCount; ++i)
            if (!m_rows[i].hidden && RowBounds(i).Contains(point))
                return i;
        return NoRow;
    }

    CursorKind Navigation::QueryCursor(Point point) const noexcept
    {
        if (!m_enabled)
            return CursorKind::Arrow;
        if (m_overlay.IsInteractiveAt(point))
            return CursorKind::Arrow;
        return Actionable(HitRow(point)) ? CursorKind::Hand : CursorKind::Arrow;
    }

    bool Navigation::AcceptsPointerAction(Point point) const noexcept
    {
        return m_enabled && (m_overlay.IsInteractiveAt(point) || Actionable(HitRow(point)));
    }

    int Navigation::NextRow(int current, int direction) const noexcept
    {
        const int count = m_rowCount + (m_overflowStart >= 0 ? 1 : 0);
        if (count == 0)
            return NoRow;
        int i = current == OverflowRow ? m_rowCount : current;
        if (i < 0)
            i = direction > 0 ? -1 : 0;
        for (int tries = 0; tries < count; ++tries)
        {
            i += direction;
            if (i < 0)
                i = count - 1;
            if (i >= count)
                i = 0;
            int row = i == m_rowCount ? OverflowRow : i;
            if (Actionable(row))
                return row;
        }
        return NoRow;
    }

    void Navigation::FocusRow(int row)
    {
        if (!Actionable(row))
        {
            m_focusRow = NoRow;
            m_focusKey.Clear();
            return;
        }
        m_focusRow = row;
        m_focusKey = row >= 0 ? m_rows[row].item->m_key : LKT::String();
        m_keyboard = true;
        if (row >= 0 && m_mode != NavigationMode::Horizontal)
        {
            Rect r = m_rows[row].rect;
            float offset = m_scroll.Offset();
            if (r.y < offset)
                offset = r.y;
            else if (r.y + r.height > offset + m_scroll.Viewport())
                offset = r.y + r.height - m_scroll.Viewport();
            m_scroll.SetOffset(offset);
        }
        InvalidateVisual();
    }

    LKT::String Navigation::HoveredKey() const
    {
        return m_hot >= 0 && m_hot < m_rowCount ? m_rows[m_hot].item->m_key : LKT::String();
    }

    LKT::String Navigation::FocusedKey() const
    {
        return m_focusRow >= 0 && m_focusRow < m_rowCount ? m_rows[m_focusRow].item->m_key : LKT::String();
    }

    void Navigation::SetVerticalOffset(float value)
    {
        if (CheckAccess() && m_scroll.SetOffset(value))
        {
            const bool opened = !m_popupKeys.IsEmpty();
            m_hot = m_pressedRow = NoRow;
            ForgetPopup();
            InvalidateVisual();
            InvalidateCursor();
            if (opened)
                NotifyOpen();
        }
    }

    void Navigation::EnsureItemVisible(const LKT::String& key)
    {
        if (!CheckAccess())
            return;
        NavigationItem* n = FindItem(key);
        if (!n)
            return;
        if (InlineExpanded())
        {
            NavigationItem* p = n->m_parent;
            while (p && p->m_type != NavigationItemType::SubMenu)
                p = p->m_parent;
            if (p)
                SetItemOpen(p->m_key, true);
            // An OpenChanged callback may rebuild/remove the requested item.
            n = FindItem(key);
            if (!n)
                return;
        }
        int row = RowFor(n);
        // A selected descendant is represented by its rendered ancestor in a rail.
        while (IsCollapsedRail() && n && row < 0)
        {
            n = n->m_parent;
            row = RowFor(n);
        }
        if (row >= 0 && m_mode != NavigationMode::Horizontal)
        {
            const Rect r = m_rows[row].rect;
            float offset = m_scroll.Offset();
            if (r.y < offset)
                offset = r.y;
            else if (r.y + r.height > offset + m_scroll.Viewport())
                offset = r.y + r.height - m_scroll.Viewport();
            m_scroll.SetOffset(offset);
            InvalidateVisual();
        }
    }

    void Navigation::ActivateRow(int row, bool keyboard)
    {
        if (!Actionable(row))
            return;
        FocusRow(row);
        m_keyboard = keyboard;
        if (row == OverflowRow)
        {
            ShowFlyout(nullptr, true, keyboard);
            return;
        }
        NavigationItem* item = m_rows[row].item;
        const LKT::String key = item->m_key;
        if (item->m_type == NavigationItemType::SubMenu)
        {
            if (InlineExpanded())
                SetItemOpen(key, !item->m_open);
            else if (m_popupRoot == item && OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            {
                // A click must not dismiss the flyout just opened by rail hover.
                if (!IsCollapsedRail())
                    CloseSubMenus();
                else if (keyboard)
                {
                    KeyEventArgs keyArgs{};
                    keyArgs.virtualKey = VK_HOME;
                    OwningWindow()->PopupContent()->OnKeyDown(keyArgs);
                }
            }
            else
                ShowFlyout(item, false, keyboard);
            if (FindItem(key) && m_titleClick)
                m_titleClick(*this, key, m_titleContext);
        }
        else
        {
            if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
                CloseSubMenus();
            InvokeItem(key);
        }
    }

    void Navigation::SetHover(int row, Point point)
    {
        if (row == m_hot)
            return;
        m_hot = row;
        InvalidateVisual();
        m_openDue = 0;
        m_pendingRow = NoRow;
        SetToolTip(CollapsedToolTip(row));
        if (OwningWindow())
            OwningWindow()->RefreshHoverToolTip(this);
        if (!InlineExpanded() && UsesHoverSubMenus() && Actionable(row))
        {
            NavigationItem* n = row >= 0 ? m_rows[row].item : nullptr;
            const bool alreadyOpen = OwningWindow() && OwningWindow()->IsPopupOpenFor(this) &&
                                     (row == OverflowRow ? m_popupOverflow : m_popupRoot == n);
            if (!alreadyOpen && (row == OverflowRow || (n && n->m_type == NavigationItemType::SubMenu)))
            {
                m_pendingRow = row;
                m_pendingKeyboard = false;
                m_openDue = ::GetTickCount64() + (m_openDelay ? m_openDelay : 1u);
            }
        }
        (void)point;
    }

    void Navigation::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value);
        InvalidateAnimationVisual();
    }

    void Navigation::OnMouseMove(MouseEventArgs& args)
    {
        if (m_keyboard && m_havePointer && args.position.x == m_pointer.x && args.position.y == m_pointer.y)
            return;
        const bool moved = !m_havePointer || args.position.x != m_pointer.x || args.position.y != m_pointer.y;
        m_pointer = args.position;
        m_havePointer = true;
        m_keyboard = false;
        if (m_overlay.IsDragging())
        {
            if (m_overlay.OnMouseMove(args.position))
            {
                m_hot = NoRow;
                InvalidateVisual();
                InvalidateCursor();
            }
            args.handled = true;
            return;
        }
        const int row = m_overlay.IsInteractiveAt(args.position) ? NoRow : HitRow(args.position);
        // Escape/activation may have closed a flyout without changing its old hot row.
        // Re-arm only after actual pointer movement, never on a stationary layout refresh.
        if (moved && row == m_hot && !m_openDue && !InlineExpanded() && UsesHoverSubMenus() && Actionable(row) &&
            (!OwningWindow() || !OwningWindow()->IsPopupOpenFor(this)) &&
            (row == OverflowRow || m_rows[row].item->m_type == NavigationItemType::SubMenu))
            m_hot = NoRow;
        SetHover(row, args.position);
    }

    void Navigation::OnMouseLeave(MouseEventArgs&)
    {
        m_hot = NoRow;
        m_openDue = 0;
        m_pendingRow = NoRow;
        SetToolTip(LKT::String());
        m_overlay.SetPointerWithin(false);
        InvalidateVisual();
    }

    void Navigation::OnMouseDown(MouseEventArgs& args)
    {
        if (!m_enabled)
            return;
        m_keyboard = false;
        m_openDue = 0;
        m_pendingRow = NoRow;
        if (m_overlay.OnMouseDown(args.position))
        {
            m_pressedRow = NoRow;
            InvalidateVisual();
            args.handled = true;
            return;
        }
        const int row = HitRow(args.position);
        if (!Actionable(row))
            return;
        m_pressedRow = row;
        m_hot = row;
        FocusRow(row);
        m_keyboard = false;
        InvalidateVisual();
        args.handled = true;
    }

    void Navigation::OnMouseUp(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseUp())
        {
            m_pressedRow = NoRow;
            InvalidateVisual();
            args.handled = true;
            return;
        }
        const int pressed = m_pressedRow;
        m_pressedRow = NoRow;
        InvalidateVisual();
        if (pressed != NoRow)
        {
            args.handled = true;
            if (HitRow(args.position) == pressed)
                ActivateRow(pressed, false);
        }
    }

    void Navigation::OnMouseCaptureLost()
    {
        m_pressedRow = NoRow;
        m_overlay.OnMouseUp();
        InvalidateVisual();
    }

    void Navigation::OnMouseWheel(MouseWheelEventArgs& args)
    {
        if (!m_enabled || m_mode == NavigationMode::Horizontal || m_scroll.MaxOffset() <= 0)
            return;
        const long long sum = static_cast<long long>(m_wheelRemainder) + args.delta;
        m_wheelRemainder = static_cast<int>(sum % 120);
        SetVerticalOffset(m_scroll.Offset() - static_cast<float>(sum / 120) * m_itemHeight * 3);
        args.handled = true;
    }

    void Navigation::OnGotFocus(FocusEventArgs&)
    {
        if (!Actionable(m_focusRow))
        {
            int row = RowFor(FindItem(SelectedKey()));
            FocusRow(Actionable(row) ? row : NextRow(NoRow, 1));
        }
        else
            InvalidateVisual();
    }

    void Navigation::OnLostFocus(FocusEventArgs&)
    {
        m_pressedRow = NoRow;
        InvalidateVisual();
    }

    bool Navigation::ProcessAccessKey(wchar_t key)
    {
        if (!m_enabled || !WasRenderedInCurrentWindowPass())
            return false;
        if (key == 0)
            return false; // Leave global F10/Alt menu entry to MenuBar.
        key = MenuText::NormalizeAccessKey(key);
        for (int i = 0; i < m_rowCount; ++i)
            if (Actionable(i) && m_rows[i].item->m_accessKey &&
                MenuText::NormalizeAccessKey(m_rows[i].item->m_accessKey) == key)
            {
                Focus();
                ActivateRow(i, true);
                return true;
            }
        return false;
    }

    void Navigation::OnKeyDown(KeyEventArgs& args)
    {
        if (!m_enabled || args.control || args.alt)
            return;
        m_openDue = 0;
        m_pendingRow = NoRow;
        m_keyboard = true;
        if (OwningWindow())
        {
            POINT screen{};
            if (::GetCursorPos(&screen))
            {
                m_pointer = OwningWindow()->ScreenPixelToClientDip(screen);
                m_havePointer = true;
            }
        }
        const unsigned int key = args.virtualKey;
        if (key == VK_ESCAPE)
        {
            OnMouseCaptureLost();
            CloseSubMenus();
            args.handled = true;
            return;
        }
        const bool horizontal = m_mode == NavigationMode::Horizontal;
        if (key == VK_HOME || key == VK_END || (!horizontal && (key == VK_UP || key == VK_DOWN)) ||
            (horizontal && (key == VK_LEFT || key == VK_RIGHT)))
        {
            FocusRow(NextRow(key == VK_HOME || key == VK_END ? NoRow : m_focusRow,
                             key == VK_END || key == VK_UP || key == VK_LEFT ? -1 : 1));
            args.handled = true;
            return;
        }
        if (key == VK_NEXT || key == VK_PRIOR)
        {
            const int step =
                LKT::Max(1, static_cast<int>(m_scroll.Viewport() / LKT::Max(1.0f, m_itemHeight + 2 * m_itemMargin)));
            for (int i = 0; i < step; ++i)
                FocusRow(NextRow(m_focusRow, key == VK_NEXT ? 1 : -1));
            args.handled = true;
            return;
        }
        if (key == VK_RETURN || key == VK_SPACE)
        {
            args.handled = true;
            if (!args.repeat)
                ActivateRow(Actionable(m_focusRow) ? m_focusRow : NextRow(NoRow, 1), true);
            return;
        }
        if (key == VK_RIGHT || key == VK_DOWN)
        {
            if (!Actionable(m_focusRow))
                FocusRow(NextRow(NoRow, 1));
            if (m_focusRow == OverflowRow)
            {
                args.handled = true;
                ShowFlyout(nullptr, true, true);
                return;
            }
            NavigationItem* n = m_focusRow >= 0 ? m_rows[m_focusRow].item : nullptr;
            if (n && n->m_type == NavigationItemType::SubMenu)
            {
                args.handled = true;
                const LKT::String k = n->m_key;
                if (InlineExpanded())
                {
                    if (!n->m_open)
                        SetItemOpen(k, true);
                    else
                        FocusRow(NextRow(m_focusRow, 1));
                }
                else
                    ShowFlyout(n, false, true);
            }
            return;
        }
        if (key == VK_LEFT && InlineExpanded() && m_focusRow >= 0)
        {
            NavigationItem* n = m_rows[m_focusRow].item;
            args.handled = true;
            if (n->m_type == NavigationItemType::SubMenu && n->m_open)
                SetItemOpen(n->m_key, false);
            else
            {
                n = n->m_parent;
                while (n && n->m_type != NavigationItemType::SubMenu)
                    n = n->m_parent;
                if (n)
                    FocusRow(RowFor(n));
            }
            return;
        }
        if (key >= L'A' && key <= L'Z')
            args.handled = ProcessAccessKey(static_cast<wchar_t>(key));
    }

    void Navigation::OnMasterAnimationTick(unsigned long long now)
    {
        Window* w = OwningWindow();
        if (!w)
            return;
        if (m_openDue && now >= m_openDue)
        {
            const int row = m_pendingRow;
            const bool keyboard = m_pendingKeyboard;
            m_openDue = 0;
            m_pendingRow = NoRow;
            if (Actionable(row) && WasRenderedInCurrentWindowPass() && (keyboard || row == m_hot))
            {
                if (row == OverflowRow)
                    ShowFlyout(nullptr, true, keyboard);
                else if (m_rows[row].item->m_type == NavigationItemType::SubMenu)
                    ShowFlyout(m_rows[row].item, false, keyboard);
                else if (keyboard)
                {
                    CloseSubMenus();
                    Focus();
                }
            }
        }
        if (!w->IsPopupOpenFor(this) || !UsesHoverSubMenus())
        {
            m_closeDue = 0;
            return;
        }
        POINT screen{};
        if (!::GetCursorPos(&screen))
            return;
        const Point p = w->ScreenPixelToClientDip(screen);
        if (m_keyboard)
        {
            if (!m_havePointer || (p.x == m_pointer.x && p.y == m_pointer.y))
            {
                m_closeDue = 0;
                return;
            }
            m_keyboard = false;
        }
        const int row = HitRow(p);
        const bool anchor = m_popupOverflow ? row == OverflowRow : (row >= 0 && m_rows[row].item == m_popupRoot);
        const bool inside = w->PopupContent() && w->PopupContent()->ContainsPopupPoint(p);
        if (anchor || inside || m_openDue)
        {
            m_closeDue = 0;
            return;
        }
        if (!m_closeDue)
            m_closeDue = now + (m_closeDelay ? m_closeDelay : 1u);
        else if (now >= m_closeDue)
            CloseSubMenus();
    }

    void Navigation::OnRenderBack(RenderContext& context)
    {
        if (BackBrush())
            context.FillRoundedRectangle(Bounds(), CornerRadius(), *BackBrush());
        else
            context.FillRoundedRectangle(
                Bounds(), CornerRadius(), HasExplicitBackColor() ? BackColor() : Palette().surface);
    }

    void Navigation::OnRender(RenderContext& context)
    {
        const ThemePalette palette = Palette();
        const Rect viewport = Viewport();
        context.PushClip(viewport);
        const bool horizontal = m_mode == NavigationMode::Horizontal, collapsed = IsCollapsedRail();
        const int count = m_rowCount + (m_overflowStart >= 0 ? 1 : 0);
        for (int index = 0; index < count; ++index)
        {
            const bool overflow = index == m_rowCount;
            const int rIndex = overflow ? OverflowRow : index;
            if (!overflow && m_rows[index].hidden)
                continue;
            Rect row = RowBounds(rIndex);
            if (row.width <= 0 || row.height <= 0 || row.y + row.height <= viewport.y ||
                row.y >= viewport.y + viewport.height || !context.IsRectVisible(row))
                continue;
            const NavigationItem* n = overflow ? nullptr : m_rows[index].item;
            const int depth = overflow ? 0 : m_rows[index].depth;
            if (n && n->m_type == NavigationItemType::Divider)
            {
                context.DrawLine({row.x + 12, row.y + 4},
                                 {row.x + LKT::Max(12.0f, row.width - 12), row.y + 4},
                                 palette.border,
                                 1,
                                 n->m_dashed ? StrokeStyle::Dash : StrokeStyle::Solid);
                continue;
            }
            if (n && n->m_type == NavigationItemType::Group)
            {
                context.DrawText(
                    n->m_label, {row.x + 16, row.y, LKT::Max(0.0f, row.width - 32), row.height}, 12, palette.mutedText);
                continue;
            }
            bool selected = n ? HasSelectedDescendant(n) : false;
            if (overflow)
                for (int i = m_overflowStart; i < m_rowCount; ++i)
                    if (HasSelectedDescendant(m_rows[i].item))
                        selected = true;
            const bool enabled = Actionable(rIndex), hot = enabled && m_hot == rIndex,
                       pressed = enabled && m_pressedRow == rIndex && m_hot == rIndex;
            Rect box = {row.x + 2,
                        row.y + (horizontal ? 2 : m_itemMargin),
                        LKT::Max(0.0f, row.width - 4),
                        LKT::Max(0.0f, row.height - 2 * (horizontal ? 2 : m_itemMargin))};
            Color fill = Color::Transparent();
            if (selected && !horizontal)
                fill = m_selectedBackExplicit ? m_selectedBack : palette.selection;
            if (hot)
                fill = HasExplicitHoverBackColor() ? HoverBackColor() : palette.surfaceHover;
            if (pressed)
                fill = HasExplicitPressedBackColor() ? PressedBackColor() : palette.selection;
            if (HasExplicitBackColor())
                fill.a = LKT::Min(fill.a, BackColor().a);
            if (fill.a > 0)
                context.FillRoundedRectangle(box, m_itemRadius, fill);
            Color text = m_foregroundExplicit ? m_foreground : palette.text;
            if (selected)
                text = m_selectedTextExplicit ? m_selectedText : palette.accent;
            if (hot)
                text = m_hoverTextExplicit ? m_hoverText : (horizontal ? palette.accent : text);
            if (pressed)
                text = m_pressedTextExplicit ? m_pressedText : palette.accent;
            if (n && n->m_danger)
                text = palette.danger;
            if (!enabled)
            {
                text = palette.mutedText;
                text.a *= 0.6f;
            }
            if (selected)
            {
                if (horizontal)
                    context.FillRectangle({box.x + 8, box.y + box.height - 2, LKT::Max(0.0f, box.width - 16), 2}, text);
                else if (n && (n->m_selected || collapsed))
                    context.FillRoundedRectangle({box.x, box.y + 6, 3, LKT::Max(0.0f, box.height - 12)}, 1.5f, text);
            }
            if ((hot && m_hoverBorderExplicit) || (pressed && m_pressedBorderExplicit))
                context.DrawRoundedRectangle(box,
                                             m_itemRadius,
                                             pressed && m_pressedBorderExplicit ? m_pressedBorderColor
                                                                                : m_hoverBorderColor,
                                             1);
            const float indent = InlineExpanded() ? depth * m_indent : 0;
            float left = box.x + 14 + indent;
            const float size = LKT::Min(m_iconSize, LKT::Max(0.0f, box.height - 8));
            if (collapsed || overflow)
            {
                const LKT::String icon = overflow ? m_overflowIcon : n->m_icon;
                // A rail is strictly icon-only, including entries without a custom icon.
                const wchar_t* glyph = !icon.IsEmpty() ? icon.CStr()
                                                       : (overflow                                   ? L"More"
                                                          : n->m_type == NavigationItemType::SubMenu ? L"Menu"
                                                                                                     : L"File");
                Icon::DrawNamed(context,
                                glyph,
                                {box.x + (box.width - size) * 0.5f, box.y + (box.height - size) * 0.5f, size, size},
                                text);
            }
            else
            {
                if (n && !n->m_icon.IsEmpty())
                {
                    Icon::DrawNamed(
                        context, n->m_icon.CStr(), {left, box.y + (box.height - size) * 0.5f, size, size}, text);
                    left += size + 10;
                }
                const bool sub = n && n->m_type == NavigationItemType::SubMenu;
                float right = box.x + box.width - 14 - (sub ? 22 : 0);
                if (n && !n->m_extra.IsEmpty() && right - left > 60)
                {
                    const float extra = LKT::Min(80.0f, (right - left) * 0.4f);
                    context.DrawText(n->m_extra,
                                     {right - extra, box.y, extra, box.height},
                                     12,
                                     palette.mutedText,
                                     DWRITE_TEXT_ALIGNMENT_TRAILING);
                    right -= extra + 10;
                }
                if (n && right > left)
                    MenuText::DrawAccessText(context,
                                             n->m_label,
                                             n->m_accessKey,
                                             {left, box.y, right - left, box.height},
                                             m_fontSize,
                                             text,
                                             DWRITE_TEXT_ALIGNMENT_LEADING);
                if (sub && box.width > 30)
                {
                    const wchar_t* icon =
                        m_expandIcon.IsEmpty()
                            ? (InlineExpanded() ? (n->m_open ? L"Down" : L"Right") : (horizontal ? L"Down" : L"Right"))
                            : m_expandIcon.CStr();
                    Icon::DrawNamed(
                        context, icon, {box.x + box.width - 28, box.y + (box.height - 14) * 0.5f, 14, 14}, text);
                }
            }
            if (IsFocused() && m_keyboard && m_focusRow == rIndex)
                context.DrawRoundedRectangle(
                    {box.x + 1, box.y + 1, LKT::Max(0.0f, box.width - 2), LKT::Max(0.0f, box.height - 2)},
                    m_itemRadius,
                    palette.focus,
                    1,
                    StrokeStyle::Dash);
        }
        if (!horizontal)
            m_overlay.Draw(context, palette.border, palette.mutedText);
        context.PopClip();
    }
}
