#include "ComponentUpgradeDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Badge.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaUI/Platform/Clipboard.h>
#include <wchar.h>

namespace LumaDemo
{
    ComponentUpgradeDemo::~ComponentUpgradeDemo()
    {
        for (unsigned int i = 0; i < m_buttonCount; ++i)
            m_buttons[i]->SetClickHandler(nullptr);
        if (m_split)
        {
            m_split->SetClickHandler(nullptr);
            m_split->SetSplitClickHandler(nullptr);
        }
        if (m_paragraph)
        {
            m_paragraph->SetExpandedChangedHandler(nullptr);
            m_paragraph->SetCopiedHandler(nullptr);
        }
    }

    void ComponentUpgradeDemo::Bind(const wchar_t* name, unsigned int command)
    {
        LUI::Button* button = dynamic_cast<LUI::Button*>(m_window->FindName(name));
        if (!button || m_buttonCount >= 24)
            return;
        button->SetClickHandler(&Command, this);
        m_commands[m_buttonCount] = command;
        m_buttons[m_buttonCount++] = button;
    }

    void ComponentUpgradeDemo::SetStatus(const wchar_t* name, const wchar_t* text)
    {
        LUI::TextBlock* status = dynamic_cast<LUI::TextBlock*>(m_window->FindName(name));
        if (status)
            status->SetText(text);
    }

    void ComponentUpgradeDemo::Attach(LUI::Window& window)
    {
        m_window = &window;
        m_paragraph = dynamic_cast<LUI::TextBlock*>(window.FindName(L"paragraphPreview"));
        if (m_paragraph)
        {
            m_paragraph->SetExpandedChangedHandler(&ParagraphExpanded, this);
            m_paragraph->SetCopiedHandler(&ParagraphCopied, this);
        }

        m_split = dynamic_cast<LUI::Button*>(window.FindName(L"splitActionDemo"));
        if (m_split)
        {
            m_split->SetClickHandler(&SplitMain, this);
            m_split->SetSplitClickHandler(&SplitSecondary, this);
        }

        m_editor = dynamic_cast<LUI::TextBox*>(window.FindName(L"attachedEditor"));
        m_toolbar = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"attachedEditorTools"));
        m_countBadge = dynamic_cast<LUI::Badge*>(window.FindName(L"inboxBadge"));
        m_dotBadge = dynamic_cast<LUI::Badge*>(window.FindName(L"connectionBadge"));
        Bind(L"badgeAdd", 1);
        Bind(L"badgeSubtract", 2);
        Bind(L"badgeToggleDot", 3);
        Bind(L"badgeToggleVisible", 4);
        Bind(L"badgeInboxTarget", 5);
        Bind(L"editorSelectAll", 10);
        Bind(L"editorCopy", 11);
        Bind(L"editorClear", 12);
        Bind(L"editorSend", 13);
        Bind(L"editorModeFixed", 20);
        Bind(L"editorModeFree", 21);
        Bind(L"editorModeSnap", 22);
        Bind(L"editorRestoreText", 23);
    }

    void ComponentUpgradeDemo::Command(LUI::Button& button, LUI::RoutedEventArgs&, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        if (!self || !self->m_window)
            return;
        unsigned int command = 0;
        for (unsigned int i = 0; i < self->m_buttonCount; ++i)
        {
            if (self->m_buttons[i] == &button)
            {
                command = self->m_commands[i];
                break;
            }
        }
        wchar_t message[240]{};
        switch (command)
        {
            case 1:
                if (self->m_countBadge)
                    self->m_countBadge->SetCount(self->m_countBadge->Count() + 1);
                break;
            case 2:
                if (self->m_countBadge)
                    self->m_countBadge->SetCount(self->m_countBadge->Count() - 1);
                break;
            case 3:
                if (self->m_dotBadge)
                    self->m_dotBadge->SetDot(!self->m_dotBadge->Dot());
                break;
            case 4:
                if (self->m_countBadge)
                    self->m_countBadge->SetBadgeVisible(!self->m_countBadge->BadgeVisible());
                break;
            case 5:
                swprintf_s(message, 240, L"Underlying Inbox button invoked %u times. Badge never intercepts input.",
                           ++self->m_targetClicks);
                self->SetStatus(L"badgeDemoStatus", message);
                break;
            case 10:
                if (self->m_editor)
                {
                    self->m_editor->Focus();
                    self->m_editor->SelectAll();
                }
                self->SetStatus(L"attachedEditorStatus", L"All editor text selected.");
                break;
            case 11:
                if (self->m_editor)
                {
                    // This toolbar deliberately copies the complete editor document.
                    // Keyboard Ctrl+C inside the editor still copies only the selection.
                    const bool copied = LUI::Clipboard::SetText(self->m_window->Handle(), self->m_editor->Text());
                    self->SetStatus(L"attachedEditorStatus",
                        copied ? L"Complete editor text copied." : L"Clipboard unavailable; text preserved.");
                }
                break;
            case 12:
                if (self->m_editor)
                {
                    self->m_editor->SetText(L"");
                    self->m_editor->Focus();
                }
                self->SetStatus(L"attachedEditorStatus", L"Editor cleared.");
                break;
            case 13:
                if (self->m_editor)
                {
                    swprintf_s(message, 240, L"Local Send callback received %u characters. No network request is made.",
                               static_cast<unsigned int>(self->m_editor->Text().Length()));
                    self->SetStatus(L"attachedEditorStatus", message);
                }
                break;
            case 20:
            case 21:
            case 22:
                if (self->m_toolbar)
                {
                    const bool fixed = command == 20;
                    self->m_toolbar->SetAutoHide(false);
                    self->m_toolbar->SetDragHandleVisible(!fixed);
                    self->m_toolbar->SetHeight(fixed ? 42.0f : 70.0f);
                    self->m_toolbar->SetMode(fixed ? LUI::FloatPanelMode::Fixed :
                        (command == 21 ? LUI::FloatPanelMode::Free : LUI::FloatPanelMode::SnapEdges));
                    self->m_toolbar->SetAnchor(LUI::FloatPanelAnchor::BottomRight);
                    self->m_toolbar->SetOffset({0.0f, 0.0f});
                    self->m_toolbar->Open();
                    self->SetStatus(L"attachedEditorStatus", fixed ? L"Fixed at editor bottom-right." :
                        L"Drag the grip. The toolbar cannot leave the editor rectangle.");
                }
                break;
            case 23:
                if (self->m_editor)
                    self->m_editor->SetText(L"Write a message here.\nThe floating toolbar is attached to this TextBox.\n"
                                          L"Switch tabs or scroll: the toolbar follows the editor.");
                break;
            default:
                break;
        }
    }

    void ComponentUpgradeDemo::SplitMain(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        wchar_t message[160]{};
        swprintf_s(message, 160, L"Main action: %u; secondary action: %u.",
                   ++self->m_mainClicks, self->m_splitClicks);
        self->SetStatus(L"splitDemoStatus", message);
    }

    void ComponentUpgradeDemo::SplitSecondary(LUI::Button& button, LUI::RoutedEventArgs&, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        wchar_t message[160]{};
        swprintf_s(message, 160, L"Main action: %u; secondary action: %u. Secondary click opens only this menu.",
                   self->m_mainClicks, ++self->m_splitClicks);
        self->SetStatus(L"splitDemoStatus", message);
        LUI::PopupMenu menu;
        menu.AddItem(1, L"Save as...", L"File");
        menu.AddItem(2, L"Export...", L"Download");
        menu.ShowAdjacent(*self->m_window, button.SplitBounds(), LUI::PopupMenuPlacement::Bottom,
                          &SplitMenu, self, &button, 4.0f);
    }

    void ComponentUpgradeDemo::SplitMenu(unsigned int command, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        self->SetStatus(L"splitDemoStatus", command == 1 ? L"Save as command selected." : L"Export command selected.");
    }

    void ComponentUpgradeDemo::ParagraphExpanded(LUI::TextBlock&, bool expanded, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        self->SetStatus(L"paragraphDemoStatus", expanded ?
            L"Expanded: parent layout recalculates the height." : L"Collapsed: at most three text lines.");
    }

    void ComponentUpgradeDemo::ParagraphCopied(LUI::TextBlock&, bool success, void* context)
    {
        ComponentUpgradeDemo* self = static_cast<ComponentUpgradeDemo*>(context);
        self->SetStatus(L"paragraphDemoStatus",
            success ? L"Complete original text copied (not the truncated preview)." : L"Clipboard write failed.");
    }
}
