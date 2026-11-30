#include "GalleryNavigation.h"
#include <LumaKit/Text/StringUtil.h>

namespace
{
    // Labels are read from actual TabItem::Header. This table only classifies
    // familiar pages; future pages are never dropped, but appear under Other.
    enum GalleryGroup
    {
        Appearance,
        Input,
        Data,
        Layout,
        Navigation,
        Feedback,
        Platform,
        Other,
        GroupCount
    };

    struct CategoryEntry
    {
        const wchar_t* header;
        GalleryGroup group;
        const wchar_t* icon;
    };

    const CategoryEntry Categories[] = {{L"Themes", Appearance, L"ControlTheme"},
                                        {L"Icons", Appearance, L"ControlIcon"},
                                        {L"Image", Appearance, L"ControlImage"},
                                        {L"Focus", Appearance, L"ControlFocus"},
                                        {L"Cursors", Appearance, L"ControlCursor"},
                                        {L"Button", Input, L"ControlButton"},
                                        {L"FloatPanel", Layout, L"ControlFloatPanel"},
                                        {L"Collapse", Layout, L"ControlCollapse"},
                                        {L"CheckBox", Input, L"ControlCheckBox"},
                                        {L"Radio", Input, L"ControlRadioButton"},
                                        {L"Toggle", Input, L"ControlToggleSwitch"},
                                        {L"Input", Input, L"ControlTextBox"},
                                        {L"ComboBox", Input, L"ControlComboBox"},
                                        {L"Suggestions", Input, L"ControlSuggestions"},
                                        {L"ColorPicker", Input, L"ControlColorPicker"},
                                        {L"DatePicker", Input, L"ControlDatePicker"},
                                        {L"Slider", Input, L"ControlSlider"},
                                        {L"Rate", Input, L"ControlRate"},
                                        {L"ListView", Data, L"ControlListView"},
                                        {L"TreeView", Data, L"ControlTreeView"},
                                        {L"DataGrid", Data, L"ControlDataGrid"},
                                        {L"Events & Data", Data, L"ControlDataGrid"},
                                        {L"Grid", Layout, L"ControlGrid"},
                                        {L"WrapPanel", Layout, L"ControlWrapPanel"},
                                        {L"Splitter", Layout, L"ControlSplitter"},
                                        {L"Dock", Layout, L"ControlDockManager"},
                                        {L"Scroll", Layout, L"ControlScrollViewer"},
                                        {L"Border", Layout, L"ControlBorder"},
                                        {L"GroupBox", Layout, L"ControlGroupBox"},
                                        {L"Navigation", Navigation, L"ControlNavigation"},
                                        {L"Anchor", Navigation, L"ControlAnchor"},
                                        {L"Breadcrumb", Navigation, L"ControlBreadcrumb"},
                                        {L"Tabs", Navigation, L"ControlTabControl"},
                                        {L"Badge", Feedback, L"ControlBadge"},
                                        {L"TextBlock", Feedback, L"ControlTextBlock"},
                                        {L"Progress", Feedback, L"ControlProgressBar"},
                                        {L"Carousel", Feedback, L"ControlCarousel"},
                                        {L"Timeline", Feedback, L"ControlTimeline"},
                                        {L"Map", Platform, L"ControlMap"},
                                        {L"Watermark", Platform, L"ControlWatermark"},
                                        {L"Menu", Platform, L"ControlMenuBar"},
                                        {L"Tray", Platform, L"ControlTrayIcon"}};
    const wchar_t* const GroupNames[GroupCount] = {L"Appearance & themes",
                                                   L"Buttons & input",
                                                   L"Data & collections",
                                                   L"Layout & containers",
                                                   L"Navigation",
                                                   L"Feedback & overlays",
                                                   L"Graphics & system",
                                                   L"Other"};
    const wchar_t* const GroupIcons[GroupCount] = {L"ControlTheme",
                                                   L"ControlTextBox",
                                                   L"ControlListView",
                                                   L"ControlGrid",
                                                   L"ControlNavigation",
                                                   L"Info",
                                                   L"ControlWindow",
                                                   L"ControlPage"};

    const CategoryEntry* FindCategory(const LKT::String& header) noexcept
    {
        for (const CategoryEntry& entry : Categories)
            if (LKT::StringUtil::EqualsIgnoreCase(header, entry.header))
                return &entry;
        return nullptr;
    }

    GalleryGroup Classify(const LKT::String& header) noexcept
    {
        const CategoryEntry* entry = FindCategory(header);
        return entry ? entry->group : Other;
    }

    const wchar_t* DefaultPageIcon(const LKT::String& header) noexcept
    {
        const CategoryEntry* entry = FindCategory(header);
        return entry ? entry->icon : L"ControlPage";
    }

}

namespace LumaDemo
{
    GalleryNavigation::~GalleryNavigation()
    {
        Detach();
    }

    void GalleryNavigation::ClearLinks() noexcept
    {
        for (LKT::usize i = 0; i < m_pages.Count(); ++i)
            delete static_cast<PageLink*>(m_pages.At(i));
        m_pages.Clear();
    }

    void GalleryNavigation::Detach() noexcept
    {
        if (m_tree)
            m_tree->SetSelectionChangedHandler(nullptr);
        if (m_tabs)
            m_tabs->SetSelectionChangedHandler(nullptr);
        m_tree = nullptr;
        m_tabs = nullptr;
        m_syncing = false;
        ClearLinks();
    }

    bool GalleryNavigation::Attach(LUI::TreeView* tree, LUI::TabControl* tabs)
    {
        Detach();
        if (!tree || !tabs)
            return false;
        m_tree = tree;
        m_tabs = tabs;
        if (!Rebuild())
        {
            Detach();
            return false;
        }
        tree->SetSelectionChangedHandler(&TreeSelectionChanged, this);
        tabs->SetSelectionChangedHandler(&TabSelectionChanged, this);
        return true;
    }

    bool GalleryNavigation::Rebuild()
    {
        if (!m_tree || !m_tabs || m_syncing)
            return false;
        m_syncing = true;
        ClearLinks();
        m_tree->ClearNodes();
        m_tree->SetShowIcon(true);
        m_tree->SetCheckable(false);
        m_tree->SetBlockNode(true);
        m_tree->SetExpandAction(LUI::TreeExpandAction::Click);
        bool ok = true;
        for (int category = 0; category < GroupCount && ok; ++category)
        {
            int group = -1;
            for (LKT::usize i = 0; i < m_tabs->ChildCount(); ++i)
            {
                LUI::TabItem* page = dynamic_cast<LUI::TabItem*>(m_tabs->ChildAt(i));
                if (!page || Classify(page->Header()) != category)
                    continue;
                if (group < 0)
                {
                    group = m_tree->AddNode(GroupNames[category]);
                    if (group < 0)
                    {
                        ok = false;
                        break;
                    }
                    m_tree->SetNodeSelectable(group, false);
                    m_tree->SetNodeIcon(group, GroupIcons[category]);
                }
                // Explicit XAML/C++ overrides win. Supply defaults for dynamically
                // added pages, then copy the exact same icon name into the tree.
                // Setting only on change avoids redundant header layout invalidation.
                if (page->IconName().IsEmpty())
                    page->SetIcon(DefaultPageIcon(page->Header()));
                PageLink* link = new PageLink();
                if (!link)
                {
                    ok = false;
                    break;
                }
                link->page = page;
                link->group = group;
                link->node = m_tree->AddNode(page->Header(), group);
                if (link->node < 0 || !m_pages.Add(link))
                {
                    delete link;
                    ok = false;
                    break;
                }
                m_tree->SetNodeLeaf(link->node, true);
                m_tree->SetNodeIcon(link->node, page->IconName());
                m_tree->SetNodeDisabled(link->node, !page->TabEnabled());
            }
        }
        if (!ok)
        {
            m_tree->ClearNodes();
            ClearLinks();
        }
        m_syncing = false;
        if (ok)
            SyncFromTabs();
        return ok;
    }

    int GalleryNavigation::NodeForPage(const LUI::TabItem* page) const noexcept
    {
        for (LKT::usize i = 0; i < m_pages.Count(); ++i)
        {
            const PageLink* link = static_cast<const PageLink*>(m_pages.At(i));
            if (link && link->page == page)
                return link->node;
        }
        return -1;
    }

    void GalleryNavigation::SyncFromTabs()
    {
        if (!m_tree || !m_tabs || m_syncing)
            return;
        const int index = m_tabs->SelectedIndex();
        if (index < 0 || index >= static_cast<int>(m_tabs->ChildCount()))
            return;
        LUI::UIElement* selected = m_tabs->ChildAt(static_cast<LKT::usize>(index));
        for (LKT::usize i = 0; i < m_pages.Count(); ++i)
        {
            const PageLink* link = static_cast<const PageLink*>(m_pages.At(i));
            if (!link || link->page != selected)
                continue;
            m_syncing = true;
            if (!m_tree->IsNodeExpanded(link->group))
                m_tree->SetNodeExpanded(link->group, true);
            // TreeView::SetSelectedIndex already ensures the row is in view. Do
            // not call ScrollToNode, which would jump it to the top every time.
            m_tree->SetSelectedIndex(link->node);
            m_syncing = false;
            return;
        }
    }

    void GalleryNavigation::SelectTreeNode(int node)
    {
        if (!m_tree || !m_tabs || m_syncing)
            return;
        for (LKT::usize i = 0; i < m_pages.Count(); ++i)
        {
            const PageLink* link = static_cast<const PageLink*>(m_pages.At(i));
            if (!link || link->node != node)
                continue;
            // Resolve the current index from identity; never hardcode Tab order.
            for (LKT::usize index = 0; index < m_tabs->ChildCount(); ++index)
            {
                if (m_tabs->ChildAt(index) != link->page)
                    continue;
                if (!link->page->TabEnabled())
                {
                    SyncFromTabs();
                    return;
                }
                m_syncing = true;
                m_tabs->SetSelectedIndex(static_cast<int>(index));
                m_syncing = false;
                return;
            }
            return;
        }
        // Category nodes are expansion-only; they do not select a Tab page.
    }

    void GalleryNavigation::TreeSelectionChanged(LUI::TreeView&, int, int index, void* context)
    {
        GalleryNavigation* self = static_cast<GalleryNavigation*>(context);
        if (self)
            self->SelectTreeNode(index);
    }

    void GalleryNavigation::TabSelectionChanged(LUI::TabControl&, int, int, void* context)
    {
        GalleryNavigation* self = static_cast<GalleryNavigation*>(context);
        if (self)
            self->SyncFromTabs();
    }
}
