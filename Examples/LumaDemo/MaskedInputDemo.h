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
    class MaskedInputDemo final
    {
    public:
        ~MaskedInputDemo();
        void Attach(LUI::Window& window);

    private:
        struct Sample
        {
            LUI::TextBox* input = nullptr;
            LUI::TextBlock* feedback = nullptr;
            const wchar_t* valid = nullptr;
        };

        static void Changed(LUI::TextBox&, void*);
        static void Rejected(LUI::TextBox&, LUI::InputValidationError, void*);
        static void ClearAll(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void LoadAll(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void ReadAll(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void Describe(Sample&);
        Sample m_samples[9]{};
        LUI::Button* m_clear = nullptr;
        LUI::Button* m_load = nullptr;
        LUI::Button* m_read = nullptr;
        LUI::TextBlock* m_status = nullptr;
    };
}
