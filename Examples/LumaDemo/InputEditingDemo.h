#pragma once

namespace LUI
{
    class Window;
    class TextBox;
    class TextBlock;
    class PopupMenu;
}

namespace LumaDemo
{
    class InputEditingDemo final
    {
    public:
        ~InputEditingDemo();
        void Attach(LUI::Window& window);

    private:
        static bool Opening(LUI::TextBox& sender, LUI::PopupMenu& menu, void* context);
        static void Command(LUI::TextBox& sender, unsigned int id, void* context);
        LUI::TextBox* m_custom = nullptr;
        LUI::TextBlock* m_status = nullptr;
    };
}
