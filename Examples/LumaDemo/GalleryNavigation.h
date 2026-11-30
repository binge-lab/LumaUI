#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaUI/UI/CommonControls.h>
#include <LumaUI/UI/TreeView.h>

namespace LumaDemo
{
    // Demo-only navigation controller. Does not own the TreeView or TabControl.
    // Declare it after Window, or explicitly Detach before replacing Window content.
    class GalleryNavigation final : private LKT::NonCopyable
    {
    public:
        GalleryNavigation() = default;
        ~GalleryNavigation();

        bool Attach(LUI::TreeView* tree, LUI::TabControl* tabs);
        void Detach() noexcept;
        bool Rebuild();
        void SyncFromTabs();

        int PageCount() const noexcept
        {
            return static_cast<int>(m_pages.Count());
        }

        int NodeForPage(const LUI::TabItem* page) const noexcept;

    private:
        struct PageLink
        {
            LUI::TabItem* page = nullptr;
            int node = -1;
            int group = -1;
        };

        static void TreeSelectionChanged(LUI::TreeView&, int, int, void* context);
        static void TabSelectionChanged(LUI::TabControl&, int, int, void* context);
        void SelectTreeNode(int node);
        void ClearLinks() noexcept;

        LUI::TreeView* m_tree = nullptr;
        LUI::TabControl* m_tabs = nullptr;
        LKT::PointerArray m_pages;
        bool m_syncing = false;
    };
}
