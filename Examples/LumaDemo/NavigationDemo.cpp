#include "NavigationDemo.h"
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/Window/Window.h>

namespace LumaDemo
{
    NavigationDemo::~NavigationDemo()
    {
        for (LUI::Navigation* nav : m_examples)
            if (nav)
            {
                nav->SetItemClickHandler(nullptr);
                nav->SetSelectionChangedHandler(nullptr);
                nav->SetOpenChangedHandler(nullptr);
            }
        for (LUI::Button* button : m_buttons)
            if (button)
                button->SetClickHandler(nullptr);
    }

    void NavigationDemo::Attach(LUI::Window& window)
    {
        const wchar_t* names[] = {
            L"navHorizontal", L"navInline", L"navVertical", L"navInteractive", L"navOverflow", L"navMultiple"};
        for (int i = 0; i < 6; ++i)
        {
            m_examples[i] = dynamic_cast<LUI::Navigation*>(window.FindName(names[i]));
            if (m_examples[i])
            {
                m_examples[i]->SetItemClickHandler(&Click, this);
                m_examples[i]->SetSelectionChangedHandler(&Selection, this);
                m_examples[i]->SetOpenChangedHandler(&Open, this);
            }
        }
        const wchar_t* buttons[] = {L"navCollapse", L"navMode", L"navTheme", L"navTrigger"};
        LUI::Button::ClickHandler handlers[] = {&Collapse, &ChangeMode, &ChangeTheme, &ChangeTrigger};
        for (int i = 0; i < 4; ++i)
        {
            m_buttons[i] = dynamic_cast<LUI::Button*>(window.FindName(buttons[i]));
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(handlers[i], this);
        }
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"navStatus"));
        m_openStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"navOpenStatus"));
        m_pages = dynamic_cast<LUI::TabControl*>(window.FindName(L"navPreviewPages"));
        m_collapseStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"navCollapseStatus"));
        UpdateCollapseState();
    }

    void NavigationDemo::UpdateCollapseState()
    {
        LUI::Navigation* nav = m_examples[3];
        if (!nav)
            return;
        const bool rail = nav->IsCollapsedRail();
        if (m_buttons[0])
        {
            m_buttons[0]->SetText(rail ? L"Expand navigation" : L"Collapse to icons");
            m_buttons[0]->SetIcon(rail ? L"Right" : L"Left");
        }
        if (m_collapseStatus)
        {
            LKT::String state =
                rail ? L"Collapsed: first-level icons only; hover Folder / Settings for flyouts. Click never required."
                : nav->Mode() == LUI::NavigationMode::Inline
                    ? L"Expanded: icon + label; click a branch to expand inline. Collapse restores the icon rail."
                    : L"Expanded vertical: icon + label; branches use side flyouts.";
            state.Append(nav->TriggerSubMenuAction() == LUI::NavigationSubMenuTrigger::Click
                             ? L" Expanded trigger: Click."
                             : L" Expanded trigger: Hover.");
            m_collapseStatus->SetText(state);
        }
    }

    void NavigationDemo::Click(LUI::Navigation& sender, const LKT::String& key, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self)
            return;
        if (&sender == self->m_examples[3] && self->m_pages)
        {
            if (key == L"overview" || key == L"help")
                self->m_pages->SetSelectedIndex(0);
            else if (key == L"documents" || key == L"images" || key == L"history" || key == L"export")
                self->m_pages->SetSelectedIndex(1);
            else if (key == L"settings")
                self->m_pages->SetSelectedIndex(2);
        }
        if (self->m_status)
        {
            LKT::String text = sender.Name();
            text.Append(L" -> ");
            text.Append(key);
            self->m_status->SetText(text);
        }
    }

    void NavigationDemo::Selection(LUI::Navigation& sender, const LKT::StringArray& keys, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_status)
            return;
        LKT::String text = sender.Name();
        text.Append(L" selected: ");
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            if (i)
                text.Append(L", ");
            text.Append(keys[i]);
        }
        if (keys.IsEmpty())
            text.Append(L"(none)");
        self->m_status->SetText(text);
    }

    void NavigationDemo::Open(LUI::Navigation& sender, const LKT::StringArray& keys, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_openStatus)
            return;
        LKT::String text = sender.Name();
        text.Append(L" open: ");
        for (LKT::usize i = 0; i < keys.Count(); ++i)
        {
            if (i)
                text.Append(L", ");
            text.Append(keys[i]);
        }
        if (keys.IsEmpty())
            text.Append(L"(none)");
        self->m_openStatus->SetText(text);
    }

    void NavigationDemo::Collapse(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_examples[3])
            return;
        self->m_examples[3]->SetCollapsed(!self->m_examples[3]->Collapsed());
        self->UpdateCollapseState();
    }

    void NavigationDemo::ChangeMode(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_examples[3])
            return;
        LUI::Navigation* nav = self->m_examples[3];
        nav->SetMode(nav->Mode() == LUI::NavigationMode::Inline ? LUI::NavigationMode::Vertical
                                                                : LUI::NavigationMode::Inline);
        self->UpdateCollapseState();
    }

    void NavigationDemo::ChangeTheme(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_examples[3])
            return;
        LUI::Navigation* nav = self->m_examples[3];
        nav->SetTheme(nav->Theme() == LUI::NavigationTheme::Inherit ? LUI::NavigationTheme::Light
                      : nav->Theme() == LUI::NavigationTheme::Light ? LUI::NavigationTheme::Dark
                                                                    : LUI::NavigationTheme::Inherit);
    }

    void NavigationDemo::ChangeTrigger(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        NavigationDemo* self = static_cast<NavigationDemo*>(context);
        if (!self || !self->m_examples[3])
            return;
        LUI::Navigation* nav = self->m_examples[3];
        nav->SetTriggerSubMenuAction(nav->TriggerSubMenuAction() == LUI::NavigationSubMenuTrigger::Hover
                                         ? LUI::NavigationSubMenuTrigger::Click
                                         : LUI::NavigationSubMenuTrigger::Hover);
        self->UpdateCollapseState();
        if (self->m_status)
            self->m_status->SetText(nav->IsCollapsedRail() ? L"Collapsed navigation always opens submenus on hover."
                                    : nav->TriggerSubMenuAction() == LUI::NavigationSubMenuTrigger::Hover
                                        ? L"Submenu trigger: hover (100 ms)"
                                        : L"Submenu trigger: click");
    }
}
