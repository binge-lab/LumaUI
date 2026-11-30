#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class Window;
    class UIElement;
    class PopupMenu;

    struct MenuBarItem
    {
        unsigned int id = 0;
        LKT::String text;
        LKT::String icon;
        wchar_t accessKey = 0;
        bool enabled = true;
    };

    class MenuBar final : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*MenuClickHandler)(MenuBar& sender, unsigned int id, void* context);
        MenuBar();
        ~MenuBar() override;

        void AddItem(unsigned int id, const LKT::String& text, bool enabled = true);
        void AddItem(unsigned int id, const LKT::String& text, const LKT::String& icon, bool enabled = true);

        void AddItem(unsigned int id, const wchar_t* text, bool enabled = true)
        {
            AddItem(id, LKT::String(text), enabled);
        }

        void AddItem(unsigned int id, const wchar_t* text, const wchar_t* icon, bool enabled = true)
        {
            AddItem(id, LKT::String(text), LKT::String(icon), enabled);
        }

        void ClearItems();
        Rect ItemBounds(unsigned int id) const noexcept;

        void SetMenuClickHandler(MenuClickHandler handler, void* context = nullptr) noexcept
        {
            if (!CheckAccess())
                return;
            m_click = handler;
            m_clickContext = context;
        }

        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool ProcessAccessKey(wchar_t key) override;
        void OnOwnedPopupClosed() override;

        bool WantsPopupOwnerPointerRouting() const noexcept override
        {
            return true;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        const MenuBarItem* ItemAt(LKT::usize index) const noexcept;
        int HitItem(Point point) const noexcept;
        LKT::PointerArray m_items;
        MenuClickHandler m_click = nullptr;
        void* m_clickContext = nullptr;
        float m_itemWidth = 88.0f;
        int m_hovered = -1;
        int m_active = -1;
    };

}
