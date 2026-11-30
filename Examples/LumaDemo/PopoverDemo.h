#pragma once
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/Popover.h>

namespace LUI
{
    class Window;
    class TextBlock;
}

namespace LumaDemo
{
    // A simulation client of the existing clock, not another Win32 timer/thread.
    // Keep alive until Application::Run returns and destroy before Window.
    class PopoverDemo final : public LUI::UIElement
    {
    public:
        ~PopoverDemo() override;
        void Initialize(LUI::Window& window);
        void OnMasterAnimationTick(unsigned long long now) override;

    private:
        void SetStatus(const wchar_t* text);
        static LUI::PopoverConfirmResult Confirm(LUI::Popover&, void* context);
        static void Cancel(LUI::Popover&, void* context);
        static bool Opening(LUI::Popover&, void* context);
        LUI::TextBlock* m_status = nullptr;
        LUI::Popover* m_pending = nullptr;
        unsigned long long m_due = 0, m_request = 0;
        unsigned int m_validationAttempts = 0;
        bool m_fail = false;
    };
}
