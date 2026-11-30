#pragma once
#include <LumaUI/UI/Navigation.h>

namespace LUI
{
    class Window;
    class TextBlock;
    class Button;
    class TabControl;
}

namespace LumaDemo
{
    class NavigationDemo final
    {
    public:
        ~NavigationDemo();
        void Attach(LUI::Window& window);

    private:
        void UpdateCollapseState();
        static void Click(LUI::Navigation&, const LKT::String&, void*);
        static void Selection(LUI::Navigation&, const LKT::StringArray&, void*);
        static void Open(LUI::Navigation&, const LKT::StringArray&, void*);
        static void Collapse(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void ChangeMode(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void ChangeTheme(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void ChangeTrigger(LUI::Button&, LUI::RoutedEventArgs&, void*);
        LUI::Navigation* m_examples[6]{};
        LUI::Button* m_buttons[4]{};
        LUI::TextBlock* m_status = nullptr;
        LUI::TextBlock* m_openStatus = nullptr;
        LUI::TextBlock* m_collapseStatus = nullptr;
        LUI::TabControl* m_pages = nullptr;
    };
}
