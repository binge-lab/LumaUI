#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/TransferItem.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    class Button;
    class CheckBox;
    class TextBox;
    class ListView;
    class TransferListSource;
    enum class CheckState;
    enum class TransferDirection
    {
        Source,
        Target
    };

    // Two-list selection using the existing virtualized ListView and real input
    // controls. Public mutation/event callbacks are UI-thread only. Event handlers
    // may change data but must not destroy the sender synchronously. FilterHandler
    // is a pure predicate: it must not mutate the Transfer while views are rebuilt.
    class Transfer final : public Panel
    {
    public:
        typedef void (*ChangedHandler)(Transfer&, TransferDirection, const LKT::StringArray& movedKeys, void*);
        typedef void (*SelectionChangedHandler)(Transfer&, const LKT::StringArray& sourceKeys,
                                                const LKT::StringArray& targetKeys, void*);
        typedef bool (*FilterHandler)(Transfer&, const TransferItem&, const LKT::String& query,
                                      TransferDirection side, void*);
        typedef void (*SearchHandler)(Transfer&, TransferDirection, const LKT::String& query, void*);

        Transfer();
        ~Transfer() override;
        void BeginUpdate() noexcept;
        void EndUpdate();
        int AddItem(const LKT::String& key, const LKT::String& title,
                    const LKT::String& description = LKT::String(), bool disabled = false);
        bool RemoveItem(const LKT::String& key);
        void ClearItems();
        LKT::usize ItemCount() const noexcept
        {
            return m_items.Count();
        }
        const TransferItem* ItemAt(LKT::usize index) const noexcept;
        bool SetItemDisabled(const LKT::String& key, bool value);
        bool SetTargetKeys(const LKT::StringArray& keys);
        LKT::StringArray GetTargetKeys() const;
        bool SetSelectedKeys(const LKT::StringArray& keys);
        LKT::StringArray GetSelectedKeys(TransferDirection side) const;
        bool SelectItem(const LKT::String& key, bool selected);
        void SelectAll(TransferDirection side, bool selected);
        bool MoveSelected(TransferDirection destination);
        bool RemoveTarget(const LKT::String& key);
        void SetShowSearch(bool value);
        bool ShowSearch() const noexcept
        {
            return m_showSearch;
        }
        void SetShowSelectAll(bool value);
        bool ShowSelectAll() const noexcept
        {
            return m_showSelectAll;
        }
        void SetOneWay(bool value);
        bool OneWay() const noexcept
        {
            return m_oneWay;
        }
        void SetEnabled(bool value);
        bool IsInputEnabled() const noexcept override
        {
            return m_enabled;
        }
        void SetTitles(const LKT::String& source, const LKT::String& target);
        const LKT::String& SourceTitle() const noexcept
        {
            return m_sourceTitle;
        }
        const LKT::String& TargetTitle() const noexcept
        {
            return m_targetTitle;
        }
        void SetSearch(TransferDirection side, const LKT::String& query);
        LKT::String Search(TransferDirection side) const;
        void SetPageSize(unsigned int value);
        unsigned int PageSize() const noexcept
        {
            return m_pageSize;
        }
        void SetPage(TransferDirection side, unsigned int page);
        unsigned int Page(TransferDirection side) const noexcept;
        unsigned int PageCount(TransferDirection side) const noexcept;
        void SetChangedHandler(ChangedHandler handler, void* context = nullptr) noexcept;
        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept;
        void SetFilterHandler(FilterHandler handler, void* context = nullptr);
        void SetSearchHandler(SearchHandler handler, void* context = nullptr) noexcept;
        ListView* SourceList() const noexcept
        {
            return m_lists[0];
        }
        ListView* TargetList() const noexcept
        {
            return m_lists[1];
        }
        UIElement* HitTest(Point point) override;
        void CollectFocusable(LKT::PointerArray& elements) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        TransferItem* FindItem(const LKT::String& key) const noexcept;
        void DataChanged();
        void RebuildViews();
        void UpdateHeaders();
        void RaiseSelectionChanged();
        static void RowInvoked(ListView&, int, const LKT::String&, void*);
        static void DrawRow(ListView&, RenderContext&, int, const LKT::String&, const Rect&, void*);
        static void HeaderChanged(CheckBox&, CheckState, void*);
        static void SearchChanged(TextBox&, void*);
        static void MoveClicked(Button&, RoutedEventArgs&, void*);
        static void PageClicked(Button&, RoutedEventArgs&, void*);
        LKT::PointerArray m_items;
        TransferListSource* m_sources[2]{};
        ListView* m_lists[2]{};
        TextBox* m_searches[2]{};
        CheckBox* m_headers[2]{};
        Button* m_moveButtons[2]{};
        Button* m_previousButtons[2]{};
        Button* m_nextButtons[2]{};
        bool m_enabled = true;
        bool m_showSearch = false;
        bool m_showSelectAll = true;
        bool m_oneWay = false;
        bool m_refreshing = false;
        bool m_dirty = false;
        unsigned int m_batch = 0;
        unsigned int m_pageSize = 0;
        LKT::String m_sourceTitle = L"Source";
        LKT::String m_targetTitle = L"Target";
        ChangedHandler m_changed = nullptr;
        void* m_changeContext = nullptr;
        SelectionChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
        FilterHandler m_filter = nullptr;
        void* m_filterContext = nullptr;
        SearchHandler m_searchChanged = nullptr;
        void* m_searchContext = nullptr;
    };
}
