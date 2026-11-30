#pragma once
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/FloatPanel.h>

namespace LUI
{
    class Window;
    class TextBlock;
}

namespace LumaDemo
{
    // A simulation client of the existing clock, not another Win32 timer/thread.
    // Keep alive until Application::Run returns and destroy before Window.
    class FloatConfirmationDemo final : public LUI::UIElement
    {
    public:
        ~FloatConfirmationDemo() override;
        void Initialize(LUI::Window& window);
        void OnMasterAnimationTick(unsigned long long now) override;

    private:
        void SetStatus(const wchar_t* text);
        static LUI::FloatPanelConfirmResult Confirm(LUI::FloatPanel&, void* context);
        static void Cancel(LUI::FloatPanel&, void* context);
        static bool Opening(LUI::FloatPanel&, void* context);
        LUI::TextBlock* m_status = nullptr;
        LUI::FloatPanel* m_pending = nullptr;
        unsigned long long m_due = 0, m_request = 0;
        unsigned int m_validationAttempts = 0;
        bool m_fail = false;
    };
}
