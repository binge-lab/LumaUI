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
    class MenuPlacementDemo final
    {
    public:
        ~MenuPlacementDemo();
        void Attach(LUI::Window& window);

    private:
        static bool Nested(LUI::TextBox&, LUI::PopupMenu&, void*);
        static bool LongMenu(LUI::TextBox&, LUI::PopupMenu&, void*);
        static void Command(LUI::TextBox&, unsigned int id, void* context);
        LUI::TextBox* m_nested = nullptr;
        LUI::TextBox* m_long = nullptr;
        LUI::TextBlock* m_status = nullptr;
    };
}
