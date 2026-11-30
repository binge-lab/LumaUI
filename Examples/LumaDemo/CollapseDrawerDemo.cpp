#include "CollapseDrawerDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/TextBox.h>

namespace LumaDemo
{
    CollapseDrawerDemo::~CollapseDrawerDemo()
    {
        if (m_basic)
        {
            m_basic->SetChangeHandler(nullptr);
        }
        for (LUI::FloatPanel* panel : m_drawers)
        {
            if (panel)
            {
                panel->SetAfterOpenChangedHandler(nullptr);
            }
        }
        for (LUI::Button* button : m_buttons)
        {
            if (button)
            {
                button->SetClickHandler(nullptr);
            }
        }
    }

    void CollapseDrawerDemo::Attach(LUI::Window& window)
    {
        m_window = &window;
        m_basic = dynamic_cast<LUI::Collapse*>(window.FindName(L"collapseBasic"));
        m_collapseStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"collapseStatus"));
        m_drawerStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"drawerStatus"));
        const wchar_t* panelNames[] = {L"mainDrawer", L"detailDrawer", L"localDrawer"};
        for (int i = 0; i < 3; ++i)
        {
            m_drawers[i] = dynamic_cast<LUI::FloatPanel*>(window.FindName(panelNames[i]));
            if (m_drawers[i])
            {
                m_drawers[i]->SetAfterOpenChangedHandler(&DrawerFinished, this);
            }
        }
        const wchar_t* buttons[] = {
            L"collapseExpandAll", L"collapseCloseAll", L"collapseToggleAnimation", L"collapseExtraAction",
            L"drawerOpenLeft", L"drawerOpenRight", L"drawerOpenTop", L"drawerOpenBottom",
            L"drawerOpenLocal", L"drawerOpenDetail", L"drawerCancel", L"drawerSave",
            L"drawerDetailClose", L"drawerLocalClose"
        };
        for (int i = 0; i < 14; ++i)
        {
            m_buttons[i] = dynamic_cast<LUI::Button*>(window.FindName(buttons[i]));
            if (m_buttons[i])
            {
                m_buttons[i]->SetClickHandler(&Command, this);
            }
        }
        if (m_basic)
        {
            m_basic->SetChangeHandler(&Expanded, this);
        }
    }

    void CollapseDrawerDemo::Expanded(LUI::Collapse&, const LKT::String& keys, void* context)
    {
        CollapseDrawerDemo* self = static_cast<CollapseDrawerDemo*>(context);
        if (self && self->m_collapseStatus)
        {
            self->m_collapseStatus->SetText(LKT::String(L"Expanded keys: ") + keys);
        }
    }

    void CollapseDrawerDemo::DrawerFinished(LUI::FloatPanel& sender, bool open, void* context)
    {
        CollapseDrawerDemo* self = static_cast<CollapseDrawerDemo*>(context);
        if (self && self->m_drawerStatus)
        {
            self->m_drawerStatus->SetText(sender.Title() + LKT::String(open ? L" - opened" : L" - closed"));
        }
    }

    void CollapseDrawerDemo::Command(LUI::Button& sender, LUI::RoutedEventArgs&, void* context)
    {
        CollapseDrawerDemo* self = static_cast<CollapseDrawerDemo*>(context);
        if (!self || !self->m_window)
        {
            return;
        }
        int index = -1;
        for (int i = 0; i < 14; ++i)
        {
            if (self->m_buttons[i] == &sender)
            {
                index = i;
                break;
            }
        }
        if (index >= 0 && index < 3 && self->m_basic)
        {
            if (index == 0)
            {
                self->m_basic->SetActiveKeys(L"overview|edit|extra");
            }
            else if (index == 1)
            {
                self->m_basic->SetActiveKeys(L"");
            }
            else
            {
                self->m_basic->SetAnimationEnabled(!self->m_basic->AnimationEnabled());
            }
        }
        else if (index == 3 && self->m_collapseStatus)
        {
            self->m_collapseStatus->SetText(L"Extra action clicked; expansion was not changed.");
        }
        else if (index >= 4 && index <= 7 && self->m_drawers[0])
        {
            LUI::FloatPanel* panel = self->m_drawers[0];
            panel->SetDrawerPlacement(static_cast<LUI::FloatPanelDrawerPlacement>(index - 4));
            panel->SetDrawerSize(index < 6 ? 400.0f : 360.0f);
            panel->Open();
        }
        else if (index == 8 && self->m_drawers[2])
        {
            self->m_drawers[2]->Open();
        }
        else if (index == 9 && self->m_drawers[1])
        {
            self->m_drawers[1]->Open();
        }
        else if ((index == 10 || index == 11) && self->m_drawers[0])
        {
            if (index == 11)
            {
                LUI::TextBox* email = dynamic_cast<LUI::TextBox*>(self->m_window->FindName(L"drawerUserEmail"));
                if (email && !email->CommitInput())
                {
                    email->Focus();
                    return;
                }
            }
            self->m_drawers[0]->Close();
        }
        else if (index == 12 && self->m_drawers[1])
        {
            self->m_drawers[1]->Close();
        }
        else if (index == 13 && self->m_drawers[2])
        {
            self->m_drawers[2]->Close();
        }
    }
}
