#include "BreadcrumbEditor.h"
#include <LumaUI/UI/Breadcrumb.h>
#include <Windows.h>

namespace LUI
{
    BreadcrumbEditor::BreadcrumbEditor(Breadcrumb* owner) : m_owner(owner)
    {
    }

    void BreadcrumbEditor::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_ESCAPE)
        {
            if (m_owner)
            {
                m_owner->CancelEdit();
                m_owner->Focus();
            }
            args.handled = true;
            return;
        }
        if (args.virtualKey == VK_RETURN)
        {
            if (m_owner)
            {
                m_owner->CommitEdit();
                m_owner->Focus();
            }
            args.handled = true;
            return;
        }
        TextBox::OnKeyDown(args);
    }

    void BreadcrumbEditor::OnLostFocus(FocusEventArgs& args)
    {
        TextBox::OnLostFocus(args);
        if (m_owner && m_owner->IsEditing())
            m_owner->CommitEdit();
    }
}
