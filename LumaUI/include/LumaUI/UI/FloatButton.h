#pragma once

#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    enum class FloatButtonMenuTrigger
    {
        None,
        Click,
        Hover
    };
    enum class FloatButtonMenuPlacement
    {
        Top,
        Right,
        Bottom,
        Left
    };
    enum class FloatButtonMenuPresentation
    {
        Popup,
        Floating
    };
    enum class FloatButtonFloatingLayout
    {
        Linear,
        Directional
    };

    struct FloatButtonFloatingItem
    {
        unsigned int id = 0;
        LKT::String icon;
        LKT::String toolTip;
        bool enabled = true;
        FloatButtonMenuPlacement direction = FloatButtonMenuPlacement::Top;
    };

    class FloatButtonFlyout;

    // Ant-inspired floating action button for desktop UI. It remains a normal LumaUI
    // control, so placement is handled by the layout system; HorizontalAlignment=Right
    // and VerticalAlignment=Bottom are the conventional window-corner placement.
    class FloatButton final : public Button
    {
    public:
        typedef void (*MenuCommandHandler)(FloatButton& sender, unsigned int commandId, void* context);
        typedef void (*OpenChangeHandler)(FloatButton& sender, bool open, void* context);

        FloatButton();
        ~FloatButton() override;

        void SetDescription(const LKT::String& value)
        {
            SetText(value);
        }

        void SetDescription(const wchar_t* value)
        {
            SetText(value);
        }

        void SetContent(const LKT::String& value)
        {
            SetText(value);
        }

        void SetContent(const wchar_t* value)
        {
            SetText(value);
        }

        void SetBadgeCount(int value) noexcept
        {
            if (CheckAccess())
            {
                m_badgeCount = value < 0 ? 0 : value;
                InvalidateVisual();
            }
        }

        int BadgeCount() const noexcept
        {
            return m_badgeCount;
        }

        void SetBadgeDot(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_badgeDot = value;
                InvalidateVisual();
            }
        }

        bool BadgeDot() const noexcept
        {
            return m_badgeDot;
        }

        bool AddMenuItem(unsigned int id, const LKT::String& text, bool enabled = true)
        {
            return m_menu.AddItem(id, text, enabled);
        }

        bool AddMenuItem(unsigned int id, const wchar_t* text, bool enabled = true)
        {
            return m_menu.AddItem(id, text, enabled);
        }

        bool AddMenuSeparator()
        {
            return m_menu.AddSeparator();
        }

        void ClearMenu()
        {
            m_menu.Clear();
        }

        LKT::usize MenuItemCount() const noexcept
        {
            return m_menu.ItemCount();
        }

        void SetMenuItems(const LKT::String& value);

        void SetMenuItems(const wchar_t* value)
        {
            SetMenuItems(LKT::String(value));
        }

        // Floating action menu. Unlike Popup presentation, this expands real circular
        // action buttons around the owner. Linear uses MenuPlacement as the direction;
        // Directional lets every item choose Top/Right/Bottom/Left independently.
        bool AddFloatingMenuItem(unsigned int id,
                                 const LKT::String& icon,
                                 const LKT::String& toolTip,
                                 FloatButtonMenuPlacement direction = FloatButtonMenuPlacement::Top,
                                 bool enabled = true);

        bool AddFloatingMenuItem(unsigned int id,
                                 const wchar_t* icon,
                                 const wchar_t* toolTip,
                                 FloatButtonMenuPlacement direction = FloatButtonMenuPlacement::Top,
                                 bool enabled = true)
        {
            return AddFloatingMenuItem(id, LKT::String(icon), LKT::String(toolTip), direction, enabled);
        }

        void ClearFloatingMenu();

        LKT::usize FloatingMenuItemCount() const noexcept
        {
            return m_floatingItems.Count();
        }

        void SetFloatingMenuItems(const LKT::String& value);

        void SetFloatingMenuItems(const wchar_t* value)
        {
            SetFloatingMenuItems(LKT::String(value));
        }

        void SetMenuPresentation(FloatButtonMenuPresentation value) noexcept
        {
            if (CheckAccess())
                m_menuPresentation = value;
        }

        FloatButtonMenuPresentation MenuPresentation() const noexcept
        {
            return m_menuPresentation;
        }

        void SetFloatingLayout(FloatButtonFloatingLayout value) noexcept
        {
            if (CheckAccess())
                m_floatingLayout = value;
        }

        FloatButtonFloatingLayout FloatingLayout() const noexcept
        {
            return m_floatingLayout;
        }

        void SetFloatingItemSize(float value) noexcept
        {
            if (CheckAccess())
                m_floatingItemSize = value < 28.0f ? 28.0f : value;
        }

        float FloatingItemSize() const noexcept
        {
            return m_floatingItemSize;
        }

        void SetFloatingGap(float value) noexcept
        {
            if (CheckAccess())
                m_floatingGap = value < 0.0f ? 0.0f : value;
        }

        float FloatingGap() const noexcept
        {
            return m_floatingGap;
        }

        void SetMenuTrigger(FloatButtonMenuTrigger value) noexcept
        {
            if (CheckAccess())
                m_menuTrigger = value;
        }

        FloatButtonMenuTrigger MenuTrigger() const noexcept
        {
            return m_menuTrigger;
        }

        void SetMenuPlacement(FloatButtonMenuPlacement value) noexcept
        {
            if (CheckAccess())
                m_menuPlacement = value;
        }

        FloatButtonMenuPlacement MenuPlacement() const noexcept
        {
            return m_menuPlacement;
        }

        void SetMenuCommandHandler(MenuCommandHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_menuCommand = handler;
                m_menuCommandContext = context;
            }
        }

        void SetOpenChangeHandler(OpenChangeHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_openChange = handler;
                m_openChangeContext = context;
            }
        }

        bool OpenMenu();
        void CloseMenu();
        bool IsMenuOpen() const noexcept;

        void SetMenuOpen(bool value)
        {
            if (value)
                OpenMenu();
            else
                CloseMenu();
        }

        void OnMouseEnter(MouseEventArgs& args) override;
        void OnOwnedPopupClosed() override;

    protected:
        void OnRender(RenderContext& context) override;
        void OnClick() override;

    private:
        friend class FloatButtonFlyout;
        static void OnPopupCommand(unsigned int commandId, void* context);
        PopupMenuPlacement EffectivePopupPlacement() const noexcept;
        bool OpenFloatingMenu();
        void RaiseFloatingCommand(unsigned int commandId);
        const FloatButtonFloatingItem* FloatingItemAt(LKT::usize index) const noexcept;

        PopupMenu m_menu;
        LKT::PointerArray m_floatingItems;
        FloatButtonMenuTrigger m_menuTrigger = FloatButtonMenuTrigger::None;
        FloatButtonMenuPlacement m_menuPlacement = FloatButtonMenuPlacement::Top;
        FloatButtonMenuPresentation m_menuPresentation = FloatButtonMenuPresentation::Popup;
        FloatButtonFloatingLayout m_floatingLayout = FloatButtonFloatingLayout::Linear;
        float m_floatingItemSize = 48.0f;
        float m_floatingGap = 14.0f;
        MenuCommandHandler m_menuCommand = nullptr;
        void* m_menuCommandContext = nullptr;
        OpenChangeHandler m_openChange = nullptr;
        void* m_openChangeContext = nullptr;
        int m_badgeCount = 0;
        bool m_badgeDot = false;
    };
}
