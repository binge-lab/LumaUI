#include "FloatPanelDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/TabItem.h>
#include <wchar.h>

namespace LumaDemo
{
    FloatPanelDemo::~FloatPanelDemo()
    {
        for (unsigned int i = 0; i < m_buttonCount; ++i)
            m_buttons[i]->SetClickHandler(nullptr);
        for (int i = 0; i < 3; ++i)
        {
            if (m_panels[i])
            {
                m_panels[i]->SetPositionChangedHandler(nullptr);
                m_panels[i]->SetOpenChangedHandler(nullptr);
            }
        }
        if (m_navigation)
            m_navigation->SetItemClickHandler(nullptr);
    }

    void FloatPanelDemo::Attach(LUI::Window& window)
    {
        m_window = &window;
        m_panels[0] = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"fixedFloatPanel"));
        m_panels[1] = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"snapFloatPanel"));
        m_panels[2] = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"freeFloatPanel"));
        m_navigation = dynamic_cast<LUI::Navigation*>(window.FindName(L"floatNavigation"));
        m_pages = dynamic_cast<LUI::TabControl*>(window.FindName(L"galleryTabs"));
        m_query = dynamic_cast<LUI::TextBox*>(window.FindName(L"floatQuery"));
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"fpStatus"));
        const wchar_t* names[] = {
            L"globalPanelToggle", L"fpShowFixed", L"fpShowSnap", L"fpShowFree", L"fpShowAll", L"fpHideAll",
            L"fpReset", L"fpModeFixed", L"fpModeSnap", L"fpModeFree", L"fpDark", L"fpLight", L"fpOpenNav",
            L"fpCloseFixed", L"fpExpandNav", L"fpCloseNav", L"fpPrevious", L"fpNext", L"fpRun", L"fpCloseFree",
            L"fpAutoHideOn", L"fpAutoHideOff", L"fpRevealSnap", L"fpSnapLeft", L"fpSnapRight", L"fpSnapBottom", L"fpPinNav"
        };
        const unsigned int commands[] = {1, 1, 2, 3, 4, 5, 6, 10, 11, 12, 30, 31, 2, 20, 42, 21, 40, 41, 43, 22,
                                         50, 51, 52, 53, 54, 55, 56};
        for (unsigned int i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(names[i]));
            if (button)
            {
                m_commands[m_buttonCount] = commands[i];
                m_buttons[m_buttonCount++] = button;
                button->SetClickHandler(&Command, this);
            }
        }
        for (int i = 0; i < 3; ++i)
        {
            if (m_panels[i])
            {
                m_panels[i]->SetPositionChangedHandler(&Moved, this);
                m_panels[i]->SetOpenChangedHandler(&Opened, this);
            }
        }
        if (m_navigation)
            m_navigation->SetItemClickHandler(&Navigate, this);
    }

    void FloatPanelDemo::Status(const wchar_t* text)
    {
        if (m_status)
            m_status->SetText(text);
    }

    void FloatPanelDemo::Reset()
    {
        if (m_panels[0])
        {
            m_panels[0]->SetMode(LUI::FloatPanelMode::Fixed);
            m_panels[0]->SetAnchor(LUI::FloatPanelAnchor::BottomRight);
            m_panels[0]->SetOffset({0.0f, 68.0f});
        }
        if (m_panels[1])
        {
            m_panels[1]->SetMode(LUI::FloatPanelMode::SnapEdges);
            m_panels[1]->SetAnchor(LUI::FloatPanelAnchor::Right);
            m_panels[1]->SetOffset({0.0f, 0.0f});
        }
        if (m_panels[2])
        {
            m_panels[2]->SetMode(LUI::FloatPanelMode::Free);
            m_panels[2]->SetAnchor(LUI::FloatPanelAnchor::Center);
            m_panels[2]->SetOffset({0.0f, 0.0f});
        }
        if (m_panels[1])
            m_panels[1]->SetAutoHide(true);
        if (m_panels[2])
            m_panels[2]->SetAutoHide(true);
        if (LUI::Button* pin = dynamic_cast<LUI::Button*>(m_window->FindName(L"fpPinNav")))
            pin->SetText(L"Pin open");
        Status(L"Initial anchors restored. Edge auto-hide is enabled for SnapEdges only.");
    }

    void FloatPanelDemo::Command(LUI::Button& sender, LUI::RoutedEventArgs& args, void* context)
    {
        FloatPanelDemo* self = static_cast<FloatPanelDemo*>(context);
        if (!self || !self->m_window)
            return;
        args.handled = true;
        unsigned int command = 0;
        for (unsigned int i = 0; i < self->m_buttonCount; ++i)
        {
            if (self->m_buttons[i] == &sender)
            {
                command = self->m_commands[i];
                break;
            }
        }
        if (command >= 1 && command <= 3)
        {
            if (self->m_panels[command - 1])
                self->m_panels[command - 1]->Toggle();
        }
        else if (command == 4 || command == 5)
        {
            for (int i = 0; i < 3; ++i)
            {
                if (self->m_panels[i])
                    self->m_panels[i]->SetOpen(command == 4);
            }
        }
        else if (command == 6)
            self->Reset();
        else if (command >= 10 && command <= 12 && self->m_panels[2])
        {
            self->m_panels[2]->SetMode(static_cast<LUI::FloatPanelMode>(command - 10));
            self->m_panels[2]->Open();
            self->Status(command == 10 ? L"Mixed toolbar: Fixed" :
                         command == 11 ? L"Mixed toolbar: SnapEdges (Left | Right | Bottom)" : L"Mixed toolbar: Free");
        }
        else if (command >= 20 && command <= 22)
        {
            if (self->m_panels[command - 20])
                self->m_panels[command - 20]->Close();
        }
        else if (command >= 50 && command <= 56 && self->m_panels[1])
        {
            LUI::FloatPanel* panel = self->m_panels[1];
            if (command == 50 || command == 51 || command == 56)
            {
                panel->SetAutoHide(command == 56 ? !panel->AutoHide() : command == 50);
                panel->Open();
                if (LUI::Button* pin = dynamic_cast<LUI::Button*>(self->m_window->FindName(L"fpPinNav")))
                    pin->SetText(panel->AutoHide() ? L"Pin open" : L"Auto-hide");
                self->Status(panel->AutoHide() ?
                    L"Auto-hide enabled. Leave the panel; focus/capture and owned menus keep it open." :
                    L"Navigation pinned open. Dragging still snaps to the configured edges.");
            }
            else if (command == 52)
            {
                panel->Open();
                self->Status(L"Navigation restored without changing its snapped edge or child state.");
            }
            else
            {
                panel->SetMode(LUI::FloatPanelMode::SnapEdges);
                panel->SetSnapEdges(LUI::FloatPanelEdge::LeftRightBottom);
                panel->SetAnchor(command == 53 ? LUI::FloatPanelAnchor::Left :
                                 command == 54 ? LUI::FloatPanelAnchor::Right : LUI::FloatPanelAnchor::Bottom);
                panel->SetOffset({0.0f, 0.0f});
                panel->Open();
                self->Status(L"Edge changed. Leave the panel to see its edge line; approach the line to restore.");
            }
        }
        else if (command == 30 || command == 31)
        {
            self->m_window->SetTheme(command == 30 ? LUI::ThemeKind::Dark : LUI::ThemeKind::Light);
            self->Status(L"Window theme changed by an ordinary floating Button.");
        }
        else if ((command == 40 || command == 41) && self->m_pages)
        {
            const int count = static_cast<int>(self->m_pages->ChildCount());
            if (count > 0)
            {
                int index = self->m_pages->SelectedIndex() + (command == 40 ? -1 : 1);
                if (index < 0)
                    index = count - 1;
                self->m_pages->SetSelectedIndex(index % count);
            }
        }
        else if (command == 42 && self->m_navigation && self->m_panels[1])
        {
            const bool collapsed = !self->m_navigation->InlineCollapsed();
            self->m_navigation->SetCollapsed(collapsed);
            self->m_panels[1]->SetWidth(collapsed ? 106.0f : 274.0f);
            sender.SetText(collapsed ? L"Expand" : L"Collapse");
            self->m_window->RequestLayout();
        }
        else if (command == 43 && self->m_query)
        {
            LKT::String text(L"Toolbar search: ");
            text.Append(self->m_query->Text());
            self->Status(text.CStr());
        }
    }

    void FloatPanelDemo::Navigate(LUI::Navigation&, const LKT::String& key, void* context)
    {
        FloatPanelDemo* self = static_cast<FloatPanelDemo*>(context);
        if (!self || !self->m_pages)
            return;
        // Stable page labels, not hard-coded gallery indices. The existing
        // GalleryNavigation selection handler continues to synchronize the tree.
        for (LKT::usize i = 0; i < self->m_pages->ChildCount(); ++i)
        {
            LUI::TabItem* item = dynamic_cast<LUI::TabItem*>(self->m_pages->ChildAt(i));
            if (item && item->Header() == key)
            {
                self->m_pages->SetSelectedIndex(static_cast<int>(i));
                LKT::String text(L"Floating Navigation selected: ");
                text.Append(key);
                self->Status(text.CStr());
                return;
            }
        }
    }

    void FloatPanelDemo::Moved(LUI::FloatPanel&, LUI::Point position, LUI::FloatPanelEdge edge, void* context)
    {
        FloatPanelDemo* self = static_cast<FloatPanelDemo*>(context);
        wchar_t text[160]{};
        const wchar_t* name = edge == LUI::FloatPanelEdge::Left ? L"Left" :
                              edge == LUI::FloatPanelEdge::Right ? L"Right" :
                              edge == LUI::FloatPanelEdge::Top ? L"Top" :
                              edge == LUI::FloatPanelEdge::Bottom ? L"Bottom" : L"None";
        swprintf_s(text, 160, L"Position: %.1f, %.1f DIP | snapped edge: %s", position.x, position.y, name);
        if (self)
            self->Status(text);
    }

    void FloatPanelDemo::Opened(LUI::FloatPanel&, bool open, void* context)
    {
        FloatPanelDemo* self = static_cast<FloatPanelDemo*>(context);
        if (self)
            self->Status(open ? L"Panel opened. Controls retain their normal input and popup behavior." :
                              L"Panel hidden; its contents and state are retained.");
    }
}
