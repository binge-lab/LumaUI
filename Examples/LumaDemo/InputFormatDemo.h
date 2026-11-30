#pragma once
#include <LumaUI/UI/TextBox.h>

namespace LUI
{
    class Window;
    class TextBlock;
    class Button;
}

namespace LumaDemo
{
    class InputFormatDemo final
    {
    public:
        ~InputFormatDemo();
        void Attach(LUI::Window& window);

    private:
        struct Sample
        {
            LUI::TextBox* input = nullptr;
            LUI::TextBlock* feedback = nullptr;
            const wchar_t* valid = nullptr;
            const wchar_t* invalid = nullptr;
        };

        static void OnValidation(LUI::TextBox&, const LUI::InputValidationResult&, void*);
        static void OnRejected(LUI::TextBox&, LUI::InputValidationError, void*);
        static void OnLoadValid(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void OnLoadInvalid(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void OnCheck(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static LUI::InputValidationState ProjectCode(LUI::TextBox&, const LKT::String&, bool, LKT::String&, void*);
        void Load(bool valid);
        void CheckAll();
        Sample m_samples[48]{};
        int m_count = 0;
        LUI::TextBlock* m_summary = nullptr;
        LUI::Button* m_validButton = nullptr;
        LUI::Button* m_invalidButton = nullptr;
        LUI::Button* m_checkButton = nullptr;
    };
}
