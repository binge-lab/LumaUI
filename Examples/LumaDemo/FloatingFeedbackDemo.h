#pragma once
#include <LumaUI/UI/FloatPanel.h>

namespace LUI
{
    class Window;
    class TextBlock;
}

namespace LumaDemo
{
    // Finite reusable pools composed entirely of FloatPanel. No Message,
    // Notification, Popover or ModalDialog widgets or extra timers are introduced.
    class FloatingFeedbackDemo final : public LUI::UIElement
    {
    public:
        ~FloatingFeedbackDemo() override;
        void Attach(LUI::Window& window);
        void OnMasterAnimationTick(unsigned long long now) override;

    private:
        struct Slot
        {
            LUI::FloatPanel* panel = nullptr;
            LKT::String key;
            unsigned long long serial = 0;
        };

        static void Command(LUI::Button&, LUI::RoutedEventArgs&, void*);
        static void OpenChanged(LUI::FloatPanel&, bool open, void*);
        static void NoticeAction(LUI::FloatPanel&, void*);
        static LUI::FloatPanelConfirmResult Confirm(LUI::FloatPanel&, void*);
        Slot* Show(unsigned int group,
                   const wchar_t* key,
                   const wchar_t* title,
                   const wchar_t* text,
                   LUI::FloatPanelTone tone,
                   unsigned int duration,
                   bool action = false);
        void CloseGroup(unsigned int group);
        void Reflow();
        void Status(const wchar_t* text);
        void TrackClock();
        Slot m_slots[15]{}; // three messages, three notifications at each of four corners
        LUI::Button* m_buttons[24]{};
        unsigned int m_buttonCount = 0;
        unsigned long long m_serial = 0;
        unsigned int m_updates = 0;
        bool m_reflowing = false;
        LUI::TextBlock* m_status = nullptr;
        LUI::FloatPanel* m_dialog = nullptr;
        LUI::FloatPanel* m_confirm = nullptr;
        unsigned long long m_pendingId = 0;
        unsigned long long m_pendingDue = 0;
        Slot* m_job = nullptr;
        unsigned long long m_jobSerial = 0;
        unsigned long long m_jobDue = 0;
        unsigned long long m_reflowDue = 0;
    };
}
