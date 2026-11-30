#pragma once
#include <LumaUI/UI/FloatPanel.h>

namespace LUI
{
    class Window;
    class Button;
    class TextBlock;
    class TextBox;
    class Navigation;
    class TabControl;
}

namespace LumaDemo
{
    class FloatPanelDemo final
    {
    public:
        ~FloatPanelDemo();
        void Attach(LUI::Window& window);

    private:
        static void Command(LUI::Button& sender, LUI::RoutedEventArgs& args, void* context);
        static void Navigate(LUI::Navigation& sender, const LKT::String& key, void* context);
        static void Moved(LUI::FloatPanel& sender, LUI::Point position, LUI::FloatPanelEdge edge, void* context);
        static void Opened(LUI::FloatPanel& sender, bool open, void* context);
        void Status(const wchar_t* text);
        void Reset();
        LUI::Window* m_window = nullptr;
        LUI::FloatPanel* m_panels[3]{};
        LUI::Button* m_buttons[32]{};
        unsigned int m_commands[32]{};
        unsigned int m_buttonCount = 0;
        LUI::Navigation* m_navigation = nullptr;
        LUI::TabControl* m_pages = nullptr;
        LUI::TextBox* m_query = nullptr;
        LUI::TextBlock* m_status = nullptr;
    };
}
