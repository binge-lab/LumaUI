#pragma once

#include <LumaUI/UI/Button.h>
#include <LumaUI/Core/CodeDocument.h>

namespace LUI
{
    class Window;
    class TextBox;
    class TextBlock;
    class ComboBox;
    class Selector;
}

namespace LumaDemo
{
    class CodeEditingDemo final
    {
    public:
        ~CodeEditingDemo();
        void Attach(LUI::Window& window);

    private:
        static void Command(LUI::Button& sender, LUI::RoutedEventArgs& args, void* context);
        static void LanguageChanged(LUI::Selector& sender, int oldIndex, int newIndex, void* context);
        static void TextChanged(LUI::TextBox& sender, void* context);
        static void InputObserved(LUI::UIElement& sender, LUI::InputEventKind kind,
                                  const LUI::RoutedEventArgs& args, void* context);
        static void PropertyObserved(LUI::UIElement& sender, const LKT::String& property, void* context);
        static const wchar_t* Sample(LUI::CodeLanguage language);
        void UpdateStatus();
        LUI::TextBox* m_editor = nullptr;
        LUI::ComboBox* m_language = nullptr;
        LUI::TextBlock* m_status = nullptr;
        LUI::Button* m_buttons[6]{};
        LKT::String m_message;
        LKT::String m_error;
    };
}
