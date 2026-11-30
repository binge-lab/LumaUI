#include "MenuPlacementDemo.h"
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

namespace LumaDemo
{
    MenuPlacementDemo::~MenuPlacementDemo()
    {
        if (m_nested)
        {
            m_nested->SetContextMenuOpeningHandler(nullptr);
            m_nested->SetContextMenuCommandHandler(nullptr);
        }
        if (m_long)
        {
            m_long->SetContextMenuOpeningHandler(nullptr);
            m_long->SetContextMenuCommandHandler(nullptr);
        }
    }

    void MenuPlacementDemo::Attach(LUI::Window& window)
    {
        m_nested = dynamic_cast<LUI::TextBox*>(window.FindName(L"menuEdgeNested"));
        m_long = dynamic_cast<LUI::TextBox*>(window.FindName(L"menuEdgeLong"));
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"menuPlacementStatus"));
        if (m_nested)
        {
            m_nested->SetContextMenuOpeningHandler(&Nested, this);
            m_nested->SetContextMenuCommandHandler(&Command, this);
        }
        if (m_long)
        {
            m_long->SetContextMenuOpeningHandler(&LongMenu, this);
            m_long->SetContextMenuCommandHandler(&Command, this);
        }
    }

    bool MenuPlacementDemo::Nested(LUI::TextBox&, LUI::PopupMenu& menu, void*)
    {
        if (!menu.AddSeparator())
            return false;
        LUI::PopupMenu* tools = menu.AddSubMenu(0x12001u, L"More &tools", L"Settings");
        if (!tools || !tools->AddItem(0x12002u, L"Inspect", L"Search"))
            return false;
        LUI::PopupMenu* more = tools->AddSubMenu(0x12003u, L"&Advanced", L"Folder");
        if (!more || !more->AddItem(0x12004u, L"Third level", L"File"))
            return false;
        return more->AddItem(0x12005u, L"Done", L"Check");
    }

    bool MenuPlacementDemo::LongMenu(LUI::TextBox&, LUI::PopupMenu& menu, void*)
    {
        if (!menu.AddSeparator())
            return false;
        for (unsigned int i = 0; i < 32u; ++i)
        {
            wchar_t label[64]{};
            swprintf_s(label, 64, L"Example command %u", i + 1u);
            if (!menu.AddItem(0x12100u + i, label, L"File"))
                return false;
        }
        return true;
    }

    void MenuPlacementDemo::Command(LUI::TextBox&, unsigned int id, void* context)
    {
        MenuPlacementDemo* self = static_cast<MenuPlacementDemo*>(context);
        if (!self || !self->m_status)
            return;
        wchar_t text[128]{};
        swprintf_s(text, 128, L"Command %u selected. Menu geometry follows the client viewport.", id);
        self->m_status->SetText(text);
    }
}
