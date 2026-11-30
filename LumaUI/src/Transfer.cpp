#include <LumaUI/UI/Transfer.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Text/StringUtil.h>
#include "TransferListSource.h"
#include <wctype.h>
#include <wchar.h>

namespace
{
    unsigned int SideIndex(LUI::TransferDirection side)
    {
        return side == LUI::TransferDirection::Target ? 1u : 0u;
    }

    bool ContainsInsensitive(const LKT::String& value, const LKT::String& query)
    {
        if (query.IsEmpty())
            return true;
        if (query.Length() > value.Length())
            return false;
        for (LKT::usize i = 0; i + query.Length() <= value.Length(); ++i)
        {
            bool match = true;
            for (LKT::usize j = 0; j < query.Length(); ++j)
            {
                if (towlower(value[i + j]) != towlower(query[j]))
                {
                    match = false;
                    break;
                }
            }
            if (match)
                return true;
        }
        return false;
    }

    bool HasKey(const LKT::StringArray& keys, const LKT::String& key)
    {
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            if (keys[i] == key)
                return true;
        }
        return false;
    }
}

namespace LUI
{
    Transfer::Transfer()
    {
        SetClipToBounds(true);
        for (unsigned int i = 0; i < 2; ++i)
        {
            m_sources[i] = new TransferListSource();
            m_sources[i]->owner = this;
            m_sources[i]->target = i == 1;
            m_headers[i] = new CheckBox();
            m_headers[i]->SetStateChangedHandler(&Transfer::HeaderChanged, m_sources[i]);
            AddChild(m_headers[i]);
            m_searches[i] = new TextBox();
            m_searches[i]->SetPlaceholder(L"Search");
            m_searches[i]->SetAllowClear(true);
            m_searches[i]->SetTextChangedHandler(&Transfer::SearchChanged, m_sources[i]);
            AddChild(m_searches[i]);
            m_lists[i] = new ListView();
            m_lists[i]->SetViewMode(ListViewMode::List);
            m_lists[i]->SetListLayout(ListViewListLayout::SingleColumn);
            m_lists[i]->SetRowHeight(34.0f);
            m_lists[i]->SetGridLinesVisible(false);
            m_lists[i]->SetAlternatingRows(false);
            m_lists[i]->SetDataSource(m_sources[i], false);
            m_lists[i]->SetItemRenderHandler(&Transfer::DrawRow, m_sources[i]);
            m_lists[i]->SetItemInvokedHandler(&Transfer::RowInvoked, m_sources[i]);
            AddChild(m_lists[i]);
            m_moveButtons[i] = new Button();
            m_moveButtons[i]->SetText(L"");
            m_moveButtons[i]->SetIcon(i == 0 ? L"Right" : L"Left");
            m_moveButtons[i]->SetToolTip(i == 0 ? L"Move checked items to target" : L"Return checked items");
            m_moveButtons[i]->SetClickHandler(&Transfer::MoveClicked, this);
            AddChild(m_moveButtons[i]);
            m_previousButtons[i] = new Button();
            m_previousButtons[i]->SetText(L"");
            m_previousButtons[i]->SetIcon(L"Left");
            m_previousButtons[i]->SetClickHandler(&Transfer::PageClicked, m_sources[i]);
            AddChild(m_previousButtons[i]);
            m_nextButtons[i] = new Button();
            m_nextButtons[i]->SetText(L"");
            m_nextButtons[i]->SetIcon(L"Right");
            m_nextButtons[i]->SetClickHandler(&Transfer::PageClicked, m_sources[i]);
            AddChild(m_nextButtons[i]);
        }
        UpdateHeaders();
    }

    Transfer::~Transfer()
    {
        // Sources must remain alive until ListView stops referencing them.
        for (unsigned int i = 0; i < 2; ++i)
        {
            m_lists[i]->AttachToWindow(nullptr);
            m_lists[i]->SetDataSource(nullptr, false);
            delete m_sources[i];
        }
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            delete static_cast<TransferItem*>(m_items.At(i));
    }

    const TransferItem* Transfer::ItemAt(LKT::usize index) const noexcept
    {
        return index < m_items.Count() ? static_cast<const TransferItem*>(m_items.At(index)) : nullptr;
    }

    TransferItem* Transfer::FindItem(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            TransferItem* item = static_cast<TransferItem*>(m_items.At(i));
            if (item->key == key)
                return item;
        }
        return nullptr;
    }

    void Transfer::BeginUpdate() noexcept
    {
        if (CheckAccess())
            ++m_batch;
    }

    void Transfer::EndUpdate()
    {
        if (!CheckAccess() || !m_batch)
            return;
        --m_batch;
        if (!m_batch && m_dirty)
            RebuildViews();
    }

    int Transfer::AddItem(const LKT::String& key, const LKT::String& title,
                          const LKT::String& description, bool disabled)
    {
        if (!CheckAccess() || key.IsEmpty() || FindItem(key))
            return -1;
        TransferItem* item = new TransferItem();
        item->key = key;
        item->title = title;
        item->description = description;
        item->disabled = disabled;
        if (!m_items.Add(item))
        {
            delete item;
            return -1;
        }
        const int index = static_cast<int>(m_items.Count()) - 1;
        DataChanged();
        return index;
    }

    bool Transfer::RemoveItem(const LKT::String& key)
    {
        if (!CheckAccess())
            return false;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            TransferItem* item = static_cast<TransferItem*>(m_items.At(i));
            if (item->key == key)
            {
                // Clear view references before invalidating/deleting their source data.
                for (unsigned int side = 0; side < 2; ++side)
                    m_sources[side]->rows.Clear();
                m_items.RemoveAt(i);
                delete item;
                DataChanged();
                return true;
            }
        }
        return false;
    }

    void Transfer::ClearItems()
    {
        if (!CheckAccess())
            return;
        for (unsigned int side = 0; side < 2; ++side)
            m_sources[side]->rows.Clear();
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            delete static_cast<TransferItem*>(m_items.At(i));
        m_items.Clear();
        DataChanged();
    }

    bool Transfer::SetItemDisabled(const LKT::String& key, bool value)
    {
        if (!CheckAccess())
            return false;
        TransferItem* item = FindItem(key);
        if (!item)
            return false;
        item->disabled = value;
        if (value)
            item->selected = false;
        DataChanged();
        return true;
    }

    bool Transfer::SetTargetKeys(const LKT::StringArray& keys)
    {
        if (!CheckAccess())
            return false;
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            if (!FindItem(keys[i]))
                return false;
        }
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            TransferItem* item = static_cast<TransferItem*>(m_items.At(i));
            item->target = HasKey(keys, item->key);
            item->selected = false;
        }
        DataChanged();
        return true;
    }

    LKT::StringArray Transfer::GetTargetKeys() const
    {
        LKT::StringArray result;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const TransferItem* item = ItemAt(i);
            if (item->target)
                result.Add(item->key);
        }
        return result;
    }

    bool Transfer::SetSelectedKeys(const LKT::StringArray& keys)
    {
        if (!CheckAccess())
            return false;
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            const TransferItem* item = FindItem(keys[i]);
            if (!item || item->disabled)
                return false;
        }
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            TransferItem* item = static_cast<TransferItem*>(m_items.At(i));
            item->selected = !item->disabled && HasKey(keys, item->key);
        }
        UpdateHeaders();
        InvalidateVisual();
        return true;
    }

    LKT::StringArray Transfer::GetSelectedKeys(TransferDirection side) const
    {
        LKT::StringArray keys;
        const bool target = side == TransferDirection::Target;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const TransferItem* item = ItemAt(i);
            if (item->target == target && item->selected && !item->disabled)
                keys.Add(item->key);
        }
        return keys;
    }

    bool Transfer::SelectItem(const LKT::String& key, bool selected)
    {
        if (!CheckAccess() || !m_enabled)
            return false;
        TransferItem* item = FindItem(key);
        if (!item || item->disabled || item->selected == selected)
            return false;
        item->selected = selected;
        UpdateHeaders();
        InvalidateVisual();
        RaiseSelectionChanged();
        return true;
    }

    void Transfer::SelectAll(TransferDirection side, bool selected)
    {
        if (!CheckAccess() || !m_enabled)
            return;
        TransferListSource* source = m_sources[SideIndex(side)];
        bool changed = false;
        for (LKT::usize i = 0; i < source->rows.Count(); ++i)
        {
            TransferItem* item = source->ItemAt(static_cast<int>(i));
            if (!item->disabled && item->selected != selected)
            {
                item->selected = selected;
                changed = true;
            }
        }
        UpdateHeaders();
        InvalidateVisual();
        if (changed)
            RaiseSelectionChanged();
    }

    bool Transfer::MoveSelected(TransferDirection destination)
    {
        if (!CheckAccess() || !m_enabled)
            return false;
        const bool toTarget = destination == TransferDirection::Target;
        LKT::StringArray moved;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const TransferItem* item = ItemAt(i);
            if (item->selected && !item->disabled && item->target != toTarget && !moved.Add(item->key))
                return false;
        }
        if (moved.IsEmpty())
            return false;
        for (LKT::usize i = 0; i < moved.Count(); ++i)
        {
            TransferItem* item = FindItem(moved[i]);
            item->target = toTarget;
            item->selected = false;
        }
        DataChanged();
        NotifyPropertyChanged(L"TargetKeys");
        RaiseSelectionChanged();
        if (m_changed)
            m_changed(*this, destination, moved, m_changeContext);
        return true;
    }

    bool Transfer::RemoveTarget(const LKT::String& key)
    {
        if (!CheckAccess() || !m_enabled)
            return false;
        TransferItem* item = FindItem(key);
        if (!item || !item->target || item->disabled)
            return false;
        LKT::StringArray moved;
        if (!moved.Add(key))
            return false;
        item->target = false;
        item->selected = false;
        DataChanged();
        NotifyPropertyChanged(L"TargetKeys");
        RaiseSelectionChanged();
        if (m_changed)
            m_changed(*this, TransferDirection::Source, moved, m_changeContext);
        return true;
    }

    void Transfer::DataChanged()
    {
        m_dirty = true;
        if (!m_batch)
            RebuildViews();
    }

    void Transfer::RebuildViews()
    {
        if (m_refreshing)
            return;
        m_refreshing = true;
        m_dirty = false;
        for (unsigned int side = 0; side < 2; ++side)
        {
            TransferListSource* source = m_sources[side];
            source->rows.Clear();
            LKT::PointerArray filtered;
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                TransferItem* item = static_cast<TransferItem*>(m_items.At(i));
                if (item->target != (side == 1))
                    continue;
                const bool accepted = m_filter ?
                    m_filter(*this, *item, source->query, side == 0 ? TransferDirection::Source :
                             TransferDirection::Target, m_filterContext) :
                    (ContainsInsensitive(item->title, source->query) ||
                     ContainsInsensitive(item->description, source->query));
                if (accepted)
                    filtered.Add(item);
            }
            source->filteredCount = static_cast<unsigned int>(filtered.Count());
            source->pageCount = m_pageSize && source->filteredCount ?
                1u + (source->filteredCount - 1u) / m_pageSize : 1u;
            source->page = (source->page < source->pageCount ? source->page : source->pageCount - 1);
            const unsigned int first = m_pageSize ? source->page * m_pageSize : 0;
            const unsigned int end = m_pageSize ? (source->filteredCount < first + m_pageSize ? source->filteredCount : first + m_pageSize) : source->filteredCount;
            for (unsigned int i = first; i < end; ++i)
                source->rows.Add(filtered.At(i));
            m_lists[side]->SetSelectedIndex(-1);
            m_lists[side]->RefreshView();
        }
        m_refreshing = false;
        UpdateHeaders();
        InvalidateLayout();
        InvalidateVisual();
    }

    void Transfer::UpdateHeaders()
    {
        const bool wasRefreshing = m_refreshing;
        m_refreshing = true;
        unsigned int checkedBySide[2]{};
        for (unsigned int side = 0; side < 2; ++side)
        {
            unsigned int total = 0, checked = 0, eligible = 0, visibleChecked = 0;
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                const TransferItem* item = ItemAt(i);
                if (item->target == (side == 1))
                {
                    ++total;
                    if (item->selected && !item->disabled)
                        ++checked;
                }
            }
            TransferListSource* source = m_sources[side];
            for (LKT::usize i = 0; i < source->rows.Count(); ++i)
            {
                const TransferItem* item = source->ItemAt(static_cast<int>(i));
                if (!item->disabled)
                {
                    ++eligible;
                    if (item->selected)
                        ++visibleChecked;
                }
            }
            checkedBySide[side] = checked;
            wchar_t count[80]{};
            swprintf_s(count, 80, L"  %u / %u", checked, total);
            LKT::String label = side == 0 ? m_sourceTitle : m_targetTitle;
            label.Append(count);
            if (m_headers[side]->Text() != label)
                m_headers[side]->SetText(label);
            m_headers[side]->SetEnabled(m_enabled && m_showSelectAll && eligible > 0);
            m_headers[side]->SetState(visibleChecked == 0 ? CheckState::Unchecked :
                (visibleChecked == eligible ? CheckState::Checked : CheckState::Indeterminate));
            m_previousButtons[side]->SetEnabled(m_enabled && source->page > 0);
            m_nextButtons[side]->SetEnabled(m_enabled && source->page + 1 < source->pageCount);
        }
        m_moveButtons[0]->SetEnabled(m_enabled && checkedBySide[0] > 0);
        m_moveButtons[1]->SetEnabled(m_enabled && checkedBySide[1] > 0);
        m_moveButtons[1]->SetIcon(m_oneWay ? L"Delete" : L"Left");
        m_moveButtons[1]->SetToolTip(m_oneWay ? L"Remove checked target items" : L"Return checked items");
        m_refreshing = wasRefreshing;
    }

    void Transfer::SetShowSearch(bool value)
    {
        if (CheckAccess())
        {
            m_showSearch = value;
            InvalidateLayout();
            InvalidateVisual();
        }
    }

    void Transfer::SetShowSelectAll(bool value)
    {
        if (CheckAccess())
        {
            m_showSelectAll = value;
            UpdateHeaders();
            InvalidateVisual();
        }
    }

    void Transfer::SetOneWay(bool value)
    {
        if (CheckAccess())
        {
            m_oneWay = value;
            UpdateHeaders();
            InvalidateVisual();
        }
    }

    void Transfer::SetEnabled(bool value)
    {
        if (!CheckAccess())
            return;
        m_enabled = value;
        if (!value && OwningWindow())
        {
            for (UIElement* node = OwningWindow()->FocusedElement(); node; node = node->Parent())
            {
                if (node == this)
                {
                    OwningWindow()->FocusElement(nullptr);
                    break;
                }
            }
        }
        UpdateHeaders();
        InvalidateVisual();
    }

    void Transfer::SetTitles(const LKT::String& source, const LKT::String& target)
    {
        if (!CheckAccess())
            return;
        m_sourceTitle = source;
        m_targetTitle = target;
        UpdateHeaders();
    }

    void Transfer::SetSearch(TransferDirection side, const LKT::String& query)
    {
        if (!CheckAccess())
            return;
        const unsigned int index = SideIndex(side);
        m_sources[index]->query = query;
        m_sources[index]->page = 0;
        m_refreshing = true;
        if (m_searches[index]->Text() != query)
            m_searches[index]->SetText(query);
        m_refreshing = false;
        RebuildViews();
    }

    LKT::String Transfer::Search(TransferDirection side) const
    {
        return m_sources[SideIndex(side)]->query;
    }

    void Transfer::SetPageSize(unsigned int value)
    {
        if (!CheckAccess())
            return;
        m_pageSize = value > 100000 ? 100000 : value;
        m_sources[0]->page = m_sources[1]->page = 0;
        DataChanged();
    }

    void Transfer::SetPage(TransferDirection side, unsigned int page)
    {
        if (!CheckAccess())
            return;
        m_sources[SideIndex(side)]->page = (page < m_sources[SideIndex(side)]->pageCount ? page : m_sources[SideIndex(side)]->pageCount - 1);
        DataChanged();
    }

    unsigned int Transfer::Page(TransferDirection side) const noexcept
    {
        return m_sources[SideIndex(side)]->page;
    }

    unsigned int Transfer::PageCount(TransferDirection side) const noexcept
    {
        return m_sources[SideIndex(side)]->pageCount;
    }

    void Transfer::SetChangedHandler(ChangedHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_changed = handler;
            m_changeContext = context;
        }
    }

    void Transfer::SetSelectionChangedHandler(SelectionChangedHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_selectionChanged = handler;
            m_selectionContext = context;
        }
    }

    void Transfer::SetFilterHandler(FilterHandler handler, void* context)
    {
        if (!CheckAccess())
            return;
        m_filter = handler;
        m_filterContext = context;
        DataChanged();
    }

    void Transfer::SetSearchHandler(SearchHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_searchChanged = handler;
            m_searchContext = context;
        }
    }

    void Transfer::RaiseSelectionChanged()
    {
        if (m_selectionChanged)
        {
            const LKT::StringArray source = GetSelectedKeys(TransferDirection::Source);
            const LKT::StringArray target = GetSelectedKeys(TransferDirection::Target);
            m_selectionChanged(*this, source, target, m_selectionContext);
        }
    }

    void Transfer::RowInvoked(ListView&, int index, const LKT::String&, void* context)
    {
        TransferListSource* source = static_cast<TransferListSource*>(context);
        TransferItem* item = source->ItemAt(index);
        if (item)
            source->owner->SelectItem(item->key, !item->selected);
    }

    void Transfer::DrawRow(ListView&, RenderContext& context, int index,
                           const LKT::String&, const Rect& bounds, void* data)
    {
        TransferListSource* source = static_cast<TransferListSource*>(data);
        Transfer* owner = source->owner;
        const TransferItem* item = source->ItemAt(index);
        if (!item)
            return;
        const Color border = owner->ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100, 100, 100));
        Color foreground = owner->ResolveThemeColor(ThemeColorRole::Text, Color::Black());
        Color accent = owner->ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
        if (item->disabled)
        {
            foreground.a *= 0.4f;
            accent.a *= 0.4f;
        }
        const Rect check{bounds.x + 4.0f, bounds.y + (bounds.height - 14.0f) * 0.5f, 14.0f, 14.0f};
        if (item->selected)
        {
            context.FillRoundedRectangle(check, 3.0f, accent);
            Icon::DrawNamed(context, L"Check", check, Color::White());
        }
        else
            context.DrawRoundedRectangle(check, 3.0f, border, 1.0f);
        context.DrawText(item->title, {bounds.x + 26.0f, bounds.y, LKT::Max(0.0f, bounds.width - 30.0f), bounds.height},
                         14.0f, foreground);
    }

    void Transfer::HeaderChanged(CheckBox&, CheckState state, void* context)
    {
        TransferListSource* source = static_cast<TransferListSource*>(context);
        if (!source->owner->m_refreshing)
            source->owner->SelectAll(source->target ? TransferDirection::Target : TransferDirection::Source,
                                     state == CheckState::Checked);
    }

    void Transfer::SearchChanged(TextBox& sender, void* context)
    {
        TransferListSource* source = static_cast<TransferListSource*>(context);
        Transfer* owner = source->owner;
        if (owner->m_refreshing)
            return;
        const LKT::String query = sender.Text();
        const TransferDirection direction = source->target ? TransferDirection::Target : TransferDirection::Source;
        owner->SetSearch(direction, query);
        if (owner->m_searchChanged)
            owner->m_searchChanged(*owner, direction, query, owner->m_searchContext);
    }

    void Transfer::MoveClicked(Button& sender, RoutedEventArgs& event, void* context)
    {
        event.handled = true;
        Transfer* owner = static_cast<Transfer*>(context);
        owner->MoveSelected(&sender == owner->m_moveButtons[0] ? TransferDirection::Target : TransferDirection::Source);
    }

    void Transfer::PageClicked(Button& sender, RoutedEventArgs& event, void* context)
    {
        event.handled = true;
        TransferListSource* source = static_cast<TransferListSource*>(context);
        Transfer* owner = source->owner;
        const unsigned int side = source->target ? 1u : 0u;
        const bool previous = &sender == owner->m_previousButtons[side];
        const unsigned int page = previous ? (source->page ? source->page - 1 : 0) : source->page + 1;
        owner->SetPage(source->target ? TransferDirection::Target : TransferDirection::Source, page);
    }

    Size Transfer::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width, 640.0f), LKT::Min(availableSize.height, 320.0f)};
    }

    void Transfer::ArrangeOverride(const Size& finalSize)
    {
        const Rect bounds = Bounds();
        const float gap = LKT::Min(64.0f, finalSize.width * 0.18f);
        const float width = LKT::Max(0.0f, (finalSize.width - gap) * 0.5f);
        const float header = LKT::Min(36.0f, finalSize.height);
        const float search = m_showSearch ? LKT::Min(40.0f, LKT::Max(0.0f, finalSize.height - header)) : 0.0f;
        const float footer = m_pageSize ? LKT::Min(32.0f, LKT::Max(0.0f, finalSize.height - header - search)) : 0.0f;
        const float listHeight = LKT::Max(0.0f, finalSize.height - header - search - footer);
        for (unsigned int side = 0; side < 2; ++side)
        {
            const float x = bounds.x + (side == 0 ? 0.0f : width + gap);
            m_headers[side]->Arrange({x + 6.0f, bounds.y, LKT::Max(0.0f, width - 12.0f), header});
            m_searches[side]->Arrange({x + 6.0f, bounds.y + header, LKT::Max(0.0f, width - 12.0f),
                                       LKT::Max(0.0f, search - 6.0f)});
            m_lists[side]->Arrange({x, bounds.y + header + search, width, listHeight});
            const float pagerWidth = LKT::Min(30.0f, width * 0.25f);
            m_previousButtons[side]->Arrange({x, bounds.y + finalSize.height - footer, pagerWidth, footer});
            m_nextButtons[side]->Arrange({x + width - pagerWidth, bounds.y + finalSize.height - footer, pagerWidth, footer});
        }
        const float operationWidth = LKT::Max(0.0f, gap - 16.0f);
        const float buttonHeight = LKT::Min(34.0f, finalSize.height * 0.4f);
        const float center = bounds.y + finalSize.height * 0.5f;
        m_moveButtons[0]->Arrange({bounds.x + width + 8.0f, center - buttonHeight - 4.0f, operationWidth, buttonHeight});
        m_moveButtons[1]->Arrange({bounds.x + width + 8.0f, center + 4.0f, operationWidth, buttonHeight});
    }

    UIElement* Transfer::HitTest(Point point)
    {
        if (!m_enabled || !Bounds().Contains(point))
            return nullptr;
        for (unsigned int side = 0; side < 2; ++side)
        {
            if (m_showSelectAll && m_headers[side]->IsEnabled())
                if (UIElement* hit = m_headers[side]->HitTest(point))
                    return hit;
            if (m_showSearch)
                if (UIElement* hit = m_searches[side]->HitTest(point))
                    return hit;
            if (UIElement* hit = m_lists[side]->HitTest(point))
                return hit;
            if (m_pageSize)
            {
                if (m_previousButtons[side]->IsEnabled())
                    if (UIElement* hit = m_previousButtons[side]->HitTest(point))
                        return hit;
                if (m_nextButtons[side]->IsEnabled())
                    if (UIElement* hit = m_nextButtons[side]->HitTest(point))
                        return hit;
            }
            if (m_moveButtons[side]->IsEnabled())
                if (UIElement* hit = m_moveButtons[side]->HitTest(point))
                    return hit;
        }
        return this;
    }

    void Transfer::CollectFocusable(LKT::PointerArray& elements)
    {
        if (!m_enabled || Opacity() <= 0.001f)
            return;
        for (unsigned int side = 0; side < 2; ++side)
        {
            if (m_showSelectAll && m_headers[side]->IsEnabled())
                m_headers[side]->CollectFocusable(elements);
            if (m_showSearch)
                m_searches[side]->CollectFocusable(elements);
            m_lists[side]->CollectFocusable(elements);
            if (m_pageSize)
            {
                if (m_previousButtons[side]->IsEnabled())
                    m_previousButtons[side]->CollectFocusable(elements);
                if (m_nextButtons[side]->IsEnabled())
                    m_nextButtons[side]->CollectFocusable(elements);
            }
        }
        if (m_moveButtons[0]->IsEnabled())
            m_moveButtons[0]->CollectFocusable(elements);
        if (m_moveButtons[1]->IsEnabled())
            m_moveButtons[1]->CollectFocusable(elements);
    }

    void Transfer::OnRender(RenderContext& context)
    {
        if (!m_enabled)
            context.PushOpacity(Bounds(), 0.5f);
        for (unsigned int side = 0; side < 2; ++side)
        {
            if (m_showSelectAll)
                m_headers[side]->Render(context);
            else
                context.DrawText(m_headers[side]->Text(), m_headers[side]->Bounds(), 14.0f,
                    ResolveThemeColor(ThemeColorRole::Text, Color::Black()));
            if (m_showSearch)
                m_searches[side]->Render(context);
            m_lists[side]->Render(context);
            if (m_sources[side]->rows.IsEmpty())
            {
                const Rect list = m_lists[side]->Bounds();
                context.DrawText(L"No items", list, 14.0f,
                    ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(140, 140, 140)),
                    DWRITE_TEXT_ALIGNMENT_CENTER);
            }
            if (m_pageSize)
            {
                m_previousButtons[side]->Render(context);
                m_nextButtons[side]->Render(context);
                wchar_t pager[48]{};
                swprintf_s(pager, 48, L"%u / %u", m_sources[side]->page + 1, m_sources[side]->pageCount);
                const Rect left = m_previousButtons[side]->Bounds();
                const Rect right = m_nextButtons[side]->Bounds();
                context.DrawText(pager, {left.x + left.width, left.y,
                    LKT::Max(0.0f, right.x - left.x - left.width), left.height}, 12.0f,
                    ResolveThemeColor(ThemeColorRole::MutedText, Color::Black()), DWRITE_TEXT_ALIGNMENT_CENTER);
            }
        }
        m_moveButtons[0]->Render(context);
        m_moveButtons[1]->Render(context);
        if (!m_enabled)
            context.PopOpacity();
    }
}
