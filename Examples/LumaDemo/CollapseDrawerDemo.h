#pragma once

#include <LumaUI/UI/Collapse.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Button.h>

namespace LUI
{
    class Window;
    class TextBlock;
}

namespace LumaDemo
{
    class CollapseDrawerDemo final
    {
    public:
        ~CollapseDrawerDemo();
        void Attach(LUI::Window& window);

    private:
        static void Command(LUI::Button& sender, LUI::RoutedEventArgs&, void* context);
        static void Expanded(LUI::Collapse& sender, const LKT::String& keys, void* context);
        static void DrawerFinished(LUI::FloatPanel& sender, bool open, void* context);
        LUI::Window* m_window = nullptr;
        LUI::Collapse* m_basic = nullptr;
        LUI::TextBlock* m_collapseStatus = nullptr;
        LUI::TextBlock* m_drawerStatus = nullptr;
        LUI::FloatPanel* m_drawers[3]{};
        LUI::Button* m_buttons[14]{};
    };
}
