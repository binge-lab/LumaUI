#pragma once

#include <LumaUI/UI/Button.h>

namespace LUI
{
    class Window;
    class ProgressBar;
    class TextBlock;
}

namespace LumaDemo
{
    class ProgressBarDemo final
    {
    public:
        ~ProgressBarDemo();
        void Attach(LUI::Window& window);

    private:
        static void OnCommand(LUI::Button& sender, LUI::RoutedEventArgs&, void* context);
        void UpdateStatus();
        LUI::ProgressBar* m_bars[6]{};
        LUI::Button* m_buttons[6]{};
        LUI::TextBlock* m_status = nullptr;
        double m_value = 45.0;
        bool m_animated = true;
    };
}
