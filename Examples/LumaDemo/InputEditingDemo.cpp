#include "InputEditingDemo.h"
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/Window/Window.h>

namespace LumaDemo
{
    InputEditingDemo::~InputEditingDemo()
    {
        if (m_custom)
        {
            m_custom->SetContextMenuOpeningHandler(nullptr);
            m_custom->SetContextMenuCommandHandler(nullptr);
        }
    }

    void InputEditingDemo::Attach(LUI::Window& window)
    {
        m_custom = dynamic_cast<LUI::TextBox*>(window.FindName(L"editCustomMenu"));
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"editMenuStatus"));
        if (m_custom)
        {
            m_custom->SetContextMenuOpeningHandler(&Opening, this);
            m_custom->SetContextMenuCommandHandler(&Command, this);
        }
    }

    bool InputEditingDemo::Opening(LUI::TextBox& sender, LUI::PopupMenu& menu, void*)
    {
        // The seven built-in commands are already present. Clear the menu here
        // instead to replace it, for example to localize every built-in label.
        return menu.AddSeparator() &&
               menu.AddItem(
                   0x10001u, L"Copy entire value", L"Copy", L"", !sender.IsPassword() && !sender.Text().IsEmpty());
    }

    void InputEditingDemo::Command(LUI::TextBox& sender, unsigned int id, void* context)
    {
        if (id != 0x10001u)
            return;
        InputEditingDemo* self = static_cast<InputEditingDemo*>(context);
        sender.SelectAll();
        const bool copied = sender.Copy();
        if (self && self->m_status)
            self->m_status->SetText(copied ? L"Custom command: copied the complete value."
                                           : L"Clipboard unavailable. No text was changed.");
    }
}
