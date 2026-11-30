#include <LumaUI/UI/PopupMenu.h>
#include <LumaUI/Window/Window.h>
#include "PopupMenuView.h"
#include "MenuText.h"

namespace LUI
{
    using namespace MenuText;

    PopupMenu::~PopupMenu()
    {
        Clear();
    }

    const PopupMenuItem* PopupMenu::ItemAt(LKT::usize index) const noexcept
    {
        return index < m_items.Count() ? static_cast<const PopupMenuItem*>(m_items.At(index)) : nullptr;
    }

    bool PopupMenu::AddItem(unsigned int id, const LKT::String& text, bool enabled)
    {
        return AddItem(id, text, LKT::String(), LKT::String(), enabled);
    }

    bool PopupMenu::AddItem(unsigned int id,
                            const LKT::String& text,
                            const LKT::String& icon,
                            const LKT::String& shortcutText,
                            bool enabled)
    {
        PopupMenuItem* item = new PopupMenuItem();
        item->id = id;
        item->accessKey = ParseMenuText(text, item->text);
        item->icon = icon;
        item->shortcutText = shortcutText;
        item->enabled = enabled;
        item->separator = false;
        item->submenu = nullptr;
        if (!m_items.Add(item))
        {
            delete item;
            return false;
        }
        return true;
    }

    bool PopupMenu::SetItemPresentation(LKT::usize index, bool selected, bool danger, bool groupHeading, bool dashed)
    {
        PopupMenuItem* item = static_cast<PopupMenuItem*>(m_items.At(index));
        if (!item)
            return false;
        item->selected = selected;
        item->danger = danger;
        item->groupHeading = groupHeading;
        item->dashed = dashed;
        if (groupHeading)
            item->enabled = false;
        return true;
    }

    bool PopupMenu::AddGroupLabel(const LKT::String& text)
    {
        if (!AddItem(0, text, false))
            return false;
        return SetItemPresentation(ItemCount() - 1, false, false, true);
    }

    bool PopupMenu::AddSeparator()
    {
        PopupMenuItem* item = new PopupMenuItem();
        item->separator = true;
        if (!m_items.Add(item))
        {
            delete item;
            return false;
        }
        return true;
    }

    PopupMenu* PopupMenu::AddSubMenu(const LKT::String& text, bool enabled)
    {
        return AddSubMenu(0, text, enabled);
    }

    PopupMenu* PopupMenu::AddSubMenu(unsigned int id, const LKT::String& text, bool enabled)
    {
        return AddSubMenu(id, text, LKT::String(), enabled);
    }

    PopupMenu* PopupMenu::AddSubMenu(unsigned int id, const LKT::String& text, const LKT::String& icon, bool enabled)
    {
        PopupMenuItem* item = new PopupMenuItem();
        PopupMenu* submenu = new PopupMenu();
        item->id = id;
        item->accessKey = ParseMenuText(text, item->text);
        item->icon = icon;
        item->enabled = enabled;
        item->separator = false;
        item->submenu = submenu;
        if (!m_items.Add(item))
        {
            delete submenu;
            delete item;
            return nullptr;
        }
        return submenu;
    }

    void PopupMenu::Clear()
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            PopupMenuItem* item = static_cast<PopupMenuItem*>(m_items.At(i));
            if (!item)
                continue;
            delete item->submenu;
            item->submenu = nullptr;
            delete item;
        }
        m_items.Clear();
    }

    int PopupMenu::MaximumDepth() const noexcept
    {
        int depth = 1;
        for (LKT::usize i = 0; i < ItemCount(); ++i)
        {
            const PopupMenuItem* item = ItemAt(i);
            if (item && item->submenu)
                depth = LKT::Max(depth, 1 + item->submenu->MaximumDepth());
        }
        return depth;
    }

    bool PopupMenu::ShowAtCursor(Window& owner, CommandHandler handler, void* context, UIElement* popupOwner) const
    {
        POINT screen{};
        if (!::GetCursorPos(&screen))
            return false;
        return Show(owner, owner.ScreenPixelToClientDip(screen), handler, context, popupOwner);
    }

    bool PopupMenu::Show(Window& owner,
                         Point clientOrigin,
                         CommandHandler handler,
                         void* context,
                         UIElement* popupOwner,
                         bool preserveOwnerFocus) const
    {
        if (m_items.IsEmpty() || !owner.Handle() || !owner.CheckAccess())
            return false;
        PopupMenuView* view = new PopupMenuView();
        if (!view || !view->Initialize(*this, handler, context))
        {
            delete view;
            return false;
        }
        view->SetCallbackOwner(popupOwner);
        view->SetPointAnchor(clientOrigin);
        if (preserveOwnerFocus && popupOwner)
            view->PreserveEditorFocus(popupOwner);
        // LayoutContent asks the view for its geometry in the real client viewport.
        // The owner is only a lifetime/focus identity, never a mouse-menu anchor.
        if (!owner.ShowPopup(view, {}, popupOwner, preserveOwnerFocus))
            return false;
        if (!preserveOwnerFocus || !popupOwner)
            owner.FocusElement(view);
        return true;
    }

    bool PopupMenu::ShowAdjacent(Window& owner,
                                 const Rect& anchor,
                                 PopupMenuPlacement placement,
                                 CommandHandler handler,
                                 void* context,
                                 UIElement* popupOwner,
                                 float gap) const
    {
        if (m_items.IsEmpty() || !owner.Handle() || !owner.CheckAccess())
            return false;
        PopupMenuView* view = new PopupMenuView();
        if (!view || !view->Initialize(*this, handler, context))
        {
            delete view;
            return false;
        }
        view->SetCallbackOwner(popupOwner);
        view->SetAdjacentAnchor(anchor, placement, gap);
        if (!owner.ShowPopup(view, {}, popupOwner))
            return false;
        owner.FocusElement(view);
        return true;
    }
}
