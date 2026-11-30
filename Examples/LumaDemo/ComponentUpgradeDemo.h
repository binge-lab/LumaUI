#pragma once

#include <LumaUI/UI/Button.h>

namespace LUI
{
    class Window;
    class TextBlock;
    class TextBox;
    class FloatPanel;
    class Badge;
}

namespace LumaDemo
{
    class ComponentUpgradeDemo final
    {
    public:
        ~ComponentUpgradeDemo();
        void Attach(LUI::Window& window);

    private:
        void Bind(const wchar_t* name, unsigned int command);
        void SetStatus(const wchar_t* name, const wchar_t* text);
        static void Command(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void SplitMain(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void SplitSecondary(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void SplitMenu(unsigned int command, void*);
        static void ParagraphExpanded(LUI::TextBlock&, bool expanded, void*);
        static void ParagraphCopied(LUI::TextBlock&, bool success, void*);

        LUI::Window* m_window = nullptr;
        LUI::Button* m_buttons[24]{};
        unsigned int m_buttonCount = 0;
        unsigned int m_commands[24]{};
        LUI::Button* m_split = nullptr;
        LUI::TextBlock* m_paragraph = nullptr;
        LUI::TextBox* m_editor = nullptr;
        LUI::FloatPanel* m_toolbar = nullptr;
        LUI::Badge* m_countBadge = nullptr;
        LUI::Badge* m_dotBadge = nullptr;
        unsigned int m_mainClicks = 0;
        unsigned int m_splitClicks = 0;
        unsigned int m_targetClicks = 0;
    };
}
